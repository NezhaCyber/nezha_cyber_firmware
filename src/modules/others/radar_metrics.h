/*
 * Measurement math for the tactical radar (src/modules/others/radar.cc).
 *
 * Everything here is pure, deterministic and Arduino-free so the host-native
 * suite (test/cpp/test_radar_metrics.cc) exercises exactly what runs on the
 * device: RSSI-to-range inversion, its uncertainty, range rate, PPI geometry
 * and the contact priority grading shared by the scope, HUD and alarm path.
 *
 * Inputs are always bounded: a malformed or out-of-range RSSI must never yield
 * an infinite range, a NaN, or a blip outside the PPI dish.
 */
#ifndef __RADAR_METRICS_H__
#define __RADAR_METRICS_H__

#include <math.h>
#include <stdint.h>

namespace radar_metrics {

// Log-distance inversion is only meaningful inside this window: below ~0.25 m
// the model degenerates at the reference distance, above 250 m a 2.4 GHz
// beacon sits far below any usable sensitivity floor.
constexpr float kMinRangeM = 0.25f;
constexpr float kMaxRangeM = 250.0f;

// ESP32 Wi-Fi/BLE RSSI is quantised to 1 dB and a single beacon frame can swing
// +-8 dB in multipath, so the spread is filtered over several frames.
constexpr float kRssiQuantumDb = 1.0f;
constexpr float kSigmaAlpha = 0.18f;
constexpr float kInitialRssiSigmaDb = 3.0f;
constexpr float kMinRssiSigmaDb = 0.5f;
constexpr float kMaxRssiSigmaDb = 15.0f;

// Range rate reacts faster than RSSI sigma: it drives "closing on you" alarms.
constexpr float kClosureAlpha = 0.30f;
constexpr float kMaxClosureMps = 12.0f;

// Thresholds shared by classification, sorting, HUD and the perimeter alarm.
constexpr float kCloseContactM = 4.0f;
constexpr float kClosingAlertMps = 0.8f;
constexpr float kClosingAlertMaxM = 15.0f;
// Re-arm a perimeter contact only once it is clearly outside again, so a
// contact hovering on the ring cannot retrigger the siren every frame.
constexpr float kPerimeterHysteresis = 1.15f;

// Tracked-contact proximity ping: a slow pip on the ring that tightens to a
// fast alarm at zero range. The audio backend needs >= 150 ms between pips.
constexpr float kProximityHysteresis = 1.30f;
constexpr uint32_t kProximityMaxBeepMs = 900;
constexpr uint32_t kProximityMinBeepMs = 150;
constexpr uint32_t kProximityFarToneHz = 1400;
constexpr uint32_t kProximityNearToneHz = 2000;

enum class Propagation : uint8_t {
    OPEN = 0,     // open ground, line of sight
    SUBURBAN = 1, // furnished rooms, gypsum and wood walls
    URBAN = 2,    // dense concrete, metal studs, debris
};

enum class Priority : uint8_t { CLEAR = 0, LOW = 1, HIGH = 2, CRITICAL = 3 };

inline float clampf(float value, float lo, float hi) {
    if (isnan(value)) return lo;
    if (value < lo) return lo;
    if (value > hi) return hi;
    return value;
}

// One-metre reference RSSI used by the ranging model. An emitter that advertises
// its own reference (BLE TX power, iBeacon calibration) always wins, otherwise the
// operator's one-point calibration, otherwise the per-radio default below.
constexpr int8_t kNoRefRssiDb = 0;
constexpr int8_t kDefaultWifiRefRssiDb = -45;
constexpr int8_t kDefaultBleRefRssiDb = -59;

inline bool isValidRefRssiDb(int value) { return value <= -25 && value >= -95; }

inline int8_t resolveRefRssiDb(int advertisedRefDb, int calibratedRefDb, int8_t fallbackRefDb) {
    if (isValidRefRssiDb(advertisedRefDb)) return static_cast<int8_t>(advertisedRefDb);
    if (isValidRefRssiDb(calibratedRefDb)) return static_cast<int8_t>(calibratedRefDb);
    return fallbackRefDb;
}

// Path loss exponent n: open field 2.0, light indoor clutter 2.6, obstructed 3.2.
inline float pathLossExponent(Propagation model) {
    switch (model) {
        case Propagation::OPEN: return 2.0f;
        case Propagation::URBAN: return 3.2f;
        default: return 2.6f;
    }
}

/*
 * Inverse log-distance path loss: d = 10^((ref - rssi) / (10 n)).
 * `refRssi1m` is the RSSI expected at one metre: an advertised BLE TX power
 * minus the 41 dB one-metre path loss, an iBeacon calibrated RSSI, or the
 * scanner's Wi-Fi reference.
 */
inline float rssiToRangeM(float rssiDbm, float refRssi1m, Propagation model) {
    const float clippedRssi = clampf(rssiDbm, -128.0f, -20.0f);
    const float clippedRef = clampf(refRssi1m, -100.0f, -20.0f);
    const float exponent = (clippedRef - clippedRssi) / (10.0f * pathLossExponent(model));
    return clampf(powf(10.0f, clampf(exponent, -3.0f, 3.0f)), kMinRangeM, kMaxRangeM);
}

/*
 * +-1 sigma range error propagated from the RSSI spread:
 * sigma_d = d * ln(10) * sigma_rssi / (10 n).
 * Reported next to every range readout so a contact is never shown with more
 * precision than RSSI ranging physically provides.
 */
inline float rangeSigmaM(float rangeM, float rssiSigmaDb, Propagation model) {
    const float sigma = clampf(rssiSigmaDb, 0.0f, kMaxRssiSigmaDb);
    const float effective = sqrtf(sigma * sigma + kRssiQuantumDb * kRssiQuantumDb);
    const float relative = 0.23025851f * effective / pathLossExponent(model);
    return clampf(rangeM, 0.0f, kMaxRangeM) * clampf(relative, 0.0f, 1.0f);
}

// EWMA of the squared RSSI residual around the smoothed level, returned as a
// standard deviation and clamped to the window where ranging still carries
// information.
inline float filterRssiSigma(float prevSigmaDb, float residualDb) {
    const float prevVar = prevSigmaDb * prevSigmaDb;
    float var = prevVar + kSigmaAlpha * (residualDb * residualDb - prevVar);
    if (var < 0.0f) var = 0.0f;
    return clampf(sqrtf(var), kMinRssiSigmaDb, kMaxRssiSigmaDb);
}

// Positive value means the emitter is closing on the operator.
inline float closureRateMps(float prevRangeM, float rangeM, float dtSec) {
    if (!(dtSec > 0.02f) || dtSec > 60.0f) return 0.0f;
    return clampf((prevRangeM - rangeM) / dtSec, -kMaxClosureMps, kMaxClosureMps);
}

inline float filterClosureMps(float prevMps, float rawMps) {
    return clampf(prevMps + kClosureAlpha * (rawMps - prevMps), -kMaxClosureMps, kMaxClosureMps);
}

/*
 * PPI geometry: the plotted radius is linear in distance, exactly like a real
 * plan-position indicator, with a 2 px dead zone so a contact at 0 m is never
 * hidden under the operator marker. Range rings therefore land on true ranges.
 */
inline int rangeToPixels(float rangeM, float maxRangeM, int radiusPx) {
    if (radiusPx <= 4) return 0;
    const float span = (maxRangeM < 5.0f) ? 5.0f : maxRangeM;
    const float norm = clampf(rangeM / span, 0.0f, 1.0f);
    const int px = 2 + (int)(norm * (float)(radiusPx - 4) + 0.5f);
    if (px < 2) return 2;
    if (px > radiusPx - 2) return radiusPx - 2;
    return px;
}

inline float pixelsToRangeM(int px, float maxRangeM, int radiusPx) {
    if (radiusPx <= 4) return 0.0f;
    const float span = (maxRangeM < 5.0f) ? 5.0f : maxRangeM;
    const float norm = clampf((float)(px - 2) / (float)(radiusPx - 4), 0.0f, 1.0f);
    return norm * span;
}

/*
 * Priority is derived only from measurements and signature flags: HIGH needs a
 * real alert signature, close range or a perimeter breach. Close range plus a
 * fast inward range rate is the one measured combination that escalates to
 * CRITICAL on its own, because it is the signature of an emitter closing on the
 * operator right now.
 */
inline Priority gradeContact(bool alerted, bool insidePerimeter, float rangeM, float closureMps) {
    const bool closingAlert = (closureMps >= kClosingAlertMps) && (rangeM <= kClosingAlertMaxM);
    int grade = alerted ? 2 : 0;
    if (insidePerimeter && grade < 2) grade = 2;
    if (rangeM <= kCloseContactM) ++grade;
    if (closingAlert) ++grade;
    if (closingAlert && rangeM <= kCloseContactM) ++grade;
    if (grade > 3) grade = 3;
    return static_cast<Priority>(grade);
}

/*
 * Proximity ping cadence for a tracked contact. A disabled ring (radius <= 0)
 * or a contact outside the radius returns 0, which the caller treats as
 * "stay silent"; inside, the interval tightens linearly from a slow edge pip to
 * a fast close-range alarm so walking onto the contact is audible.
 */
inline uint32_t proximityBeepIntervalMs(float rangeM, float radiusM) {
    if (!(radiusM > 0.0f) || isnan(rangeM) || rangeM > radiusM) return 0;
    const float norm = clampf(rangeM / radiusM, 0.0f, 1.0f);
    const float span = (float)(kProximityMaxBeepMs - kProximityMinBeepMs);
    return kProximityMinBeepMs + (uint32_t)(norm * span + 0.5f);
}

// Ping pitch rises with proximity so the audible cadence and pitch agree.
inline uint32_t proximityBeepToneHz(float rangeM, float radiusM) {
    if (!(radiusM > 0.0f) || isnan(rangeM)) return kProximityFarToneHz;
    const float norm = clampf(rangeM / radiusM, 0.0f, 1.0f);
    const float span = (float)(kProximityNearToneHz - kProximityFarToneHz);
    return kProximityFarToneHz + (uint32_t)((1.0f - norm) * span + 0.5f);
}

inline const char *priorityLabel(Priority p) {
    switch (p) {
        case Priority::CRITICAL: return "CRIT";
        case Priority::HIGH: return "HIGH";
        case Priority::LOW: return "LOW";
        default: return "CLEAR";
    }
}

inline const char *propagationLabel(Propagation p) {
    switch (p) {
        case Propagation::OPEN: return "Open";
        case Propagation::URBAN: return "Urban";
        default: return "Suburban";
    }
}

inline Propagation nextPropagation(Propagation p) {
    return static_cast<Propagation>((static_cast<uint8_t>(p) + 1) % 3);
}

} // namespace radar_metrics

#endif // __RADAR_METRICS_H__
