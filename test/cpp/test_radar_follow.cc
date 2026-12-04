/*
 * Host-native tests for the cross-session follower helpers: identity hashing must
 * be stable and distinct, the place grid coarse enough that in-room GPS jitter
 * does not create a second place, and the follow verdict must respect the clock.
 */
#include "modules/others/radar_follow.h"
#include "unity_lite.h"

#include <cmath>
#include <cstring>

using namespace radar_follow;

TEST_CASE(identity_hash_is_stable_and_distinct) {
    const uint8_t macA[6] = {0xA4, 0xC1, 0x38, 0x11, 0x22, 0x33};
    const uint8_t macB[6] = {0xA4, 0xC1, 0x38, 0x11, 0x22, 0x34};
    const uint32_t a1 = hashIdentity(0, macA);
    const uint32_t a2 = hashIdentity(0, macA);
    ASSERT_EQ(a1, a2);
    ASSERT_NE(a1, hashIdentity(0, macB));
    ASSERT_NE(a1, hashIdentity(1, macA)); // same MAC, different radio -> different record
    ASSERT_NE(hashIdentity(0, macA), 0u);
}

TEST_CASE(place_cell_collapses_in_room_jitter_but_splits_streets) {
    // ~1e-4 deg latitude is about 11 m: same place.
    ASSERT_EQ(cellKey(37.77490, -122.41940), cellKey(37.77495, -122.41944));
    // ~1 km apart is definitely another place.
    ASSERT_NE(cellKey(37.77490, -122.41940), cellKey(37.78390, -122.41940));
    // Coarse-grid boundary jitter cannot be avoided entirely, but opposite sides of
    // a 110 m cell stay distinct...
    ASSERT_NE(cellKey(37.7740, -122.4190), cellKey(37.7760, -122.4190));
}

TEST_CASE(follow_verdict_requires_two_places_and_time) {
    ASSERT_FALSE(isFollowing(0, 1000, 1000));
    ASSERT_FALSE(isFollowing(1, 1000, 9000));
    // Two places, no wall clock: places alone decide.
    ASSERT_TRUE(isFollowing(2, 0, 0));
    // Two places minutes apart: still the same visit.
    ASSERT_FALSE(isFollowing(2, 1000, 1100));
    ASSERT_FALSE(isFollowing(2, 2000, 1000));
    // Two places >= 10 min apart: a follower.
    ASSERT_TRUE(isFollowing(2, 1000, 1600));
    ASSERT_TRUE(isFollowing(3, 1000, 5000));
}

int main() { return nezha_test::runAll("Radar Cross-Session Follow Helpers"); }
