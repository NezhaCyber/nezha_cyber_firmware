#include <sdkconfig.h>
#if !defined(LITE_VERSION) && !defined(CONFIG_IDF_TARGET_ESP32P4)
#include "perimeter_tripwire.h"
#include "tripwire_proto.h"

#include "core/display.h"
#include "core/i18n.h"
#include "core/logging/nzlog.h"
#include "core/mykeyboard.h"
#include "core/radio_mem.h"
#include "core/settings.h"
#include "core/utils.h"
#include "core/wifi/wifi_common.h"
#include "modules/others/audio.h"
#include "modules/wifi/csi_radar_dsp.h"
#include <WiFi.h>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <esp_now.h>
#include <esp_wifi.h>
#include <globals.h>
#include <interface.h>

#if defined(HAS_MICROPHONE)
#include "modules/others/mic.h"
#endif

namespace {

static constexpr uint8_t kTripwireChannel = 1;
static constexpr uint8_t kMaxGroupId = 8;
static constexpr size_t kRxQueueDepth = 8;
static constexpr uint8_t kBroadcastMac[6] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};

static uint8_t s_selectedGroup = 1;

struct RawRxItem {
    uint8_t bytes[sizeof(tripwire::TripwirePacket)];
    int8_t rssi;
    uint32_t rxMs;
};

struct ReceiverRuntime {
    portMUX_TYPE mux;
    RawRxItem queue[kRxQueueDepth];
    size_t head;
    size_t tail;
    size_t count;
    tripwire::NodeTable nodes;
    uint32_t totalRxValid;
    uint32_t totalRxDropped;
};

struct GuardRuntime {
    portMUX_TYPE mux;
    csi_radar::CsiMotionTracker csi;
    uint32_t winDeauth;
    uint32_t rxFrames;
    int8_t lastRssi;
    uint16_t nodeId;
    uint16_t seq;
    uint32_t alertsSent;
    uint32_t heartbeatsSent;
    char label[9];
};

static ReceiverRuntime *s_rxRt = nullptr;
static GuardRuntime *s_guardRt = nullptr;

static uint16_t deriveNodeId() {
    uint8_t mac[6] = {};
    esp_wifi_get_mac(WIFI_IF_STA, mac);
    return static_cast<uint16_t>((static_cast<uint16_t>(mac[4]) << 8) | mac[5]);
}

static uint8_t readBatteryClamped() {
    int b = getBattery();
    if (b < 0 || b > 100) return 255;
    return static_cast<uint8_t>(b);
}

static void onTripwireRecv(const esp_now_recv_info_t *info, const uint8_t *data, int len) {
    ReceiverRuntime *rt = s_rxRt;
    if (!rt || !info || !data || len != static_cast<int>(sizeof(tripwire::TripwirePacket))) return;

    int8_t rssi = info->rx_ctrl ? static_cast<int8_t>(info->rx_ctrl->rssi) : -100;
    uint32_t now = millis();

    portENTER_CRITICAL(&rt->mux);
    if (rt->count < kRxQueueDepth) {
        RawRxItem &slot = rt->queue[rt->tail];
        std::memcpy(slot.bytes, data, sizeof(slot.bytes));
        slot.rssi = rssi;
        slot.rxMs = now;
        rt->tail = (rt->tail + 1) % kRxQueueDepth;
        rt->count++;
    } else {
        rt->totalRxDropped++;
    }
    portEXIT_CRITICAL(&rt->mux);
}

static void guardPromiscCb(void *buf, wifi_promiscuous_pkt_type_t type) {
    GuardRuntime *rt = s_guardRt;
    if (!rt || !buf) return;
    if (type != WIFI_PKT_MGMT && type != WIFI_PKT_DATA) return;

    const wifi_promiscuous_pkt_t *pkt = static_cast<const wifi_promiscuous_pkt_t *>(buf);
    if (pkt->rx_ctrl.sig_len < 24) return;
    const uint8_t *p = pkt->payload;
    uint8_t subtype = p[0] & 0xF0;
    int8_t rssi = pkt->rx_ctrl.rssi;

    portENTER_CRITICAL(&rt->mux);
    rt->rxFrames++;
    rt->lastRssi = rssi;
    if (type == WIFI_PKT_MGMT && (subtype == 0xC0 || subtype == 0xA0)) {
        rt->winDeauth++;
    } else {
        rt->csi.feedRssiSample(rssi);
    }
    portEXIT_CRITICAL(&rt->mux);
}

/*
 * Enable Wi-Fi STA with both standard 802.11b/g/n (so Guard sensors still see
 * ambient frames and deauths) and ESP-NOW Long-Range (LR) compatibility.
 */
static bool startEspNowRadio(bool registerRecv) {
    cleanlyStopWebUiForWiFiFeature();
    if (!radioHasMemForWifi()) return false;

    WiFi.mode(WIFI_STA);
    WiFi.disconnect();
    esp_wifi_set_protocol(
        WIFI_IF_STA, WIFI_PROTOCOL_11B | WIFI_PROTOCOL_11G | WIFI_PROTOCOL_11N | WIFI_PROTOCOL_LR
    );
    esp_wifi_set_channel(kTripwireChannel, WIFI_SECOND_CHAN_NONE);

    if (esp_now_init() != ESP_OK) {
        displayError("ESP-NOW init failed", true);
        wifiDisconnect();
        return false;
    }

    esp_now_peer_info_t peer = {};
    std::memcpy(peer.peer_addr, kBroadcastMac, 6);
    peer.channel = kTripwireChannel;
    peer.encrypt = false;
    if (esp_now_add_peer(&peer) != ESP_OK) {
        esp_now_deinit();
        displayError("ESP-NOW peer failed", true);
        wifiDisconnect();
        return false;
    }

    if (registerRecv) esp_now_register_recv_cb(onTripwireRecv);
    return true;
}

static void stopEspNowRadio() {
    esp_wifi_set_promiscuous(false);
    esp_wifi_set_promiscuous_rx_cb(nullptr);
    esp_now_unregister_recv_cb();
    esp_now_deinit();
    esp_wifi_set_protocol(WIFI_IF_STA, WIFI_PROTOCOL_11B | WIFI_PROTOCOL_11G | WIFI_PROTOCOL_11N);
    wifiDisconnect();
}

static bool sendTripwireBurst(
    GuardRuntime *rt, uint8_t groupId, tripwire::AlertType type, tripwire::Severity sev, int8_t metric,
    uint8_t repeats
) {
    if (!rt) return false;
    tripwire::TripwirePacket pkt;
    rt->seq++;
    tripwire::encodePacket(
        pkt, groupId, rt->nodeId, rt->seq, type, sev, readBatteryClamped(), metric, rt->label,
        tripwire::groupAuthKey(groupId)
    );

    bool anyOk = false;
    for (uint8_t i = 0; i < repeats; ++i) {
        if (esp_now_send(kBroadcastMac, reinterpret_cast<const uint8_t *>(&pkt), sizeof(pkt)) == ESP_OK) {
            anyOk = true;
        }
        if (i + 1 < repeats) vTaskDelay(pdMS_TO_TICKS(18));
    }
    return anyOk;
}

static uint16_t severityColor(tripwire::Severity sev, bool lost) {
    if (lost) return uiTextMutedColor();
    switch (sev) {
        case tripwire::Severity::SOS: return TFT_MAGENTA;
        case tripwire::Severity::ALERT: return TFT_RED;
        case tripwire::Severity::WATCH: return TFT_YELLOW;
        case tripwire::Severity::OK:
        default: return TFT_GREEN;
    }
}

static void drawTripwireHeader(const char *titleKey, const char *badge, uint16_t badgeCol) {
    const uint16_t bg = bruceConfig.bgColor;
    const int hy = STATUS_BAR_HEIGHT - 2;
    const int hh = (tftHeight >= 200) ? 20 : 16;
    tft.fillRect(0, hy, tftWidth, hh + 2, bg);

    int tx = 8;
#if defined(HAS_TOUCH)
    int cy = hy + hh / 2;
    tft.drawLine(14, cy - 4, 9, cy, uiTextMutedColor());
    tft.drawLine(9, cy, 14, cy + 4, uiTextMutedColor());
    tx = 22;
#endif
    uiDrawText16(bruce_i18n::tr(titleKey), tx, hy + 1, tftWidth - tx - 92, uiTextBrightColor(), bg, 0);
    tft.setTextSize(FP);
    tft.setTextColor(badgeCol, bg);
    tft.drawRightString(badge, tftWidth - 6, hy + (hh - LH * FP) / 2, 1);
    tft.drawFastHLine(4, hy + hh + 1, tftWidth - 8, uiBorderDimColor());
}

static void renderReceiverHud(
    const ReceiverRuntime &rt, uint8_t groupId, bool audioOn, uint32_t nowMs
) {
    const uint16_t bg = bruceConfig.bgColor;
    const uint16_t surf = uiSurfaceColor();
    const uint16_t bdim = uiBorderDimColor();
    const uint16_t bright = uiTextBrightColor();
    const uint16_t muted = uiTextMutedColor();
    const bool compact = (tftHeight < 170);

    size_t unacked = rt.nodes.unackedAlertCount();
    char badge[20];
    std::snprintf(badge, sizeof(badge), "G%u %s", static_cast<unsigned>(groupId), audioOn ? "SFX" : "MUTE");
    drawTripwireHeader("Tripwire HUD", badge, unacked > 0 ? TFT_RED : bruceConfig.priColor);

    const int pad = compact ? 4 : 8;
    const int cardW = tftWidth - pad * 2;
    const int topY = STATUS_BAR_HEIGHT + (compact ? 18 : 22);
    const int bannerH = compact ? 20 : 28;
    const int listY = topY + bannerH + (compact ? 4 : 6);
    const int footerH = compact ? 11 : 14;
    const int listH = tftHeight - listY - footerH - 2;

    // Status banner
    uint16_t bannerCol = (unacked > 0) ? TFT_RED : surf;
    uint16_t bannerTxt = (unacked > 0) ? TFT_WHITE : bright;
    tft.fillRoundRect(pad, topY, cardW, bannerH, 5, bannerCol);
    tft.drawRoundRect(pad, topY, cardW, bannerH, 5, unacked > 0 ? TFT_YELLOW : bdim);

    char sumBuf[48];
    if (unacked > 0) {
        std::snprintf(
            sumBuf, sizeof(sumBuf), "ALERT! %u NODE(S)  RX:%lu", static_cast<unsigned>(unacked),
            static_cast<unsigned long>(rt.totalRxValid)
        );
    } else {
        std::snprintf(
            sumBuf, sizeof(sumBuf), "ARMED CH%u  NODES:%u  RX:%lu", static_cast<unsigned>(kTripwireChannel),
            static_cast<unsigned>(rt.nodes.activeCount()), static_cast<unsigned long>(rt.totalRxValid)
        );
    }
    tft.setTextSize(FP);
    tft.setTextColor(bannerTxt, bannerCol);
    tft.drawCentreString(sumBuf, pad + cardW / 2, topY + (bannerH - LH * FP) / 2, 1);

    // Paired Guard Node list
    tft.fillRoundRect(pad, listY, cardW, listH, 5, surf);
    tft.drawRoundRect(pad, listY, cardW, listH, 5, bdim);

    const int rowH = compact ? 14 : 18;
    const int maxRows = max(1, (listH - 8) / rowH);
    int drawn = 0;
    for (size_t i = 0; i < tripwire::MAX_NODES && drawn < maxRows; ++i) {
        const tripwire::NodeSlot &s = rt.nodes.slots[i];
        if (!s.used) continue;

        bool lost = rt.nodes.isLost(i, nowMs);
        uint16_t rowCol = severityColor(s.severity, lost);
        int ry = listY + 4 + drawn * rowH;

        tft.fillCircle(pad + 9, ry + rowH / 2 - 1, compact ? 2 : 3, rowCol);

        uint32_t ageSec = (nowMs - s.lastSeenMs) / 1000U;
        const char *stStr = lost ? "LOST" : tripwire::alertLabel(s.lastAlert);
        char line[56];
        if (s.batteryPct <= 100) {
            std::snprintf(
                line, sizeof(line), "%04X %-6s %ddB %u%% %lus", static_cast<unsigned>(s.nodeId), stStr,
                static_cast<int>(s.linkRssi), static_cast<unsigned>(s.batteryPct),
                static_cast<unsigned long>(ageSec)
            );
        } else {
            std::snprintf(
                line, sizeof(line), "%04X %-6s %ddB --%% %lus", static_cast<unsigned>(s.nodeId), stStr,
                static_cast<int>(s.linkRssi), static_cast<unsigned long>(ageSec)
            );
        }

        tft.setTextColor(s.unackedAlert ? TFT_RED : (lost ? muted : bright), surf);
        tft.drawString(line, pad + 16, ry + (rowH - LH * FP) / 2, 1);
        drawn++;
    }

    if (drawn == 0) {
        tft.setTextColor(muted, surf);
        tft.drawCentreString(
            bruce_i18n::tr("Waiting for Guard Nodes..."), pad + cardW / 2, listY + listH / 2 - 4, 1
        );
    }

    tft.fillRect(0, tftHeight - footerH, tftWidth, footerH, bg);
    tft.setTextColor(muted, bg);
    tft.drawCentreString(
        compact ? "UP/DN:Grp SEL:Ack LR:Sfx ESC:Out" : "UP/DN=Group  SEL=Ack Alarm  LR=Mute  ESC=Exit",
        tftWidth / 2, tftHeight - footerH + 1, 1
    );
}

static const char *guardSensorName(TripwireGuardSensor s) {
    switch (s) {
        case TripwireGuardSensor::CSI_MOTION: return "RF MOTION";
        case TripwireGuardSensor::WIFI_DEAUTH: return "DEAUTH";
        case TripwireGuardSensor::AUDIO_NOISE: return "AUDIO";
        default: return "GUARD";
    }
}

static void renderGuardHud(
    const GuardRuntime &rt, TripwireGuardSensor sensor, uint8_t groupId, const char *statusText,
    uint16_t statusCol, int metricVal
) {
    const uint16_t bg = bruceConfig.bgColor;
    const uint16_t surf = uiSurfaceColor();
    const uint16_t bdim = uiBorderDimColor();
    const uint16_t bright = uiTextBrightColor();
    const uint16_t muted = uiTextMutedColor();
    const bool compact = (tftHeight < 170);

    char badge[20];
    std::snprintf(
        badge, sizeof(badge), "G%u %04X", static_cast<unsigned>(groupId), static_cast<unsigned>(rt.nodeId)
    );
    drawTripwireHeader("Guard Node", badge, bruceConfig.priColor);

    const int pad = compact ? 5 : 10;
    const int cardW = tftWidth - pad * 2;
    const int topY = STATUS_BAR_HEIGHT + (compact ? 20 : 26);
    const int footerH = compact ? 11 : 14;
    const int cardH = tftHeight - topY - footerH - 4;

    tft.fillRoundRect(pad, topY, cardW, cardH, 6, surf);
    tft.drawRoundRect(pad, topY, cardW, cardH, 6, statusCol);

    tft.setTextSize(compact ? FM : FG);
    tft.setTextColor(statusCol, surf);
    tft.drawCentreString(statusText, pad + cardW / 2, topY + (compact ? 8 : 14), 1);

    tft.setTextSize(FP);
    char row1[44];
    std::snprintf(
        row1, sizeof(row1), "SENSOR:%s  VAL:%d", guardSensorName(sensor), metricVal
    );
    tft.setTextColor(bright, surf);
    tft.drawCentreString(row1, pad + cardW / 2, topY + (compact ? 32 : 52), 1);

    char row2[44];
    std::snprintf(
        row2, sizeof(row2), "ALERTS:%lu  HB:%lu  BAT:%d%%", static_cast<unsigned long>(rt.alertsSent),
        static_cast<unsigned long>(rt.heartbeatsSent), getBattery()
    );
    tft.setTextColor(muted, surf);
    tft.drawCentreString(row2, pad + cardW / 2, topY + (compact ? 46 : 70), 1);

    if (!compact) {
        char row3[44];
        std::snprintf(
            row3, sizeof(row3), "ESP-NOW LR CH%u  GROUP %u", static_cast<unsigned>(kTripwireChannel),
            static_cast<unsigned>(groupId)
        );
        tft.setTextColor(muted, surf);
        tft.drawCentreString(row3, pad + cardW / 2, topY + 90, 1);
    }

    tft.fillRect(0, tftHeight - footerH, tftWidth, footerH, bg);
    tft.setTextColor(muted, bg);
    tft.drawCentreString(
        compact ? "SEL:Send SOS  UP/DN:Grp  ESC:Out" : "SEL=Send Manual SOS  UP/DN=Group  ESC=Exit",
        tftWidth / 2, tftHeight - footerH + 1, 1
    );
}

} // namespace

void perimeter_tripwire_menu() {
    bool stay = true;
    while (stay) {
        char grpLabel[24];
        std::snprintf(grpLabel, sizeof(grpLabel), "Pairing Group: %u", static_cast<unsigned>(s_selectedGroup));

        std::vector<Option> localOpts;
        localOpts.push_back({"Receiver HUD", []() { perimeter_tripwire_receiver(s_selectedGroup); }});
        localOpts.push_back(
            {"Guard: RF Motion", []() { perimeter_tripwire_guard(TripwireGuardSensor::CSI_MOTION, s_selectedGroup); }}
        );
        localOpts.push_back(
            {"Guard: Deauth Watch",
             []() { perimeter_tripwire_guard(TripwireGuardSensor::WIFI_DEAUTH, s_selectedGroup); }}
        );
#if defined(HAS_MICROPHONE)
        localOpts.push_back(
            {"Guard: Audio Noise",
             []() { perimeter_tripwire_guard(TripwireGuardSensor::AUDIO_NOISE, s_selectedGroup); }}
        );
#endif
        localOpts.push_back({String(grpLabel), []() {
                                 s_selectedGroup = (s_selectedGroup % kMaxGroupId) + 1;
                             }});
        localOpts.push_back({"Back", [&stay]() { stay = false; }});

        int sel = loopOptions(localOpts, MENU_TYPE_SUBMENU, "Perimeter Tripwire");
        if (sel < 0 || returnToMenu) break;
    }
}

void perimeter_tripwire_receiver(uint8_t groupId) {
    if (groupId == 0 || groupId > kMaxGroupId) groupId = 1;

    ReceiverRuntime *rt = new (std::nothrow) ReceiverRuntime();
    if (!rt) {
        displayError("Low RAM", true);
        return;
    }
    rt->mux = portMUX_INITIALIZER_UNLOCKED;
    rt->head = 0;
    rt->tail = 0;
    rt->count = 0;
    rt->nodes.clear();
    rt->totalRxValid = 0;
    rt->totalRxDropped = 0;
    s_rxRt = rt;

    if (!startEspNowRadio(true)) {
        s_rxRt = nullptr;
        delete rt;
        return;
    }

    NZLOGI("TRIPWIRE", "receiver armed group=%u ch=%u", static_cast<unsigned>(groupId), kTripwireChannel);

    bool prevTouchZone = touchZoneOutsideFooterEnabled;
#if defined(HAS_TOUCH)
    touchZoneOutsideFooterEnabled = false;
#endif

    bool audioOn = bruceConfig.soundEnabled;
    uint32_t lastDrawMs = 0;
    uint32_t lastAlarmMs = 0;
    bool dirty = true;

    drawMainBorder(true);
    check(EscPress);
    check(SelPress);
    check(PrevPress);
    check(NextPress);
    check(UpPress);
    check(DownPress);

    while (!returnToMenu) {
        uint32_t now = millis();
        if (check(EscPress)) break;

#if defined(HAS_TOUCH)
        if (touchPoint.pressed) {
            int tx = touchPoint.x;
            int ty = touchPoint.y;
            touchPoint.Clear();
            if (ty < STATUS_BAR_HEIGHT + 24 && tx < 56) break;
            if (ty < STATUS_BAR_HEIGHT + 24 && tx > tftWidth - 96) {
                audioOn = !audioOn;
            } else {
                rt->nodes.acknowledgeAll();
            }
            dirty = true;
        }
#endif

        if (check(SelPress)) {
            rt->nodes.acknowledgeAll();
            dirty = true;
        }
        if (check(PrevPress) || check(NextPress)) {
            audioOn = !audioOn;
            dirty = true;
        }
        if (check(UpPress)) {
            groupId = (groupId % kMaxGroupId) + 1;
            s_selectedGroup = groupId;
            rt->nodes.clear();
            dirty = true;
        }
        if (check(DownPress)) {
            groupId = (groupId <= 1) ? kMaxGroupId : static_cast<uint8_t>(groupId - 1);
            s_selectedGroup = groupId;
            rt->nodes.clear();
            dirty = true;
        }

        // Drain spinlock-protected RX queue on main thread
        uint32_t authKey = tripwire::groupAuthKey(groupId);
        bool triggeredNewAlarm = false;
        while (true) {
            RawRxItem item;
            bool hasItem = false;
            portENTER_CRITICAL(&rt->mux);
            if (rt->count > 0) {
                item = rt->queue[rt->head];
                rt->head = (rt->head + 1) % kRxQueueDepth;
                rt->count--;
                hasItem = true;
            }
            portEXIT_CRITICAL(&rt->mux);
            if (!hasItem) break;

            tripwire::TripwirePacket pkt;
            if (!tripwire::decodeAndValidatePacket(item.bytes, sizeof(item.bytes), groupId, authKey, pkt)) {
                continue;
            }
            rt->totalRxValid++;
            if (rt->nodes.upsert(pkt, item.rssi, item.rxMs)) {
                triggeredNewAlarm = true;
                NZLOGW(
                    "TRIPWIRE", "node=%04X alert=%s sev=%s rssi=%d", static_cast<unsigned>(pkt.nodeId),
                    tripwire::alertLabel(static_cast<tripwire::AlertType>(pkt.alertType)),
                    tripwire::severityLabel(static_cast<tripwire::Severity>(pkt.severity)),
                    static_cast<int>(item.rssi)
                );
            }
            dirty = true;
        }

        if (audioOn && (triggeredNewAlarm || (rt->nodes.unackedAlertCount() > 0 && now - lastAlarmMs >= 1600))) {
            lastAlarmMs = now;
            _tone(1850, 75);
            vTaskDelay(pdMS_TO_TICKS(55));
            _tone(2400, 95);
        }

        if (dirty || (now - lastDrawMs >= 500)) {
            lastDrawMs = now;
            dirty = false;
            renderReceiverHud(*rt, groupId, audioOn, now);
        }

        vTaskDelay(pdMS_TO_TICKS(20));
    }

    stopEspNowRadio();
    s_rxRt = nullptr;
    delete rt;

#if defined(HAS_TOUCH)
    touchZoneOutsideFooterEnabled = prevTouchZone;
#endif
    tft.fillScreen(bruceConfig.bgColor);
}

void perimeter_tripwire_guard(TripwireGuardSensor sensor, uint8_t groupId) {
    if (groupId == 0 || groupId > kMaxGroupId) groupId = 1;

    GuardRuntime *rt = new (std::nothrow) GuardRuntime();
    if (!rt) {
        displayError("Low RAM", true);
        return;
    }
    rt->mux = portMUX_INITIALIZER_UNLOCKED;
    rt->csi.reset();
    rt->csi.sensitivity = csi_radar::Sensitivity::Medium;
    rt->winDeauth = 0;
    rt->rxFrames = 0;
    rt->lastRssi = -90;
    rt->seq = 0;
    rt->alertsSent = 0;
    rt->heartbeatsSent = 0;
    s_guardRt = rt;

    if (!startEspNowRadio(false)) {
        s_guardRt = nullptr;
        delete rt;
        return;
    }

    rt->nodeId = deriveNodeId();
    std::snprintf(rt->label, sizeof(rt->label), "NZ-%04X", static_cast<unsigned>(rt->nodeId));

    if (sensor == TripwireGuardSensor::CSI_MOTION || sensor == TripwireGuardSensor::WIFI_DEAUTH) {
        esp_wifi_set_promiscuous_rx_cb(guardPromiscCb);
        wifi_promiscuous_filter_t filt = {.filter_mask = WIFI_PROMIS_FILTER_MASK_MGMT |
                                                         WIFI_PROMIS_FILTER_MASK_DATA};
        esp_wifi_set_promiscuous_filter(&filt);
        esp_wifi_set_promiscuous(true);
    }

    NZLOGI(
        "TRIPWIRE", "guard armed id=%04X sensor=%s group=%u", static_cast<unsigned>(rt->nodeId),
        guardSensorName(sensor), static_cast<unsigned>(groupId)
    );

    bool prevTouchZone = touchZoneOutsideFooterEnabled;
#if defined(HAS_TOUCH)
    touchZoneOutsideFooterEnabled = false;
#endif

    // Send initial online heartbeat immediately so the handheld HUD sees this node
    sendTripwireBurst(rt, groupId, tripwire::AlertType::HEARTBEAT, tripwire::Severity::OK, 0, 1);
    rt->heartbeatsSent++;

    uint32_t lastHbMs = millis();
    uint32_t lastEvalMs = millis();
    uint32_t lastAlertMs = 0;
    uint32_t lastDrawMs = 0;
    bool dirty = true;
    const char *statusText = "ARMED";
    uint16_t statusCol = TFT_GREEN;
    int metricVal = 0;

#if defined(HAS_MICROPHONE)
    float audioBaseline = 0.0f;
    uint8_t audioCalibTicks = 0;
#endif

    drawMainBorder(true);
    check(EscPress);
    check(SelPress);
    check(UpPress);
    check(DownPress);

    while (!returnToMenu) {
        uint32_t now = millis();
        if (check(EscPress)) break;

#if defined(HAS_TOUCH)
        if (touchPoint.pressed) {
            int tx = touchPoint.x;
            int ty = touchPoint.y;
            touchPoint.Clear();
            if (ty < STATUS_BAR_HEIGHT + 24 && tx < 56) break;
            SelPress = true;
        }
#endif

        if (check(UpPress)) {
            groupId = (groupId % kMaxGroupId) + 1;
            s_selectedGroup = groupId;
            dirty = true;
        }
        if (check(DownPress)) {
            groupId = (groupId <= 1) ? kMaxGroupId : static_cast<uint8_t>(groupId - 1);
            s_selectedGroup = groupId;
            dirty = true;
        }

        if (check(SelPress)) {
            sendTripwireBurst(rt, groupId, tripwire::AlertType::MANUAL_SOS, tripwire::Severity::SOS, 100, 3);
            rt->alertsSent++;
            lastAlertMs = now;
            statusText = "SOS SENT!";
            statusCol = TFT_MAGENTA;
            if (bruceConfig.soundEnabled) _tone(2200, 90);
            dirty = true;
        }

        // Sensor evaluation loop
        if (now - lastEvalMs >= 400) {
            lastEvalMs = now;

            if (sensor == TripwireGuardSensor::CSI_MOTION) {
                csi_radar::MotionState st;
                uint8_t score = 0;
                portENTER_CRITICAL(&rt->mux);
                st = rt->csi.state;
                score = rt->csi.motionScore;
                portEXIT_CRITICAL(&rt->mux);
                metricVal = score;

                if (st == csi_radar::MotionState::CALIBRATING) {
                    statusText = "CALIB...";
                    statusCol = TFT_CYAN;
                } else if (st == csi_radar::MotionState::MOTION) {
                    statusText = "MOTION!";
                    statusCol = TFT_RED;
                    if (now - lastAlertMs >= 2500) {
                        sendTripwireBurst(
                            rt, groupId, tripwire::AlertType::CSI_MOTION, tripwire::Severity::ALERT,
                            static_cast<int8_t>(score), 2
                        );
                        rt->alertsSent++;
                        lastAlertMs = now;
                    }
                } else if (now - lastAlertMs > 3000) {
                    statusText = (st == csi_radar::MotionState::PRESENCE) ? "PRESENCE" : "ARMED";
                    statusCol = (st == csi_radar::MotionState::PRESENCE) ? TFT_YELLOW : TFT_GREEN;
                }
                dirty = true;
            } else if (sensor == TripwireGuardSensor::WIFI_DEAUTH) {
                uint32_t deauth = 0;
                portENTER_CRITICAL(&rt->mux);
                deauth = rt->winDeauth;
                rt->winDeauth = 0;
                portEXIT_CRITICAL(&rt->mux);
                metricVal = static_cast<int>(deauth);

                if (deauth >= 3) {
                    statusText = "DEAUTH!";
                    statusCol = TFT_RED;
                    if (now - lastAlertMs >= 2000) {
                        int8_t capped = (deauth > 120) ? 120 : static_cast<int8_t>(deauth);
                        sendTripwireBurst(
                            rt, groupId, tripwire::AlertType::WIFI_DEAUTH, tripwire::Severity::ALERT, capped, 2
                        );
                        rt->alertsSent++;
                        lastAlertMs = now;
                    }
                } else if (now - lastAlertMs > 3000) {
                    statusText = "ARMED";
                    statusCol = TFT_GREEN;
                }
                dirty = true;
            }
#if defined(HAS_MICROPHONE)
            else if (sensor == TripwireGuardSensor::AUDIO_NOISE) {
                int16_t *pcm = nullptr;
                uint32_t sr = 0;
                if (mic_capture_samples(256, 8000, 2.0f, &pcm, &sr) && pcm) {
                    double sumSq = 0.0;
                    for (int i = 0; i < 256; ++i) {
                        double s = static_cast<double>(pcm[i]);
                        sumSq += s * s;
                    }
                    free(pcm);
                    float rms = static_cast<float>(std::sqrt(sumSq / 256.0));
                    int norm = static_cast<int>(rms / 80.0f);
                    if (norm > 100) norm = 100;
                    metricVal = norm;

                    if (audioCalibTicks < 6) {
                        audioCalibTicks++;
                        audioBaseline = (audioCalibTicks == 1) ? rms : (audioBaseline * 0.7f + rms * 0.3f);
                        if (audioBaseline < 250.0f) audioBaseline = 250.0f;
                        statusText = "CALIB...";
                        statusCol = TFT_CYAN;
                    } else if (rms > audioBaseline * 3.2f && rms > 600.0f) {
                        statusText = "NOISE!";
                        statusCol = TFT_RED;
                        if (now - lastAlertMs >= 2500) {
                            sendTripwireBurst(
                                rt, groupId, tripwire::AlertType::AUDIO_NOISE, tripwire::Severity::ALERT,
                                static_cast<int8_t>(norm), 2
                            );
                            rt->alertsSent++;
                            lastAlertMs = now;
                        }
                    } else {
                        audioBaseline = audioBaseline * 0.96f + rms * 0.04f;
                        if (now - lastAlertMs > 3000) {
                            statusText = "ARMED";
                            statusCol = TFT_GREEN;
                        }
                    }
                    dirty = true;
                }
            }
#endif
        }

        // Periodic 15 s heartbeat so receiver tracks online status and battery
        if (now - lastHbMs >= 15000) {
            lastHbMs = now;
            sendTripwireBurst(
                rt, groupId, tripwire::AlertType::HEARTBEAT, tripwire::Severity::OK,
                static_cast<int8_t>(constrain(metricVal, -120, 120)), 1
            );
            rt->heartbeatsSent++;
            dirty = true;
        }

        if (dirty && (now - lastDrawMs >= 200)) {
            lastDrawMs = now;
            dirty = false;
            renderGuardHud(*rt, sensor, groupId, statusText, statusCol, metricVal);
        }

        vTaskDelay(pdMS_TO_TICKS(20));
    }

    stopEspNowRadio();
    s_guardRt = nullptr;
    delete rt;

#if defined(HAS_TOUCH)
    touchZoneOutsideFooterEnabled = prevTouchZone;
#endif
    tft.fillScreen(bruceConfig.bgColor);
}
#endif
