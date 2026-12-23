/*
 * Host-native unit tests for the RF Foxhunt Compass DSP (foxhunt_dsp.h) and
 * the Wireless Perimeter Tripwire wire protocol & node table (tripwire_proto.h).
 */
#include "modules/others/foxhunt_dsp.h"
#include "modules/others/tripwire_proto.h"
#include "unity_lite.h"

#include <cstring>

using namespace foxhunt_dsp;
using namespace tripwire;

TEST_CASE(foxhunt_initial_state_is_silent_and_cold) {
    FoxhuntTracker tr;
    tr.reset();
    ASSERT_FALSE(tr.initialized);
    ASSERT_EQ(tr.geigerIntervalMs(), 0U);
    ASSERT_TRUE(tr.grade() == ProximityGrade::COLD);
    ASSERT_EQ(tr.bodyNullDropDb(), 0);
    ASSERT_EQ(tr.filled, 0U);
}

TEST_CASE(foxhunt_rssi_smoothing_peak_and_body_null) {
    FoxhuntTracker tr;
    tr.reset(-85);

    // Strong signal locks peak and rises above floor.
    for (int i = 0; i < 20; ++i) tr.pushSample(-40);
    ASSERT_TRUE(tr.initialized);
    ASSERT_EQ(tr.peakDbm, -40);
    ASSERT_TRUE(tr.grade() == ProximityGrade::HOT || tr.grade() == ProximityGrade::LOCK);
    ASSERT_TRUE(tr.geigerIntervalMs() > 0U && tr.geigerIntervalMs() < 350U);

    // Turning body to block transmitter produces measurable positive null drop.
    for (int i = 0; i < 20; ++i) tr.pushSample(-62);
    ASSERT_EQ(tr.peakDbm, -40);
    ASSERT_TRUE(tr.bodyNullDropDb() >= 18);

    // Resetting peak re-anchors to current live sample.
    tr.resetPeak();
    ASSERT_EQ(tr.peakDbm, -62);
}

TEST_CASE(foxhunt_geiger_accelerates_and_squelches_below_floor) {
    FoxhuntTracker tr;
    tr.reset(-80);
    for (int i = 0; i < 15; ++i) tr.pushSample(-95);
    ASSERT_EQ(tr.geigerIntervalMs(), 0U);
    ASSERT_TRUE(tr.grade() == ProximityGrade::COLD);

    for (int i = 0; i < 25; ++i) tr.pushSample(-70);
    uint32_t warmInterval = tr.geigerIntervalMs();
    uint16_t warmFreq = tr.geigerFreqHz();
    ASSERT_TRUE(warmInterval > 0U);

    for (int i = 0; i < 25; ++i) tr.pushSample(-30);
    uint32_t lockInterval = tr.geigerIntervalMs();
    uint16_t lockFreq = tr.geigerFreqHz();
    ASSERT_TRUE(lockInterval > 0U && lockInterval < warmInterval);
    ASSERT_TRUE(lockFreq > warmFreq);
    ASSERT_TRUE(tr.grade() == ProximityGrade::LOCK);
}

TEST_CASE(foxhunt_history_ring_buffer_preserves_chronological_order) {
    FoxhuntTracker tr;
    tr.reset();
    for (int i = 0; i < 90; ++i) { tr.pushSample(-110 + (i % 60)); }
    ASSERT_EQ(tr.filled, HISTORY_LEN);
    // Most recent sample is i = 89 -> -110 + 29 = -81.
    ASSERT_EQ(tr.historyAt(HISTORY_LEN - 1), -81);
    // Oldest retained sample is i = 26 -> -110 + 26 = -84.
    ASSERT_EQ(tr.historyAt(0), -84);
}

TEST_CASE(foxhunt_clamps_out_of_range_rssi_and_floor) {
    FoxhuntTracker tr;
    tr.reset(-200);
    ASSERT_EQ(tr.floorDbm, MIN_FLOOR_DBM);
    tr.adjustFloor(500);
    ASSERT_EQ(tr.floorDbm, MAX_FLOOR_DBM);
    tr.pushSample(10);
    ASSERT_EQ(tr.liveDbm, MAX_RSSI_DBM);
    tr.pushSample(-250);
    ASSERT_EQ(tr.liveDbm, MIN_RSSI_DBM);
}

TEST_CASE(tripwire_packet_roundtrip_and_tamper_rejection) {
    const uint8_t grp = 3;
    const uint32_t key = groupAuthKey(grp);

    TripwirePacket tx;
    encodePacket(tx, grp, 0xA1B2, 42, AlertType::CSI_MOTION, Severity::ALERT, 87, 74, "NZ-A1B2", key);

    uint8_t wire[sizeof(TripwirePacket)];
    std::memcpy(wire, &tx, sizeof(wire));

    TripwirePacket rx;
    ASSERT_TRUE(decodeAndValidatePacket(wire, sizeof(wire), grp, key, rx));
    ASSERT_EQ(rx.nodeId, 0xA1B2);
    ASSERT_EQ(rx.seq, 42);
    ASSERT_EQ(rx.batteryPct, 87);
    ASSERT_EQ(rx.sensorMetric, 74);

    // Wrong group ID or key must fail.
    ASSERT_FALSE(decodeAndValidatePacket(wire, sizeof(wire), 4, groupAuthKey(4), rx));
    ASSERT_FALSE(decodeAndValidatePacket(wire, sizeof(wire), grp, key ^ 1U, rx));
    // Truncated packet must fail.
    ASSERT_FALSE(decodeAndValidatePacket(wire, sizeof(wire) - 1, grp, key, rx));

    // Flipping any payload byte invalidates the MAC tag.
    wire[8] ^= 0x01;
    ASSERT_FALSE(decodeAndValidatePacket(wire, sizeof(wire), grp, key, rx));
}

TEST_CASE(tripwire_node_table_dedup_alerts_ack_and_timeout) {
    NodeTable tbl;
    tbl.clear();

    const uint8_t grp = 1;
    const uint32_t key = groupAuthKey(grp);
    TripwirePacket pkt;

    // Heartbeat registers node without triggering alarm.
    encodePacket(pkt, grp, 0x1001, 1, AlertType::HEARTBEAT, Severity::OK, 95, 0, "SCOUT1", key);
    ASSERT_FALSE(tbl.upsert(pkt, -62, 1000));
    ASSERT_EQ(tbl.activeCount(), 1U);
    ASSERT_EQ(tbl.unackedAlertCount(), 0U);

    // Motion alert with new seq triggers alarm once; duplicate seq burst does not double-count.
    encodePacket(pkt, grp, 0x1001, 2, AlertType::CSI_MOTION, Severity::ALERT, 94, 88, "SCOUT1", key);
    ASSERT_TRUE(tbl.upsert(pkt, -60, 2000));
    ASSERT_FALSE(tbl.upsert(pkt, -59, 2020));
    ASSERT_EQ(tbl.unackedAlertCount(), 1U);
    ASSERT_EQ(tbl.slots[0].alertCount, 1U);
    ASSERT_EQ(tbl.slots[0].linkRssi, -59);

    // Acknowledge clears unacked count while keeping node history.
    tbl.acknowledgeAll();
    ASSERT_EQ(tbl.unackedAlertCount(), 0U);

    // Node is marked lost after timeout.
    ASSERT_FALSE(tbl.isLost(0, 20000));
    ASSERT_TRUE(tbl.isLost(0, 60000));
}

TEST_CASE(tripwire_node_table_evicts_oldest_when_full) {
    NodeTable tbl;
    tbl.clear();
    const uint32_t key = groupAuthKey(2);

    for (uint16_t i = 0; i < MAX_NODES; ++i) {
        TripwirePacket pkt;
        encodePacket(pkt, 2, static_cast<uint16_t>(0x2000 + i), 1, AlertType::HEARTBEAT, Severity::OK, 90, 0, "N", key);
        tbl.upsert(pkt, -70, 1000U + i * 100U);
    }
    ASSERT_EQ(tbl.activeCount(), MAX_NODES);

    // Inserting a 9th node evicts the oldest entry (nodeId 0x2000 at t=1000).
    TripwirePacket extra;
    encodePacket(extra, 2, 0x9999, 1, AlertType::MANUAL_SOS, Severity::SOS, 50, 100, "SOS", key);
    ASSERT_TRUE(tbl.upsert(extra, -55, 5000U));
    ASSERT_EQ(tbl.activeCount(), MAX_NODES);

    bool foundOldest = false;
    bool foundExtra = false;
    for (size_t i = 0; i < MAX_NODES; ++i) {
        if (tbl.slots[i].nodeId == 0x2000) foundOldest = true;
        if (tbl.slots[i].nodeId == 0x9999) foundExtra = true;
    }
    ASSERT_FALSE(foundOldest);
    ASSERT_TRUE(foundExtra);
}

int main() { return nezha_test::runAll("Off-Grid Foxhunt & Perimeter Tripwire"); }
