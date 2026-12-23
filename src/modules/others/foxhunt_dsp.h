#ifndef __FOXHUNT_DSP_H__
#define __FOXHUNT_DSP_H__

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace foxhunt_dsp {

static constexpr size_t HISTORY_LEN = 64;
static constexpr int8_t MIN_RSSI_DBM = -120;
static constexpr int8_t MAX_RSSI_DBM = -15;
static constexpr int8_t DEFAULT_FLOOR_DBM = -88;
static constexpr int8_t MIN_FLOOR_DBM = -105;
static constexpr int8_t MAX_FLOOR_DBM = -35;

enum class ProximityGrade : uint8_t {
    COLD = 0,
    WARM = 1,
    HOT = 2,
    LOCK = 3,
};

/*
 * Fixed-memory RSSI direction-finding tracker (zero heap allocations).
 * Smooths raw radio RSSI into an exponential moving average, tracks peak hold
 * for body-shielding null measurements, and maps signal strength to Geiger
 * sonar click cadence and pitch.
 */
struct FoxhuntTracker {
    int8_t history[HISTORY_LEN] = {};
    size_t head = 0;
    size_t filled = 0;

    int8_t liveDbm = MIN_RSSI_DBM;
    int8_t peakDbm = MIN_RSSI_DBM;
    int8_t minDbm = MAX_RSSI_DBM;
    int8_t floorDbm = DEFAULT_FLOOR_DBM;
    float emaDbm = static_cast<float>(MIN_RSSI_DBM);
    bool initialized = false;

    uint32_t sampleCount = 0;
    uint32_t hitsAboveFloor = 0;

    void reset(int initialFloor = DEFAULT_FLOOR_DBM) {
        std::memset(history, MIN_RSSI_DBM, sizeof(history));
        head = 0;
        filled = 0;
        liveDbm = MIN_RSSI_DBM;
        peakDbm = MIN_RSSI_DBM;
        minDbm = MAX_RSSI_DBM;
        floorDbm = clampFloor(initialFloor);
        emaDbm = static_cast<float>(MIN_RSSI_DBM);
        initialized = false;
        sampleCount = 0;
        hitsAboveFloor = 0;
    }

    static int8_t clampRssi(int rssiDbm) {
        if (rssiDbm < MIN_RSSI_DBM) return MIN_RSSI_DBM;
        if (rssiDbm > MAX_RSSI_DBM) return MAX_RSSI_DBM;
        return static_cast<int8_t>(rssiDbm);
    }

    static int8_t clampFloor(int floor) {
        if (floor < MIN_FLOOR_DBM) return MIN_FLOOR_DBM;
        if (floor > MAX_FLOOR_DBM) return MAX_FLOOR_DBM;
        return static_cast<int8_t>(floor);
    }

    void adjustFloor(int deltaDb) { floorDbm = clampFloor(static_cast<int>(floorDbm) + deltaDb); }

    void resetPeak() {
        peakDbm = initialized ? liveDbm : MIN_RSSI_DBM;
        minDbm = initialized ? liveDbm : MAX_RSSI_DBM;
    }

    void pushSample(int rssiDbm) {
        int8_t clamped = clampRssi(rssiDbm);
        liveDbm = clamped;
        if (!initialized) {
            emaDbm = static_cast<float>(clamped);
            peakDbm = clamped;
            minDbm = clamped;
            initialized = true;
        } else {
            emaDbm = emaDbm * 0.72f + static_cast<float>(clamped) * 0.28f;
            if (clamped > peakDbm) peakDbm = clamped;
            if (clamped < minDbm) minDbm = clamped;
        }

        history[head] = clamped;
        head = (head + 1) % HISTORY_LEN;
        if (filled < HISTORY_LEN) filled++;

        sampleCount++;
        if (clamped >= floorDbm) hitsAboveFloor++;
    }

    /*
     * Normalized signal strength in [0.0, 1.0] mapped between the operator's
     * squelch floor and a close-range ceiling (-25 dBm).
     */
    float normalizedStrength() const {
        if (!initialized) return 0.0f;
        const float lo = static_cast<float>(floorDbm);
        const float hi = -25.0f;
        if (hi <= lo) return (emaDbm >= lo) ? 1.0f : 0.0f;
        float t = (emaDbm - lo) / (hi - lo);
        if (t < 0.0f) return 0.0f;
        if (t > 1.0f) return 1.0f;
        return t;
    }

    /*
     * Positive dB drop below session peak. Useful during a 360-degree
     * body-shielding sweep to spot the sharp attenuation null away from the TX.
     */
    int bodyNullDropDb() const {
        if (!initialized) return 0;
        int drop = static_cast<int>(peakDbm) - static_cast<int>(emaDbm + (emaDbm >= 0.0f ? 0.5f : -0.5f));
        return (drop > 0) ? drop : 0;
    }

    ProximityGrade grade() const {
        if (!initialized || emaDbm < static_cast<float>(floorDbm)) return ProximityGrade::COLD;
        float s = normalizedStrength();
        if (s >= 0.80f) return ProximityGrade::LOCK;
        if (s >= 0.45f) return ProximityGrade::HOT;
        if (s > 0.05f) return ProximityGrade::WARM;
        return ProximityGrade::COLD;
    }

    static const char *gradeLabel(ProximityGrade g) {
        switch (g) {
            case ProximityGrade::LOCK: return "LOCK";
            case ProximityGrade::HOT: return "HOT";
            case ProximityGrade::WARM: return "WARM";
            case ProximityGrade::COLD:
            default: return "COLD";
        }
    }

    /*
     * Returns Geiger click interval in milliseconds, or 0 when signal is below
     * the squelch floor (silent squelch).
     */
    uint32_t geigerIntervalMs() const {
        if (!initialized || emaDbm < static_cast<float>(floorDbm)) return 0;
        float s = normalizedStrength();
        uint32_t span = 820U - 65U;
        return 820U - static_cast<uint32_t>(s * static_cast<float>(span));
    }

    uint16_t geigerFreqHz() const {
        float s = normalizedStrength();
        return static_cast<uint16_t>(520.0f + s * 1880.0f);
    }

    /* Read chronological sample i in [0, filled - 1] (0 = oldest, filled-1 = newest). */
    int8_t historyAt(size_t chronoIdx) const {
        if (chronoIdx >= filled) return MIN_RSSI_DBM;
        size_t start = (filled < HISTORY_LEN) ? 0 : head;
        return history[(start + chronoIdx) % HISTORY_LEN];
    }
};

} // namespace foxhunt_dsp

#endif // __FOXHUNT_DSP_H__
