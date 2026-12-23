#if !defined(LITE_VERSION)
#include "rf_foxhunt.h"
#include "foxhunt_dsp.h"

#include "core/bus_HAL.h"
#include "core/display.h"
#include "core/i18n.h"
#include "core/logging/nzlog.h"
#include "core/mykeyboard.h"
#include "core/radio_mem.h"
#include "core/settings.h"
#include "core/utils.h"
#include "core/wifi/wifi_common.h"
#include "modules/others/audio.h"
#include "modules/rf/rf_utils.h"
#include <ELECHOUSE_CC1101_SRC_DRV.h>
#include <WiFi.h>
#include <cstdio>
#include <cstring>
#include <esp_wifi.h>
#include <globals.h>

#if __has_include(<NimBLEDevice.h>)
#include <NimBLEDevice.h>
#define FOXHUNT_HAS_BLE 1
#endif

#if !defined(BRUCE_COMPACT_CJK_FONT) && __has_include(<RadioLib.h>)
#include <RadioLib.h>
#define FOXHUNT_HAS_LORA 1
#endif

namespace {

static constexpr size_t FOX_MAX_TARGETS = 16;

struct FoxPresetFreq {
    float mhz;
    const char *tag;
};

/*
 * Standard ISM and license-free walkie-talkie center frequencies stored in Flash
 * so Sub-GHz foxhunting incurs zero DRAM overhead.
 */
static const FoxPresetFreq kSubGhzPresets[] PROGMEM = {
    {315.00f,  "315 ISM"},
    {409.75f,  "409 CB" },
    {433.92f,  "433 ISM"},
    {446.006f, "PMR446" },
    {462.562f, "FRS-1"  },
    {868.35f,  "868 EU" },
    {915.00f,  "915 US" },
};
static constexpr size_t kSubGhzPresetCount = sizeof(kSubGhzPresets) / sizeof(kSubGhzPresets[0]);

struct WifiFoxTarget {
    uint8_t bssid[6];
    uint8_t channel;
    int8_t rssi;
    char ssid[20];
};

struct BleFoxTarget {
    uint8_t mac[6];
    int8_t rssi;
    char name[18];
};

struct FoxRxShared {
    portMUX_TYPE mux;
    uint8_t targetMac[6];
    bool matchAll;
    int8_t latestRssi;
    uint32_t rxPkts;
    uint32_t lastRxMs;
};

static FoxRxShared *s_foxRx = nullptr;

static void foxWifiPromiscCb(void *buf, wifi_promiscuous_pkt_type_t type) {
    FoxRxShared *rx = s_foxRx;
    if (!rx || !buf) return;
    if (type != WIFI_PKT_MGMT && type != WIFI_PKT_DATA) return;

    const wifi_promiscuous_pkt_t *pkt = static_cast<const wifi_promiscuous_pkt_t *>(buf);
    if (pkt->rx_ctrl.sig_len < 24) return;
    const uint8_t *hdr = pkt->payload;

    if (!rx->matchAll) {
        if (std::memcmp(hdr + 4, rx->targetMac, 6) != 0 &&
            std::memcmp(hdr + 10, rx->targetMac, 6) != 0 &&
            std::memcmp(hdr + 16, rx->targetMac, 6) != 0) {
            return;
        }
    }

    int8_t rssi = pkt->rx_ctrl.rssi;
    uint32_t now = millis();
    portENTER_CRITICAL(&rx->mux);
    rx->latestRssi = rssi;
    rx->rxPkts++;
    rx->lastRxMs = now;
    portEXIT_CRITICAL(&rx->mux);
}

#if defined(FOXHUNT_HAS_BLE)
struct BleScanPickList {
    portMUX_TYPE mux;
    BleFoxTarget items[FOX_MAX_TARGETS];
    size_t count;
};

static BleScanPickList *s_blePick = nullptr;

class FoxBlePickCb : public NimBLEScanCallbacks {
    void onResult(const NimBLEAdvertisedDevice *dev) override {
        BleScanPickList *list = s_blePick;
        if (!list || !dev) return;

        const NimBLEAddress addr = dev->getAddress();
        const uint8_t *raw = addr.getVal();
        uint8_t mac[6];
        for (int i = 0; i < 6; ++i) mac[i] = raw[5 - i];
        int8_t rssi = static_cast<int8_t>(dev->getRSSI());
        std::string nm = dev->getName();

        portENTER_CRITICAL(&list->mux);
        for (size_t i = 0; i < list->count; ++i) {
            if (std::memcmp(list->items[i].mac, mac, 6) == 0) {
                list->items[i].rssi = rssi;
                portEXIT_CRITICAL(&list->mux);
                return;
            }
        }
        size_t slot = list->count;
        if (slot >= FOX_MAX_TARGETS) {
            size_t weakest = 0;
            for (size_t i = 1; i < FOX_MAX_TARGETS; ++i) {
                if (list->items[i].rssi < list->items[weakest].rssi) weakest = i;
            }
            if (rssi <= list->items[weakest].rssi) {
                portEXIT_CRITICAL(&list->mux);
                return;
            }
            slot = weakest;
        } else {
            list->count++;
        }

        std::memcpy(list->items[slot].mac, mac, 6);
        list->items[slot].rssi = rssi;
        if (!nm.empty()) {
            std::strncpy(list->items[slot].name, nm.c_str(), sizeof(list->items[slot].name) - 1);
            list->items[slot].name[sizeof(list->items[slot].name) - 1] = '\0';
        } else {
            std::snprintf(
                list->items[slot].name, sizeof(list->items[slot].name), "%02X:%02X:%02X:%02X",
                mac[2], mac[3], mac[4], mac[5]
            );
        }
        portEXIT_CRITICAL(&list->mux);
    }
};

class FoxBleTrackCb : public NimBLEScanCallbacks {
    void onResult(const NimBLEAdvertisedDevice *dev) override {
        FoxRxShared *rx = s_foxRx;
        if (!rx || !dev) return;

        const NimBLEAddress addr = dev->getAddress();
        const uint8_t *raw = addr.getVal();
        uint8_t mac[6];
        for (int i = 0; i < 6; ++i) mac[i] = raw[5 - i];

        if (!rx->matchAll && std::memcmp(mac, rx->targetMac, 6) != 0) return;

        int8_t rssi = static_cast<int8_t>(dev->getRSSI());
        uint32_t now = millis();
        portENTER_CRITICAL(&rx->mux);
        rx->latestRssi = rssi;
        rx->rxPkts++;
        rx->lastRxMs = now;
        portEXIT_CRITICAL(&rx->mux);
    }
};
#endif

#if defined(FOXHUNT_HAS_LORA)
struct LoraFoxRadio {
    SPIClass *spi = nullptr;
    Module *mod = nullptr;
    SX1262 *sx1262 = nullptr;
    SX1276 *sx1276 = nullptr;
    bool isSx1262 = true;

    bool begin(float freqMhz) {
        if (bruceConfigPins.LoRa_bus.cs == GPIO_NUM_NC || bruceConfigPins.LoRa_bus.sck == GPIO_NUM_NC ||
            bruceConfigPins.LoRa_bus.miso == GPIO_NUM_NC || bruceConfigPins.LoRa_bus.mosi == GPIO_NUM_NC) {
            return false;
        }
        spi = acquireSPIBus(
            bruceConfigPins.LoRa_bus.sck, bruceConfigPins.LoRa_bus.miso, bruceConfigPins.LoRa_bus.mosi
        );
        if (!spi) spi = &SPI;

        int irqPin = bruceConfigPins.LoRa_bus.io2;
        int rstPin = bruceConfigPins.LoRa_bus.io0;
        int busyPin = GPIO_NUM_NC;
#if defined(LORA_BUSY)
        busyPin = LORA_BUSY;
#elif defined(T_DECK_PLUS)
        busyPin = 13;
#else
        const char *devName = DEVICE_NAME;
        if (std::strstr(devName, "T-Deck") != nullptr) busyPin = 13;
#endif
        mod = new (std::nothrow) Module(bruceConfigPins.LoRa_bus.cs, irqPin, rstPin, busyPin, *spi);
        if (!mod) return false;

        sx1262 = new (std::nothrow) SX1262(mod);
        if (sx1262) {
            int st = sx1262->beginFSK(freqMhz, 4.8f, 5.0f, 58.6f, 10, 16);
            if (st == RADIOLIB_ERR_NONE) {
                sx1262->startReceive();
                isSx1262 = true;
                return true;
            }
            delete sx1262;
            sx1262 = nullptr;
        }

        sx1276 = new (std::nothrow) SX1276(mod);
        if (sx1276) {
            int st = sx1276->beginFSK(freqMhz, 4.8f, 5.0f, 50.0f, 10, 16);
            if (st == RADIOLIB_ERR_NONE) {
                sx1276->startReceive();
                isSx1262 = false;
                return true;
            }
            delete sx1276;
            sx1276 = nullptr;
        }

        end();
        return false;
    }

    bool setFreq(float freqMhz) {
        int st = RADIOLIB_ERR_UNKNOWN;
        if (isSx1262 && sx1262) {
            st = sx1262->setFrequency(freqMhz);
            if (st == RADIOLIB_ERR_NONE) sx1262->startReceive();
        } else if (!isSx1262 && sx1276) {
            st = sx1276->setFrequency(freqMhz);
            if (st == RADIOLIB_ERR_NONE) sx1276->startReceive();
        }
        return st == RADIOLIB_ERR_NONE;
    }

    int readRssi() {
        if (isSx1262 && sx1262) return static_cast<int>(sx1262->getRSSI(false));
        if (!isSx1262 && sx1276) return static_cast<int>(sx1276->getRSSI(false));
        return foxhunt_dsp::MIN_RSSI_DBM;
    }

    void end() {
        if (sx1262) {
            sx1262->standby();
            delete sx1262;
            sx1262 = nullptr;
        }
        if (sx1276) {
            sx1276->standby();
            delete sx1276;
            sx1276 = nullptr;
        }
        if (mod) {
            delete mod;
            mod = nullptr;
        }
        if (bruceConfigPins.LoRa_bus.cs != GPIO_NUM_NC) {
            pinMode(bruceConfigPins.LoRa_bus.cs, OUTPUT);
            digitalWrite(bruceConfigPins.LoRa_bus.cs, HIGH);
        }
    }
};
#endif

static uint16_t gradeColor(foxhunt_dsp::ProximityGrade g) {
    switch (g) {
        case foxhunt_dsp::ProximityGrade::LOCK: return TFT_RED;
        case foxhunt_dsp::ProximityGrade::HOT: return TFT_ORANGE;
        case foxhunt_dsp::ProximityGrade::WARM: return TFT_YELLOW;
        case foxhunt_dsp::ProximityGrade::COLD:
        default: return uiTextMutedColor();
    }
}

static void drawFoxHeader(const char *badge, bool audioOn) {
    uint16_t bg = bruceConfig.bgColor;
    int hy = STATUS_BAR_HEIGHT - 2;
    int hh = (tftHeight >= 200) ? 20 : 16;
    tft.fillRect(0, hy, tftWidth, hh + 2, bg);

    int tx = 8;
#if defined(HAS_TOUCH)
    int cy = hy + hh / 2;
    tft.drawLine(14, cy - 4, 9, cy, uiTextMutedColor());
    tft.drawLine(9, cy, 14, cy + 4, uiTextMutedColor());
    tx = 22;
#endif
    uiDrawText16(
        bruce_i18n::tr("RF Foxhunt"), tx, hy + 1, tftWidth - tx - 92, uiTextBrightColor(), bg, 0
    );

    char rightTag[24];
    std::snprintf(rightTag, sizeof(rightTag), "%s %s", badge, audioOn ? "SFX" : "MUTE");
    tft.setTextSize(FP);
    tft.setTextColor(audioOn ? bruceConfig.priColor : uiTextMutedColor(), bg);
    tft.drawRightString(rightTag, tftWidth - 6, hy + (hh - LH * FP) / 2, 1);
    tft.drawFastHLine(4, hy + hh + 1, tftWidth - 8, uiBorderDimColor());
}

static void renderFoxScreen(
    const foxhunt_dsp::FoxhuntTracker &tr, const char *targetLabel, const char *bandBadge, bool audioOn,
    uint32_t pkts, bool stale
) {
    const uint16_t bg = bruceConfig.bgColor;
    const uint16_t pri = bruceConfig.priColor;
    const uint16_t surf = uiSurfaceColor();
    const uint16_t surfHi = uiSurfaceHiColor();
    const uint16_t bdim = uiBorderDimColor();
    const uint16_t bright = uiTextBrightColor();
    const uint16_t muted = uiTextMutedColor();
    const bool compact = (tftHeight < 170);

    drawFoxHeader(bandBadge, audioOn);

    const int pad = compact ? 5 : 8;
    const int cardW = tftWidth - pad * 2;
    const int topY = STATUS_BAR_HEIGHT + (compact ? 18 : 22);
    const int heroH = compact ? 52 : 84;
    const int graphY = topY + heroH + (compact ? 4 : 7);
    const int footerH = compact ? 11 : 14;
    const int graphH = tftHeight - graphY - footerH - 2;

    tft.fillRoundRect(pad, topY, cardW, heroH, 6, surf);
    tft.drawRoundRect(pad, topY, cardW, heroH, 6, bdim);

    foxhunt_dsp::ProximityGrade g = stale ? foxhunt_dsp::ProximityGrade::COLD : tr.grade();
    uint16_t gCol = gradeColor(g);

    char dbmBuf[16];
    if (tr.initialized && !stale) {
        std::snprintf(dbmBuf, sizeof(dbmBuf), "%ddBm", static_cast<int>(tr.emaDbm));
    } else {
        std::snprintf(dbmBuf, sizeof(dbmBuf), "---dBm");
    }

    tft.setTextSize(compact ? FM : FG);
    tft.setTextColor(stale ? muted : gCol, surf);
    tft.drawString(dbmBuf, pad + 8, topY + (compact ? 4 : 8), 1);

    // Grade pill on top-right of hero card
    const char *gTxt = stale ? "WAIT" : foxhunt_dsp::FoxhuntTracker::gradeLabel(g);
    int pillW = compact ? 42 : 52;
    int pillH = compact ? 14 : 18;
    int pillX = pad + cardW - pillW - 6;
    int pillY = topY + (compact ? 4 : 8);
    tft.fillRoundRect(pillX, pillY, pillW, pillH, 4, gCol);
    tft.setTextSize(FP);
    tft.setTextColor(bg, gCol);
    tft.drawCentreString(gTxt, pillX + pillW / 2, pillY + (pillH - LH * FP) / 2, 1);

    // Target label + peak / body-null readout
    char infoBuf[44];
    std::snprintf(
        infoBuf, sizeof(infoBuf), "PK:%d  NULL:-%ddB  FLR:%d",
        tr.initialized ? static_cast<int>(tr.peakDbm) : -120, tr.bodyNullDropDb(),
        static_cast<int>(tr.floorDbm)
    );
    tft.setTextColor(bright, surf);
    tft.drawString(infoBuf, pad + 8, topY + (compact ? 24 : 38), 1);

    if (!compact) {
        char subBuf[48];
        std::snprintf(subBuf, sizeof(subBuf), "%.24s  #%lu", targetLabel, (unsigned long)pkts);
        tft.setTextColor(muted, surf);
        tft.drawString(subBuf, pad + 8, topY + 52, 1);
    }

    // Graduated signal bar with squelch floor & peak markers
    int barX = pad + 8;
    int barW = cardW - 16;
    int barY = topY + heroH - (compact ? 11 : 14);
    int barH = compact ? 6 : 8;
    tft.fillRoundRect(barX, barY, barW, barH, 3, surfHi);
    int fillW = map(constrain(static_cast<int>(tr.emaDbm), -110, -25), -110, -25, 0, barW);
    if (!stale && fillW > 2) tft.fillRoundRect(barX, barY, fillW, barH, 3, gCol);

    int flrX = barX + map(constrain(static_cast<int>(tr.floorDbm), -110, -25), -110, -25, 0, barW);
    tft.drawFastVLine(flrX, barY - 2, barH + 4, bright);
    if (tr.initialized) {
        int pkX = barX + map(constrain(static_cast<int>(tr.peakDbm), -110, -25), -110, -25, 0, barW);
        tft.drawFastVLine(pkX, barY - 1, barH + 2, pri);
    }

    // Scrolling RSSI sparkline card
    if (graphH >= 24) {
        tft.fillRoundRect(pad, graphY, cardW, graphH, 6, surf);
        tft.drawRoundRect(pad, graphY, cardW, graphH, 6, bdim);

        int gx = pad + 6;
        int gw = cardW - 12;
        int gy = graphY + 4;
        int gh = graphH - 8;

        int flrPy = gy + gh - map(constrain(static_cast<int>(tr.floorDbm), -110, -25), -110, -25, 0, gh);
        for (int dx = 0; dx < gw; dx += 6) { tft.drawFastHLine(gx + dx, flrPy, 3, bdim); }

        if (tr.filled >= 2) {
            int prevX = gx;
            int prevY = gy + gh;
            for (size_t i = 0; i < tr.filled; ++i) {
                int8_t sample = tr.historyAt(i);
                int px = gx + static_cast<int>((i * static_cast<size_t>(gw - 1)) /
                                               (foxhunt_dsp::HISTORY_LEN - 1));
                int py = gy + gh - map(constrain(static_cast<int>(sample), -110, -25), -110, -25, 0, gh);
                if (i > 0) { tft.drawLine(prevX, prevY, px, py, (sample >= tr.floorDbm) ? pri : muted); }
                prevX = px;
                prevY = py;
            }
        } else {
            tft.setTextColor(muted, surf);
            tft.drawCentreString(targetLabel, pad + cardW / 2, graphY + graphH / 2 - 4, 1);
        }
    }

    tft.fillRect(0, tftHeight - footerH, tftWidth, footerH, bg);
    tft.setTextSize(FP);
    tft.setTextColor(muted, bg);
    tft.drawCentreString(
        compact ? "UP/DN:Flr LR:Ch/Sfx SEL:Pk ESC:Out" : "UP/DN=Floor  LR=Freq/Mute  SEL=ResetPk  ESC=Exit",
        tftWidth / 2, tftHeight - footerH + 1, 1
    );
}

static bool pickWifiTarget(WifiFoxTarget &outTarget, bool &outMatchAll) {
    cleanlyStopWebUiForWiFiFeature();
    if (!radioHasMemForWifi()) return false;

    displayTextLine(bruce_i18n::tr("Scanning WiFi..."));
    WiFi.mode(WIFI_STA);
    WiFi.disconnect();
    int n = WiFi.scanNetworks(false, true);

    WifiFoxTarget found[FOX_MAX_TARGETS] = {};
    size_t count = 0;
    if (n > 0) {
        for (int i = 0; i < n && count < FOX_MAX_TARGETS; ++i) {
            const uint8_t *bssid = WiFi.BSSID(i);
            if (!bssid) continue;
            std::memcpy(found[count].bssid, bssid, 6);
            found[count].channel = static_cast<uint8_t>(constrain(WiFi.channel(i), 1, 13));
            found[count].rssi = static_cast<int8_t>(WiFi.RSSI(i));
            String s = WiFi.SSID(i);
            if (s.isEmpty()) {
                std::snprintf(
                    found[count].ssid, sizeof(found[count].ssid), "%02X:%02X:%02X:%02X",
                    bssid[2], bssid[3], bssid[4], bssid[5]
                );
            } else {
                std::strncpy(found[count].ssid, s.c_str(), sizeof(found[count].ssid) - 1);
                found[count].ssid[sizeof(found[count].ssid) - 1] = '\0';
            }
            count++;
        }
    }
    WiFi.scanDelete();

    int chosen = -2;
    std::vector<Option> localOpts;
    localOpts.reserve(count + 2);
    localOpts.push_back({"All Ch Traffic", [&chosen]() { chosen = -1; }});
    for (size_t i = 0; i < count; ++i) {
        char label[36];
        std::snprintf(
            label, sizeof(label), "%d %s (C%u)", static_cast<int>(found[i].rssi), found[i].ssid,
            static_cast<unsigned>(found[i].channel)
        );
        localOpts.push_back({String(label), [&chosen, i]() { chosen = static_cast<int>(i); }});
    }
    localOpts.push_back({"Back", [&chosen]() { chosen = -2; }});

    loopOptions(localOpts, MENU_TYPE_SUBMENU, "Select Target");
    if (chosen == -2) {
        wifiDisconnect();
        return false;
    }
    if (chosen == -1) {
        outMatchAll = true;
        outTarget.channel = 1;
        std::snprintf(outTarget.ssid, sizeof(outTarget.ssid), "ALL CH1");
        return true;
    }
    outMatchAll = false;
    outTarget = found[chosen];
    return true;
}

#if defined(FOXHUNT_HAS_BLE)
static bool pickBleTarget(BleFoxTarget &outTarget, bool &outMatchAll) {
    if (!radioHasMemForBle()) return false;
    if (!radioSafeBleInit("NezhaFox")) {
        displayError("BLE init failed", true);
        return false;
    }

    displayTextLine(bruce_i18n::tr("Scanning BLE..."));
    BleScanPickList *list = new (std::nothrow) BleScanPickList();
    if (!list) {
        stopBLEStack();
        return false;
    }
    list->mux = portMUX_INITIALIZER_UNLOCKED;
    list->count = 0;
    s_blePick = list;

    NimBLEScan *scan = NimBLEDevice::getScan();
    FoxBlePickCb cb;
    scan->setScanCallbacks(&cb, true);
    scan->setActiveScan(true);
    scan->setInterval(45);
    scan->setWindow(30);
    scan->start(2500, false);
    scan->stop();
    scan->setScanCallbacks(nullptr, false);
    s_blePick = nullptr;

    int chosen = -2;
    std::vector<Option> localOpts;
    localOpts.reserve(list->count + 2);
    localOpts.push_back({"All BLE Traffic", [&chosen]() { chosen = -1; }});
    for (size_t i = 0; i < list->count; ++i) {
        char label[36];
        std::snprintf(
            label, sizeof(label), "%d %s", static_cast<int>(list->items[i].rssi), list->items[i].name
        );
        localOpts.push_back({String(label), [&chosen, i]() { chosen = static_cast<int>(i); }});
    }
    localOpts.push_back({"Back", [&chosen]() { chosen = -2; }});

    loopOptions(localOpts, MENU_TYPE_SUBMENU, "Select BLE");
    bool ok = false;
    if (chosen == -1) {
        outMatchAll = true;
        std::snprintf(outTarget.name, sizeof(outTarget.name), "ALL BLE");
        ok = true;
    } else if (chosen >= 0 && static_cast<size_t>(chosen) < list->count) {
        outMatchAll = false;
        outTarget = list->items[chosen];
        ok = true;
    }
    delete list;
    if (!ok) stopBLEStack();
    return ok;
}
#endif

} // namespace

void rf_foxhunt_menu() {
    bool stay = true;
    while (stay) {
        std::vector<Option> localOpts;
        localOpts.push_back({"WiFi Target Lock", []() { rf_foxhunt_run(FoxhuntBand::WIFI_TARGET); }});
#if defined(FOXHUNT_HAS_BLE)
        localOpts.push_back({"BLE Target Lock", []() { rf_foxhunt_run(FoxhuntBand::BLE_TARGET); }});
#endif
        localOpts.push_back({"SubGHz CC1101", []() { rf_foxhunt_run(FoxhuntBand::SUBGHZ_CC1101); }});
#if defined(FOXHUNT_HAS_LORA)
        localOpts.push_back({"SubGHz LoRa Radio", []() { rf_foxhunt_run(FoxhuntBand::SUBGHZ_LORA); }});
#endif
        localOpts.push_back({"Back", [&stay]() { stay = false; }});

        int sel = loopOptions(localOpts, MENU_TYPE_SUBMENU, "RF Foxhunt");
        if (sel < 0 || returnToMenu) break;
    }
}

void rf_foxhunt_run(FoxhuntBand band) {
    char targetLabel[32] = "";
    char bandBadge[16] = "";
    size_t presetIdx = 2; // 433.92 MHz default
    uint8_t wifiChannel = 1;

    FoxRxShared *rx = new (std::nothrow) FoxRxShared();
    if (!rx) {
        displayError("Low RAM", true);
        return;
    }
    rx->mux = portMUX_INITIALIZER_UNLOCKED;
    rx->matchAll = true;
    rx->latestRssi = foxhunt_dsp::MIN_RSSI_DBM;
    rx->rxPkts = 0;
    rx->lastRxMs = 0;

    bool wifiActive = false;
    bool bleActive = false;
    bool ccActive = false;
#if defined(FOXHUNT_HAS_LORA)
    LoraFoxRadio *loraRadio = nullptr;
#endif
#if defined(FOXHUNT_HAS_BLE)
    FoxBleTrackCb bleTrackCb;
    NimBLEScan *bleScan = nullptr;
#endif

    // Phase 1: Hardware pre-flight & radio bring-up
    if (band == FoxhuntBand::WIFI_TARGET) {
        WifiFoxTarget t = {};
        bool matchAll = true;
        if (!pickWifiTarget(t, matchAll)) {
            delete rx;
            return;
        }
        rx->matchAll = matchAll;
        std::memcpy(rx->targetMac, t.bssid, 6);
        wifiChannel = t.channel;
        std::snprintf(targetLabel, sizeof(targetLabel), "%s", t.ssid);
        std::snprintf(bandBadge, sizeof(bandBadge), "W-CH%u", static_cast<unsigned>(wifiChannel));

        s_foxRx = rx;
        WiFi.mode(WIFI_STA);
        WiFi.disconnect();
        esp_wifi_set_channel(wifiChannel, WIFI_SECOND_CHAN_NONE);
        esp_wifi_set_promiscuous_rx_cb(foxWifiPromiscCb);
        wifi_promiscuous_filter_t filt = {.filter_mask = WIFI_PROMIS_FILTER_MASK_MGMT |
                                                         WIFI_PROMIS_FILTER_MASK_DATA};
        esp_wifi_set_promiscuous_filter(&filt);
        esp_wifi_set_promiscuous(true);
        wifiActive = true;
    } else if (band == FoxhuntBand::BLE_TARGET) {
#if defined(FOXHUNT_HAS_BLE)
        BleFoxTarget t = {};
        bool matchAll = true;
        if (!pickBleTarget(t, matchAll)) {
            delete rx;
            return;
        }
        rx->matchAll = matchAll;
        std::memcpy(rx->targetMac, t.mac, 6);
        std::snprintf(targetLabel, sizeof(targetLabel), "%s", t.name);
        std::snprintf(bandBadge, sizeof(bandBadge), "BLE");

        s_foxRx = rx;
        bleScan = NimBLEDevice::getScan();
        bleScan->setScanCallbacks(&bleTrackCb, true);
        bleScan->setActiveScan(true);
        bleScan->setInterval(45);
        bleScan->setWindow(40);
        bleScan->setMaxResults(0);
        bleScan->start(0, false);
        bleActive = true;
#else
        displayError("BLE unavailable", true);
        delete rx;
        return;
#endif
    } else if (band == FoxhuntBand::SUBGHZ_CC1101) {
        if (bruceConfigPins.rfModule != CC1101_SPI_MODULE) {
            displayError("CC1101 required", true);
            delete rx;
            return;
        }
        float initMhz = kSubGhzPresets[presetIdx].mhz;
        if (!initRfModule("rx", initMhz)) {
            displayError("CC1101 not found!", true);
            delete rx;
            return;
        }
        std::snprintf(targetLabel, sizeof(targetLabel), "%.2f MHz", initMhz);
        std::snprintf(bandBadge, sizeof(bandBadge), "%s", kSubGhzPresets[presetIdx].tag);
        ccActive = true;
    } else if (band == FoxhuntBand::SUBGHZ_LORA) {
#if defined(FOXHUNT_HAS_LORA)
        loraRadio = new (std::nothrow) LoraFoxRadio();
        float initMhz = kSubGhzPresets[presetIdx].mhz;
        if (!loraRadio || !loraRadio->begin(initMhz)) {
            if (loraRadio) {
                loraRadio->end();
                delete loraRadio;
            }
            displayError("LoRa Init Failed", true);
            delete rx;
            return;
        }
        std::snprintf(targetLabel, sizeof(targetLabel), "%.2f MHz", initMhz);
        std::snprintf(bandBadge, sizeof(bandBadge), "%s", kSubGhzPresets[presetIdx].tag);
#else
        displayError("LoRa unavailable", true);
        delete rx;
        return;
#endif
    }

    NZLOGI("FOXHUNT", "start band=%u target=%s", static_cast<unsigned>(band), targetLabel);

    bool prevTouchZone = touchZoneOutsideFooterEnabled;
#if defined(HAS_TOUCH)
    touchZoneOutsideFooterEnabled = false;
#endif

    foxhunt_dsp::FoxhuntTracker tracker;
    tracker.reset(foxhunt_dsp::DEFAULT_FLOOR_DBM);
    bool audioOn = bruceConfig.soundEnabled;
    uint32_t lastSampleMs = 0;
    uint32_t lastBeepMs = 0;
    uint32_t lastDrawMs = 0;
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
                dirty = true;
            } else {
                tracker.resetPeak();
                dirty = true;
            }
        }
#endif

        if (check(UpPress)) {
            tracker.adjustFloor(+3);
            dirty = true;
        }
        if (check(DownPress)) {
            tracker.adjustFloor(-3);
            dirty = true;
        }
        if (check(SelPress)) {
            tracker.resetPeak();
            dirty = true;
        }

        int stepDir = 0;
        if (check(PrevPress)) stepDir = -1;
        else if (check(NextPress)) stepDir = +1;

        if (stepDir != 0) {
            if (ccActive) {
                presetIdx = (presetIdx + kSubGhzPresetCount + static_cast<size_t>(stepDir)) %
                            kSubGhzPresetCount;
                float mhz = kSubGhzPresets[presetIdx].mhz;
                ELECHOUSE_cc1101.setMHZ(mhz);
                ELECHOUSE_cc1101.SetRx();
                tracker.reset(tracker.floorDbm);
                std::snprintf(targetLabel, sizeof(targetLabel), "%.2f MHz", mhz);
                std::snprintf(bandBadge, sizeof(bandBadge), "%s", kSubGhzPresets[presetIdx].tag);
                dirty = true;
            }
#if defined(FOXHUNT_HAS_LORA)
            else if (loraRadio) {
                presetIdx = (presetIdx + kSubGhzPresetCount + static_cast<size_t>(stepDir)) %
                            kSubGhzPresetCount;
                float mhz = kSubGhzPresets[presetIdx].mhz;
                loraRadio->setFreq(mhz);
                tracker.reset(tracker.floorDbm);
                std::snprintf(targetLabel, sizeof(targetLabel), "%.2f MHz", mhz);
                std::snprintf(bandBadge, sizeof(bandBadge), "%s", kSubGhzPresets[presetIdx].tag);
                dirty = true;
            }
#endif
            else if (wifiActive && rx->matchAll) {
                int nextCh = static_cast<int>(wifiChannel) + stepDir;
                if (nextCh < 1) nextCh = 13;
                if (nextCh > 13) nextCh = 1;
                wifiChannel = static_cast<uint8_t>(nextCh);
                esp_wifi_set_channel(wifiChannel, WIFI_SECOND_CHAN_NONE);
                tracker.reset(tracker.floorDbm);
                std::snprintf(targetLabel, sizeof(targetLabel), "ALL CH%u", static_cast<unsigned>(wifiChannel));
                std::snprintf(bandBadge, sizeof(bandBadge), "W-CH%u", static_cast<unsigned>(wifiChannel));
                dirty = true;
            } else {
                audioOn = !audioOn;
                dirty = true;
            }
        }

        // Sample radio backend at ~30 Hz
        bool stale = false;
        uint32_t pkts = 0;
        if (now - lastSampleMs >= 33) {
            lastSampleMs = now;
            if (ccActive) {
                int rssi = ELECHOUSE_cc1101.getRssi();
                tracker.pushSample(rssi);
                pkts = tracker.sampleCount;
                dirty = true;
            }
#if defined(FOXHUNT_HAS_LORA)
            else if (loraRadio) {
                int rssi = loraRadio->readRssi();
                tracker.pushSample(rssi);
                pkts = tracker.sampleCount;
                dirty = true;
            }
#endif
            else if (wifiActive || bleActive) {
                int8_t latest = foxhunt_dsp::MIN_RSSI_DBM;
                uint32_t lastRx = 0;
                portENTER_CRITICAL(&rx->mux);
                latest = rx->latestRssi;
                pkts = rx->rxPkts;
                lastRx = rx->lastRxMs;
                portEXIT_CRITICAL(&rx->mux);

                if (lastRx > 0 && (now - lastRx) <= 2500) {
                    tracker.pushSample(latest);
                    dirty = true;
                } else {
                    stale = true;
                }
            }
        } else if (wifiActive || bleActive) {
            portENTER_CRITICAL(&rx->mux);
            pkts = rx->rxPkts;
            stale = (rx->lastRxMs == 0) || ((now - rx->lastRxMs) > 2500);
            portEXIT_CRITICAL(&rx->mux);
        } else {
            pkts = tracker.sampleCount;
        }

        // Geiger-counter sonar audio tick
        if (audioOn && !stale) {
            uint32_t interval = tracker.geigerIntervalMs();
            if (interval > 0 && (now - lastBeepMs >= interval)) {
                lastBeepMs = now;
                _tone(tracker.geigerFreqHz(), 20);
            }
        }

        if (dirty && (now - lastDrawMs >= 80)) {
            lastDrawMs = now;
            dirty = false;
            renderFoxScreen(tracker, targetLabel, bandBadge, audioOn, pkts, stale);
        }

        vTaskDelay(pdMS_TO_TICKS(15));
    }

    // Phase 4: Deterministic teardown of active radio backend
    if (wifiActive) {
        esp_wifi_set_promiscuous(false);
        esp_wifi_set_promiscuous_rx_cb(nullptr);
        s_foxRx = nullptr;
        wifiDisconnect();
    }
#if defined(FOXHUNT_HAS_BLE)
    if (bleActive) {
        if (bleScan) {
            bleScan->stop();
            bleScan->setScanCallbacks(nullptr, false);
        }
        s_foxRx = nullptr;
        stopBLEStack();
    }
#endif
    if (ccActive) deinitRfModule();
#if defined(FOXHUNT_HAS_LORA)
    if (loraRadio) {
        loraRadio->end();
        delete loraRadio;
    }
#endif
    delete rx;

#if defined(HAS_TOUCH)
    touchZoneOutsideFooterEnabled = prevTouchZone;
#endif
    tft.fillScreen(bruceConfig.bgColor);
}
#endif
