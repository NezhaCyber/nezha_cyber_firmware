/*
 * ASTM F3411 Remote ID decoder for BLE advertisements (pure, Arduino-free).
 *
 * A Remote ID aware drone broadcasts its identity, position and operator
 * position in 25-byte messages carried in BLE service data (service UUID
 * 0xFFFA). Decoding is passive: the scanner only reads advertisements that are
 * already on air, so the feature adds situational awareness without changing
 * the radio behaviour.
 *
 * Field layout, scaling and validity rules follow the reference implementation
 * (opendroneid-core-c, libopendroneid/opendroneid.h): a nibble header, packed
 * little-endian latitude/longitude at 1e-7 deg, altitude at 0.5 m - 1000 m,
 * heading in whole degrees and horizontal speed in 0.25 m/s steps.
 */
#ifndef __RADAR_REMOTEID_H__
#define __RADAR_REMOTEID_H__

#include <math.h>
#include <stdint.h>
#include <string.h>

namespace radar_remoteid {

constexpr size_t kMessageBytes = 25;
constexpr size_t kIdBytes = 20;
constexpr double kLatLonScale = 10000000.0;
constexpr float kAltitudeStepM = 0.5f;
constexpr float kAltitudeOffsetM = 1000.0f;
constexpr float kHorizontalSpeedStep = 0.25f;
constexpr float kHorizontalSpeedHighStep = 0.75f;

enum class MessageType : uint8_t {
    BASIC_ID = 0,
    LOCATION = 1,
    AUTH = 2,
    SELF_ID = 3,
    SYSTEM = 4,
    OPERATOR_ID = 5,
    PACKED = 0x0F,
};

struct Info {
    bool valid = false;
    bool hasBasicId = false;
    bool hasLocation = false;
    bool hasSystem = false;
    bool hasOperatorId = false;
    uint8_t uaType = 0; // ODID UA type nibble (0 = undeclared)
    char uasId[kIdBytes + 1] = {0};
    char operatorId[kIdBytes + 1] = {0};
    double lat = 0.0;
    double lon = 0.0;
    float altitudeM = 0.0f;
    float headingDeg = 0.0f;
    float speedMps = 0.0f;
    double operatorLat = 0.0;
    double operatorLon = 0.0;
};

inline uint16_t readLe16(const uint8_t *p) { return (uint16_t)(p[0] | ((uint16_t)p[1] << 8)); }

inline int32_t readLeI32(const uint8_t *p) {
    return (int32_t)((uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) |
                     ((uint32_t)p[3] << 24));
}

/*
 * The standard uses (0, 0) for "position unavailable", so a zeroed payload must
 * never be plotted as a contact in the Gulf of Guinea. Out-of-range values from
 * corrupt or spoofed frames are rejected the same way.
 */
inline bool plausiblePosition(double lat, double lon) {
    if (!(lat > -90.0 && lat < 90.0)) return false;
    if (!(lon > -180.0 && lon < 180.0)) return false;
    if (fabs(lat) < 1e-4 && fabs(lon) < 1e-4) return false;
    return true;
}

inline void copyTextId(char *dst, const uint8_t *src, size_t bytes) {
    size_t out = 0;
    for (size_t i = 0; i < bytes && src[i] != '\0'; ++i) {
        const uint8_t c = src[i];
        dst[out++] = (c >= 0x20 && c < 0x7F) ? (char)c : '?';
    }
    dst[out] = '\0';
    while (out > 0 && dst[out - 1] == ' ') dst[--out] = '\0';
}

/*
 * Decode one 25-byte message into `out`. Returns true only when the message
 * carried a field this radar can use (identity, position, operator or system);
 * authentication and self-description messages are ignored on purpose.
 */
inline bool decodeMessage(const uint8_t *msg, size_t len, Info &out) {
    if (msg == nullptr || len < kMessageBytes) return false;
    const uint8_t protocol = msg[0] & 0x0F;
    if (protocol > 2) return false; // legacy 0/1 and current 2 are the known layouts

    switch ((MessageType)(msg[0] >> 4)) {
        case MessageType::BASIC_ID: {
            char id[kIdBytes + 1] = {0};
            copyTextId(id, msg + 2, kIdBytes);
            if (id[0] == '\0') return false; // all-zero payload is not an identity
            out.hasBasicId = true;
            out.uaType = msg[1] & 0x0F;
            memcpy(out.uasId, id, sizeof(out.uasId));
            out.valid = true;
            return true;
        }
        case MessageType::LOCATION: {
            const uint8_t flags = msg[1];
            const double lat = (double)readLeI32(msg + 5) / kLatLonScale;
            const double lon = (double)readLeI32(msg + 9) / kLatLonScale;
            if (!plausiblePosition(lat, lon)) return false;

            const float heading = (float)msg[2] + ((flags & 0x02) ? 180.0f : 0.0f);
            float speed = (float)msg[3] * kHorizontalSpeedStep;
            if (flags & 0x01) {
                // Multiplier bit: coarse upper range, 0.75 m/s steps beyond 63.75 m/s.
                speed = (float)msg[3] * kHorizontalSpeedHighStep + 255.0f * kHorizontalSpeedStep;
            }
            const uint16_t altitudeGeo = readLe16(msg + 15);
            float altitude = (float)altitudeGeo * kAltitudeStepM - kAltitudeOffsetM;
            // 0xFFFF is the "unavailable" sentinel; anything beyond a plausible
            // flight envelope is dropped instead of shown as a real altitude.
            if (altitude < -500.0f || altitude > 20000.0f) altitude = 0.0f;

            out.hasLocation = true;
            out.lat = lat;
            out.lon = lon;
            out.headingDeg = heading;
            out.speedMps = speed;
            out.altitudeM = altitude;
            out.valid = true;
            return true;
        }
        case MessageType::SYSTEM: {
            const double opLat = (double)readLeI32(msg + 2) / kLatLonScale;
            const double opLon = (double)readLeI32(msg + 6) / kLatLonScale;
            if (plausiblePosition(opLat, opLon)) {
                out.hasSystem = true;
                out.operatorLat = opLat;
                out.operatorLon = opLon;
            }
            out.valid = true;
            return true;
        }
        case MessageType::OPERATOR_ID: {
            char id[kIdBytes + 1] = {0};
            copyTextId(id, msg + 2, kIdBytes);
            if (id[0] == '\0') return false;
            out.hasOperatorId = true;
            memcpy(out.operatorId, id, sizeof(out.operatorId));
            out.valid = true;
            return true;
        }
        default: return false;
    }
}

/*
 * Decode the service data payload, which may carry one message or several
 * concatenated 25-byte messages. Message packs (Wi-Fi NAN/Beacon style) are not
 * used by the BLE legacy transport and are ignored.
 */
inline bool decodeServiceData(const uint8_t *data, size_t len, Info &out) {
    if (data == nullptr || len < kMessageBytes) return false;
    bool decoded = false;
    for (size_t offset = 0; offset + kMessageBytes <= len; offset += kMessageBytes) {
        if (decodeMessage(data + offset, kMessageBytes, out)) decoded = true;
    }
    return decoded;
}

} // namespace radar_remoteid

#endif // __RADAR_REMOTEID_H__
