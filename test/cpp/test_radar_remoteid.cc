/*
 * Host-native tests for the ASTM F3411 Remote ID decoder. The vectors are built
 * field by field from the reference wire layout so a scaling or offset mistake
 * fails here instead of on hardware, where a wrong altitude would be shown as
 * real telemetry.
 */
#include "modules/others/radar_remoteid.h"
#include "unity_lite.h"

#include <cmath>
#include <cstring>

using namespace radar_remoteid;

namespace {

void putI32Le(uint8_t *p, int32_t value) {
    p[0] = (uint8_t)(value & 0xFF);
    p[1] = (uint8_t)((value >> 8) & 0xFF);
    p[2] = (uint8_t)((value >> 16) & 0xFF);
    p[3] = (uint8_t)((value >> 24) & 0xFF);
}

void putU16Le(uint8_t *p, uint16_t value) {
    p[0] = (uint8_t)(value & 0xFF);
    p[1] = (uint8_t)((value >> 8) & 0xFF);
}

uint8_t header(MessageType type, uint8_t protocol = 2) {
    return (uint8_t)(((uint8_t)type << 4) | (protocol & 0x0F));
}

void makeLocation(uint8_t *msg, double lat, double lon) {
    memset(msg, 0, kMessageBytes);
    msg[0] = header(MessageType::LOCATION);
    msg[1] = 0x00; // no multipliers, height type 0, status 0
    msg[2] = 90;   // heading
    msg[3] = 40;   // 40 * 0.25 = 10 m/s
    msg[4] = 0;
    putI32Le(msg + 5, (int32_t)llround(lat * kLatLonScale));
    putI32Le(msg + 9, (int32_t)llround(lon * kLatLonScale));
    putU16Le(msg + 13, 2200); // baro: 100 m
    putU16Le(msg + 15, 2400); // geo: 200 m
    putU16Le(msg + 17, 1200); // height above takeoff: -400 m (not used)
}

} // namespace

TEST_CASE(location_message_decodes_position_and_kinematics) {
    uint8_t msg[kMessageBytes];
    makeLocation(msg, 37.7749, -122.4194);
    Info info;
    ASSERT_TRUE(decodeMessage(msg, kMessageBytes, info));
    ASSERT_TRUE(info.valid && info.hasLocation);
    ASSERT_TRUE(std::fabs(info.lat - 37.7749) < 1e-6);
    ASSERT_TRUE(std::fabs(info.lon + 122.4194) < 1e-6);
    ASSERT_TRUE(std::fabs(info.altitudeM - 200.0f) < 0.01f); // geo altitude, 0.5 m steps
    ASSERT_TRUE(std::fabs(info.headingDeg - 90.0f) < 0.01f);
    ASSERT_TRUE(std::fabs(info.speedMps - 10.0f) < 0.01f);
}

TEST_CASE(location_multiplier_bits_scale_heading_and_speed) {
    uint8_t msg[kMessageBytes];
    makeLocation(msg, 37.7749, -122.4194);
    msg[1] = 0x03; // speed multiplier + westward/eastward 180 deg flip
    msg[2] = 45;
    msg[3] = 0;
    Info info;
    ASSERT_TRUE(decodeMessage(msg, kMessageBytes, info));
    ASSERT_TRUE(std::fabs(info.headingDeg - 225.0f) < 0.01f);
    // 0 * 0.75 + 255 * 0.25 = 63.75 m/s
    ASSERT_TRUE(std::fabs(info.speedMps - 63.75f) < 0.01f);
}

TEST_CASE(basic_id_and_operator_id_are_trimmed_to_ascii) {
    uint8_t msg[kMessageBytes];
    memset(msg, 0, sizeof(msg));
    msg[0] = header(MessageType::BASIC_ID);
    msg[1] = 0x02; // ID type 0, UA type 2 (multirotor)
    memcpy(msg + 2, "TEST-UAS-0001", 13);
    Info info;
    ASSERT_TRUE(decodeMessage(msg, kMessageBytes, info));
    ASSERT_TRUE(info.hasBasicId);
    ASSERT_EQ((int)info.uaType, 2);
    ASSERT_STREQ(info.uasId, "TEST-UAS-0001");

    uint8_t op[kMessageBytes];
    memset(op, 0, sizeof(op));
    op[0] = header(MessageType::OPERATOR_ID);
    op[1] = 0;
    memcpy(op + 2, "OP-1234", 7);
    Info opInfo;
    ASSERT_TRUE(decodeMessage(op, kMessageBytes, opInfo));
    ASSERT_TRUE(opInfo.hasOperatorId);
    ASSERT_STREQ(opInfo.operatorId, "OP-1234");
}

TEST_CASE(system_message_yields_operator_position) {
    uint8_t msg[kMessageBytes];
    memset(msg, 0, sizeof(msg));
    msg[0] = header(MessageType::SYSTEM);
    msg[1] = 0x00;
    putI32Le(msg + 2, (int32_t)llround(37.7700 * kLatLonScale));
    putI32Le(msg + 6, (int32_t)llround(-122.4100 * kLatLonScale));
    Info info;
    ASSERT_TRUE(decodeMessage(msg, kMessageBytes, info));
    ASSERT_TRUE(info.hasSystem);
    ASSERT_TRUE(std::fabs(info.operatorLat - 37.7700) < 1e-6);
    ASSERT_TRUE(std::fabs(info.operatorLon + 122.4100) < 1e-6);
}

TEST_CASE(concatenated_messages_merge_into_one_record) {
    uint8_t payload[2 * kMessageBytes];
    makeLocation(payload, 37.7749, -122.4194);
    uint8_t basic[kMessageBytes];
    memset(basic, 0, sizeof(basic));
    basic[0] = header(MessageType::BASIC_ID);
    basic[1] = 0x02;
    memcpy(basic + 2, "DRONE-XYZ", 9);
    memcpy(payload + kMessageBytes, basic, kMessageBytes);

    Info info;
    ASSERT_TRUE(decodeServiceData(payload, sizeof(payload), info));
    ASSERT_TRUE(info.hasLocation && info.hasBasicId);
    ASSERT_STREQ(info.uasId, "DRONE-XYZ");
}

TEST_CASE(corrupt_and_unavailable_frames_are_rejected) {
    uint8_t zero[kMessageBytes] = {0};
    Info info;
    ASSERT_FALSE(decodeServiceData(zero, kMessageBytes, info));
    ASSERT_FALSE(info.valid);

    uint8_t msg[kMessageBytes];
    makeLocation(msg, 37.7749, -122.4194);
    msg[1] = 0x00;
    putI32Le(msg + 5, 0); // (0, 0) means "position unavailable"
    putI32Le(msg + 9, 0);
    Info unavailable;
    ASSERT_FALSE(decodeMessage(msg, kMessageBytes, unavailable));

    makeLocation(msg, 37.7749, -122.4194);
    putI32Le(msg + 5, (int32_t)(100LL * kLatLonScale)); // 100 deg latitude is invalid
    Info outOfRange;
    ASSERT_FALSE(decodeMessage(msg, kMessageBytes, outOfRange));

    makeLocation(msg, 37.7749, -122.4194);
    msg[0] = header(MessageType::LOCATION, 0x0F); // unknown protocol version
    Info future;
    ASSERT_FALSE(decodeMessage(msg, kMessageBytes, future));

    ASSERT_FALSE(decodeMessage(msg, kMessageBytes - 1, future));
    Info nullInfo;
    ASSERT_FALSE(decodeServiceData(nullptr, kMessageBytes, nullInfo));
}

TEST_CASE(authentication_and_self_id_are_ignored) {
    uint8_t msg[kMessageBytes];
    memset(msg, 0, sizeof(msg));
    msg[0] = header(MessageType::AUTH);
    Info info;
    ASSERT_FALSE(decodeMessage(msg, kMessageBytes, info));
    msg[0] = header(MessageType::SELF_ID);
    ASSERT_FALSE(decodeMessage(msg, kMessageBytes, info));
    msg[0] = header(MessageType::PACKED, 2);
    ASSERT_FALSE(decodeMessage(msg, kMessageBytes, info));
}

int main() { return nezha_test::runAll("Radar Remote ID (ASTM F3411) Decoder"); }
