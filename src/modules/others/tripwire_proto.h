#ifndef __TRIPWIRE_PROTO_H__
#define __TRIPWIRE_PROTO_H__

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace tripwire {

static constexpr uint8_t PROTO_MAGIC_0 = 'N';
static constexpr uint8_t PROTO_MAGIC_1 = 'T';
static constexpr uint8_t PROTO_VERSION = 1;
static constexpr size_t MAX_NODES = 8;
static constexpr uint32_t DEFAULT_LOST_MS = 45000;

enum class AlertType : uint8_t {
    HEARTBEAT = 0,
    CSI_MOTION = 1,
    WIFI_DEAUTH = 2,
    AUDIO_NOISE = 3,
    MANUAL_SOS = 4,
};

enum class Severity : uint8_t {
    OK = 0,
    WATCH = 1,
    ALERT = 2,
    SOS = 3,
};

/*
 * Compact 24-byte fixed wire frame for off-grid ESP-NOW tripwire telemetry.
 * Packed layout ensures identical wire bytes across ESP32, ESP32-S3, and host
 * unit tests without dynamic serialization overhead.
 */
struct __attribute__((packed)) TripwirePacket {
    uint8_t magic[2];
    uint8_t version;
    uint8_t groupId;
    uint16_t nodeId;
    uint16_t seq;
    uint8_t alertType;
    uint8_t severity;
    uint8_t batteryPct;
    int8_t sensorMetric;
    char label[8];
    uint32_t macTag;
};

static_assert(sizeof(TripwirePacket) == 24, "TripwirePacket wire size must stay 24 bytes");

/* Derive a deterministic 32-bit authentication key from the pairing group ID. */
inline uint32_t groupAuthKey(uint8_t groupId) {
    uint32_t h = 0x811C9DC5UL ^ (static_cast<uint32_t>(groupId) * 0x9E3779B1UL);
    h ^= h >> 16;
    h *= 0x85EBCA6BUL;
    h ^= h >> 13;
    h *= 0xC2B2AE35UL;
    h ^= h >> 16;
    return h;
}

/* Keyed FNV-1a + Murmur3 finalizer over the first 20 bytes of the wire frame. */
inline uint32_t computePacketTag(const TripwirePacket &pkt, uint32_t authKey) {
    const uint8_t *raw = reinterpret_cast<const uint8_t *>(&pkt);
    uint32_t h = 0x811C9DC5UL ^ authKey;
    for (size_t i = 0; i < 20; ++i) {
        h ^= static_cast<uint32_t>(raw[i]);
        h *= 0x01000193UL;
    }
    h ^= authKey >> 7;
    h ^= h >> 16;
    h *= 0x85EBCA6BUL;
    h ^= h >> 13;
    h *= 0xC2B2AE35UL;
    h ^= h >> 16;
    return h;
}

inline void encodePacket(
    TripwirePacket &out, uint8_t groupId, uint16_t nodeId, uint16_t seq, AlertType type, Severity sev,
    uint8_t batteryPct, int8_t metric, const char *label, uint32_t authKey
) {
    std::memset(&out, 0, sizeof(out));
    out.magic[0] = PROTO_MAGIC_0;
    out.magic[1] = PROTO_MAGIC_1;
    out.version = PROTO_VERSION;
    out.groupId = groupId;
    out.nodeId = nodeId;
    out.seq = seq;
    out.alertType = static_cast<uint8_t>(type);
    out.severity = static_cast<uint8_t>(sev);
    out.batteryPct = batteryPct;
    out.sensorMetric = metric;
    if (label) {
        for (size_t i = 0; i < sizeof(out.label) && label[i] != '\0'; ++i) { out.label[i] = label[i]; }
    }
    out.macTag = computePacketTag(out, authKey);
}

inline bool decodeAndValidatePacket(
    const uint8_t *buf, size_t len, uint8_t expectedGroup, uint32_t authKey, TripwirePacket &out
) {
    if (!buf || len != sizeof(TripwirePacket)) return false;
    std::memcpy(&out, buf, sizeof(TripwirePacket));
    if (out.magic[0] != PROTO_MAGIC_0 || out.magic[1] != PROTO_MAGIC_1) return false;
    if (out.version != PROTO_VERSION) return false;
    if (out.groupId != expectedGroup) return false;
    if (out.alertType > static_cast<uint8_t>(AlertType::MANUAL_SOS)) return false;
    if (out.severity > static_cast<uint8_t>(Severity::SOS)) return false;
    if (out.macTag != computePacketTag(out, authKey)) return false;
    return true;
}

inline const char *alertLabel(AlertType t) {
    switch (t) {
        case AlertType::CSI_MOTION: return "MOTION";
        case AlertType::WIFI_DEAUTH: return "DEAUTH";
        case AlertType::AUDIO_NOISE: return "NOISE";
        case AlertType::MANUAL_SOS: return "SOS!";
        case AlertType::HEARTBEAT:
        default: return "OK";
    }
}

inline const char *severityLabel(Severity s) {
    switch (s) {
        case Severity::SOS: return "SOS";
        case Severity::ALERT: return "ALERT";
        case Severity::WATCH: return "WATCH";
        case Severity::OK:
        default: return "OK";
    }
}

struct NodeSlot {
    bool used = false;
    uint16_t nodeId = 0;
    uint16_t lastSeq = 0;
    bool hasSeq = false;
    AlertType lastAlert = AlertType::HEARTBEAT;
    Severity severity = Severity::OK;
    uint8_t batteryPct = 255;
    int8_t linkRssi = -120;
    int8_t sensorMetric = 0;
    uint32_t lastSeenMs = 0;
    uint32_t alertCount = 0;
    bool unackedAlert = false;
    char label[9] = {};
};

/*
 * Bounded 8-node guard tracker for the handheld receiver HUD.
 * Deduplicates burst retransmissions by sequence number and evicts the oldest
 * idle slot when full so worst-case memory stays constant (~320 bytes).
 */
struct NodeTable {
    NodeSlot slots[MAX_NODES];

    void clear() {
        for (size_t i = 0; i < MAX_NODES; ++i) slots[i] = NodeSlot();
    }

    /*
     * Inserts or updates a node record from a validated wire packet.
     * Returns true when this packet represents a NEW alert/SOS event that
     * should fire an audible alarm (false for heartbeats or duplicate seq).
     */
    bool upsert(const TripwirePacket &pkt, int8_t linkRssi, uint32_t nowMs) {
        int match = -1;
        int empty = -1;
        int oldestIdx = 0;
        uint32_t oldestAge = 0;

        for (size_t i = 0; i < MAX_NODES; ++i) {
            if (slots[i].used) {
                if (slots[i].nodeId == pkt.nodeId) {
                    match = static_cast<int>(i);
                    break;
                }
                uint32_t age = nowMs - slots[i].lastSeenMs;
                if (age >= oldestAge) {
                    oldestAge = age;
                    oldestIdx = static_cast<int>(i);
                }
            } else if (empty < 0) {
                empty = static_cast<int>(i);
            }
        }

        int idx = (match >= 0) ? match : ((empty >= 0) ? empty : oldestIdx);
        NodeSlot &slot = slots[idx];
        const bool isNewNode = (match < 0);
        const bool duplicateSeq = (!isNewNode && slot.hasSeq && slot.lastSeq == pkt.seq);

        if (isNewNode) {
            slot = NodeSlot();
            slot.used = true;
            slot.nodeId = pkt.nodeId;
        }

        slot.lastSeenMs = nowMs;
        slot.linkRssi = linkRssi;
        slot.batteryPct = pkt.batteryPct;
        slot.sensorMetric = pkt.sensorMetric;
        std::memcpy(slot.label, pkt.label, 8);
        slot.label[8] = '\0';

        if (duplicateSeq) return false;

        slot.lastSeq = pkt.seq;
        slot.hasSeq = true;
        slot.lastAlert = static_cast<AlertType>(pkt.alertType);
        slot.severity = static_cast<Severity>(pkt.severity);

        const bool isAlarm = (slot.severity == Severity::ALERT || slot.severity == Severity::SOS);
        if (isAlarm) {
            slot.alertCount++;
            slot.unackedAlert = true;
            return true;
        }
        return false;
    }

    bool isLost(size_t idx, uint32_t nowMs, uint32_t timeoutMs = DEFAULT_LOST_MS) const {
        if (idx >= MAX_NODES || !slots[idx].used) return false;
        return (nowMs - slots[idx].lastSeenMs) > timeoutMs;
    }

    size_t activeCount() const {
        size_t n = 0;
        for (size_t i = 0; i < MAX_NODES; ++i) {
            if (slots[i].used) n++;
        }
        return n;
    }

    size_t unackedAlertCount() const {
        size_t n = 0;
        for (size_t i = 0; i < MAX_NODES; ++i) {
            if (slots[i].used && slots[i].unackedAlert) n++;
        }
        return n;
    }

    void acknowledgeAll() {
        for (size_t i = 0; i < MAX_NODES; ++i) {
            if (slots[i].used) slots[i].unackedAlert = false;
        }
    }
};

} // namespace tripwire

#endif // __TRIPWIRE_PROTO_H__
