/*
 * Host-native tests for the tactical radar measurement math. These exercise the
 * exact header the firmware compiles (src/modules/others/radar_metrics.h), so a
 * ranging, geometry or grading regression fails here instead of on hardware.
 */
#include "modules/others/radar_metrics.h"
#include "unity_lite.h"

#include <cmath>

using namespace radar_metrics;

namespace {

constexpr float kEps = 1e-4f;

bool near(float actual, float expected, float tolerance) { return std::fabs(actual - expected) <= tolerance; }

} // namespace

TEST_CASE(rssi_reference_distance_is_one_metre) {
    ASSERT_TRUE(near(rssiToRangeM(-59.0f, -59.0f, Propagation::SUBURBAN), 1.0f, kEps));
    ASSERT_TRUE(near(rssiToRangeM(-45.0f, -45.0f, Propagation::URBAN), 1.0f, kEps));
}

TEST_CASE(rssi_to_range_is_monotonic_and_model_dependent) {
    const float rssiAt12m = -59.0f - 10.0f * 2.6f * std::log10(12.0f);
    ASSERT_TRUE(near(rssiToRangeM(rssiAt12m, -59.0f, Propagation::SUBURBAN), 12.0f, 0.05f));

    const float weak = rssiToRangeM(-85.0f, -59.0f, Propagation::SUBURBAN);
    const float strong = rssiToRangeM(-61.0f, -59.0f, Propagation::SUBURBAN);
    ASSERT_TRUE(weak > strong);
    ASSERT_TRUE(strong >= kMinRangeM && weak <= kMaxRangeM);

    // Same RSSI: the denser the clutter, the shorter the inferred range.
    const float open = rssiToRangeM(-79.0f, -59.0f, Propagation::OPEN);
    const float suburban = rssiToRangeM(-79.0f, -59.0f, Propagation::SUBURBAN);
    const float urban = rssiToRangeM(-79.0f, -59.0f, Propagation::URBAN);
    ASSERT_TRUE(open > suburban);
    ASSERT_TRUE(suburban > urban);
}

TEST_CASE(rssi_bounds_never_escape_the_range_window) {
    ASSERT_TRUE(rssiToRangeM(-127.0f, -59.0f, Propagation::OPEN) <= kMaxRangeM);
    ASSERT_TRUE(rssiToRangeM(0.0f, -59.0f, Propagation::URBAN) >= kMinRangeM);
    ASSERT_TRUE(rssiToRangeM(-200.0f, -59.0f, Propagation::SUBURBAN) >= kMinRangeM);
    // NaN must collapse to the near bound instead of propagating into a blip.
    ASSERT_TRUE(rssiToRangeM(NAN, -59.0f, Propagation::SUBURBAN) >= kMinRangeM);
}

TEST_CASE(range_sigma_tracks_rssi_spread_and_stays_bounded) {
    const float calm = rangeSigmaM(20.0f, 1.0f, Propagation::SUBURBAN);
    const float noisy = rangeSigmaM(20.0f, 8.0f, Propagation::SUBURBAN);
    ASSERT_TRUE(calm > 0.0f);
    ASSERT_TRUE(noisy > calm);
    ASSERT_TRUE(noisy < 20.0f);
    // Even a quiet link keeps a 1 dB quantisation floor, so the readout never
    // claims better than ~9% accuracy.
    ASSERT_TRUE(rangeSigmaM(20.0f, 0.0f, Propagation::SUBURBAN) > 1.0f);
}

TEST_CASE(rssi_sigma_filter_converges_and_clamps) {
    float sigma = kInitialRssiSigmaDb;
    for (int i = 0; i < 60; ++i) sigma = filterRssiSigma(sigma, 0.0f);
    ASSERT_TRUE(sigma < 1.0f);
    ASSERT_TRUE(sigma >= kMinRssiSigmaDb);

    for (int i = 0; i < 60; ++i) sigma = filterRssiSigma(sigma, 12.0f);
    ASSERT_TRUE(sigma > 8.0f);
    ASSERT_TRUE(sigma <= kMaxRssiSigmaDb);
}

TEST_CASE(closure_rate_sign_smoothing_and_guards) {
    ASSERT_TRUE(near(closureRateMps(12.0f, 10.0f, 1.0f), 2.0f, kEps));
    ASSERT_TRUE(near(closureRateMps(10.0f, 12.0f, 1.0f), -2.0f, kEps));
    ASSERT_TRUE(near(closureRateMps(12.0f, 10.0f, 0.0f), 0.0f, kEps));
    ASSERT_TRUE(near(closureRateMps(12.0f, 10.0f, -1.0f), 0.0f, kEps));
    ASSERT_TRUE(closureRateMps(60.0f, 0.0f, 0.5f) <= kMaxClosureMps);

    float filtered = 0.0f;
    for (int i = 0; i < 40; ++i) filtered = filterClosureMps(filtered, 2.0f);
    ASSERT_TRUE(near(filtered, 2.0f, 0.05f));
}

TEST_CASE(ppi_geometry_is_linear_and_invertible) {
    const int radius = 60;
    ASSERT_EQ(rangeToPixels(0.0f, 30.0f, radius), 2);
    ASSERT_EQ(rangeToPixels(30.0f, 30.0f, radius), radius - 2);
    ASSERT_EQ(rangeToPixels(15.0f, 30.0f, radius), 2 + (radius - 4) / 2);

    // Linear scale: one third of the range lands on one third of the radius.
    const int third = rangeToPixels(10.0f, 30.0f, radius);
    ASSERT_TRUE(near((float)third, 2.0f + (float)(radius - 4) / 3.0f, 1.0f));

    for (float range = 0.5f; range <= 30.0f; range += 2.5f) {
        const int px = rangeToPixels(range, 30.0f, radius);
        ASSERT_TRUE(near(pixelsToRangeM(px, 30.0f, radius), range, 0.7f));
    }

    // Out-of-range and degenerate geometry clamp instead of overflowing.
    ASSERT_EQ(rangeToPixels(500.0f, 30.0f, radius), radius - 2);
    ASSERT_EQ(rangeToPixels(5.0f, 30.0f, 4), 0);
    ASSERT_TRUE(near(pixelsToRangeM(999, 30.0f, radius), 30.0f, kEps));
}

TEST_CASE(priority_grading_uses_only_measured_inputs) {
    ASSERT_TRUE(gradeContact(false, false, 20.0f, 0.0f) == Priority::CLEAR);
    ASSERT_TRUE(gradeContact(false, false, 3.0f, 0.0f) == Priority::LOW);
    ASSERT_TRUE(gradeContact(true, false, 20.0f, 0.0f) == Priority::HIGH);
    ASSERT_TRUE(gradeContact(true, false, 3.0f, 0.0f) == Priority::CRITICAL);
    ASSERT_TRUE(gradeContact(false, true, 8.0f, 0.0f) == Priority::HIGH);
    ASSERT_TRUE(gradeContact(false, false, 10.0f, 1.5f) == Priority::LOW);
    ASSERT_TRUE(gradeContact(false, false, 3.0f, 1.5f) == Priority::CRITICAL);
    // Closing rate only matters inside the alert window.
    ASSERT_TRUE(gradeContact(false, false, 40.0f, 9.0f) == Priority::CLEAR);
}

TEST_CASE(one_point_calibration_reference_resolution) {
    // An advertised reference (BLE TX power / iBeacon calibration) always wins.
    ASSERT_EQ((int)resolveRefRssiDb(-62, -41, kDefaultBleRefRssiDb), -62);
    // Otherwise the operator's one-point calibration replaces the guessed default.
    ASSERT_EQ((int)resolveRefRssiDb(kNoRefRssiDb, -41, kDefaultWifiRefRssiDb), -41);
    ASSERT_EQ((int)resolveRefRssiDb(0, -57, kDefaultBleRefRssiDb), -57);
    // With neither, the per-radio default keeps ranging usable out of the box.
    ASSERT_EQ((int)resolveRefRssiDb(kNoRefRssiDb, kNoRefRssiDb, kDefaultWifiRefRssiDb), -45);
    ASSERT_EQ((int)resolveRefRssiDb(kNoRefRssiDb, kNoRefRssiDb, kDefaultBleRefRssiDb), -59);
    // Implausible values on either side are rejected instead of poisoing the model.
    ASSERT_EQ((int)resolveRefRssiDb(-100, -41, kDefaultWifiRefRssiDb), -41);
    ASSERT_EQ((int)resolveRefRssiDb(kNoRefRssiDb, 0, kDefaultBleRefRssiDb), -59);
    ASSERT_FALSE(isValidRefRssiDb(-20));
    ASSERT_FALSE(isValidRefRssiDb(-96));
    ASSERT_TRUE(isValidRefRssiDb(-59));
}

TEST_CASE(labels_and_model_cycle_are_exhaustive) {
    ASSERT_STREQ(priorityLabel(Priority::CRITICAL), "CRIT");
    ASSERT_STREQ(priorityLabel(Priority::HIGH), "HIGH");
    ASSERT_STREQ(priorityLabel(Priority::LOW), "LOW");
    ASSERT_STREQ(priorityLabel(Priority::CLEAR), "CLEAR");

    Propagation model = Propagation::OPEN;
    model = nextPropagation(model);
    ASSERT_TRUE(model == Propagation::SUBURBAN);
    model = nextPropagation(model);
    ASSERT_TRUE(model == Propagation::URBAN);
    model = nextPropagation(model);
    ASSERT_TRUE(model == Propagation::OPEN);
    ASSERT_STREQ(propagationLabel(model), "Open");
}

TEST_CASE(proximity_beep_cadence_tightens_and_stays_silent_outside) {
    // Disarmed ring, a contact outside it, and a NaN range must all stay silent.
    ASSERT_EQ(proximityBeepIntervalMs(1.0f, 0.0f), 0u);
    ASSERT_EQ(proximityBeepIntervalMs(6.0f, 5.0f), 0u);
    ASSERT_EQ(proximityBeepIntervalMs(NAN, 5.0f), 0u);

    // Slow edge pip at the ring, fastest alarm at zero range.
    ASSERT_EQ(proximityBeepIntervalMs(5.0f, 5.0f), kProximityMaxBeepMs);
    ASSERT_EQ(proximityBeepIntervalMs(0.0f, 5.0f), kProximityMinBeepMs);

    // Monotonic tightening, always inside the backend-safe window.
    uint32_t previous = kProximityMaxBeepMs;
    for (float range = 4.5f; range >= 0.0f; range -= 0.5f) {
        const uint32_t interval = proximityBeepIntervalMs(range, 5.0f);
        ASSERT_TRUE(interval <= previous);
        ASSERT_TRUE(interval >= kProximityMinBeepMs && interval <= kProximityMaxBeepMs);
        previous = interval;
    }
}

TEST_CASE(proximity_beep_tone_rises_with_proximity) {
    ASSERT_EQ(proximityBeepToneHz(5.0f, 5.0f), kProximityFarToneHz);
    ASSERT_EQ(proximityBeepToneHz(0.0f, 5.0f), kProximityNearToneHz);
    // A disarmed ring or an unknown range falls back to the base tone.
    ASSERT_EQ(proximityBeepToneHz(1.0f, 0.0f), kProximityFarToneHz);
    ASSERT_EQ(proximityBeepToneHz(NAN, 5.0f), kProximityFarToneHz);

    uint32_t previous = kProximityFarToneHz;
    for (float range = 4.5f; range >= 0.0f; range -= 0.5f) {
        const uint32_t tone = proximityBeepToneHz(range, 5.0f);
        ASSERT_TRUE(tone >= previous);
        ASSERT_TRUE(tone >= kProximityFarToneHz && tone <= kProximityNearToneHz);
        previous = tone;
    }
}

int main() { return nezha_test::runAll("Tactical Radar Measurement Math"); }
