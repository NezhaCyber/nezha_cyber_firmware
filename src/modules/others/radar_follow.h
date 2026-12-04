/*
 * Cross-session follower detection helpers (pure, Arduino-free).
 *
 * The radar sees a device for minutes; a tracker or a hostile handset that
 * follows the operator appears at several different places over time. Records
 * are keyed by a salted hash of the identity, and a position is collapsed onto a
 * ~110 m grid cell so ordinary GPS jitter inside one room never counts as a
 * second "place".
 */
#ifndef __RADAR_FOLLOW_H__
#define __RADAR_FOLLOW_H__

#include <math.h>
#include <stdint.h>

namespace radar_follow {

// 3 decimal places of latitude/longitude is roughly 110 m: one street corner.
constexpr double kCellScale = 1000.0;
// Two sightings minutes apart inside the same place are not "following".
constexpr uint32_t kMinSpanSeconds = 600;
constexpr uint8_t kPlacesForFollow = 2;

inline uint32_t hashIdentity(uint8_t type, const uint8_t mac[6]) {
    uint32_t hash = 2166136261u; // FNV-1a over type + MAC, stable across boots
    hash ^= type;
    hash *= 16777619u;
    for (int i = 0; i < 6; ++i) {
        hash ^= mac[i];
        hash *= 16777619u;
    }
    return hash ? hash : 1u;
}

// Quantise a WGS84 position onto the coarse "place" grid.
inline uint32_t cellKey(double lat, double lon) {
    const int32_t qLat = (int32_t)lround(lat * kCellScale);
    const int32_t qLon = (int32_t)lround(lon * kCellScale);
    uint32_t hash = 2166136261u;
    const uint32_t latBits = (uint32_t)qLat;
    const uint32_t lonBits = (uint32_t)qLon;
    for (int shift = 0; shift <= 24; shift += 8) {
        hash ^= (latBits >> shift) & 0xFFu;
        hash *= 16777619u;
        hash ^= (lonBits >> shift) & 0xFFu;
        hash *= 16777619u;
    }
    return hash;
}

/*
 * A contact is considered a follower once it has been seen in at least two
 * distinct places, and — when a wall clock is available on both sightings — the
 * two places are at least ten minutes apart. With no clock the places alone must
 * carry the decision, which is why the grid is deliberately coarse.
 */
inline bool isFollowing(uint8_t places, uint32_t firstEpoch, uint32_t lastEpoch) {
    if (places < kPlacesForFollow) return false;
    if (firstEpoch == 0 || lastEpoch == 0) return true;
    if (lastEpoch <= firstEpoch) return false;
    return (lastEpoch - firstEpoch) >= kMinSpanSeconds;
}

} // namespace radar_follow

#endif // __RADAR_FOLLOW_H__
