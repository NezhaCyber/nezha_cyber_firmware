#ifndef __CSI_RADAR_H__
#define __CSI_RADAR_H__

#include <stdint.h>

// Wi-Fi CSI Through-Wall Motion / Presence Radar (native ESP-IDF CSI with RSSI-variance fallback)
void csi_radar_menu();

/*
 * Bounded presence window used by the tactical radar.
 *
 * The tactical radar cannot run CSI while it is hopping Wi-Fi/BLE sweeps, so it
 * opens a short, explicitly time-boxed window instead: begin() locks one AP's
 * channel and installs the CSI/promiscuous callbacks, poll() copies the tracker
 * verdict without blocking the caller, end() restores the radio. Returns false
 * when DMA/RAM cannot host the receiver or a session is already active.
 */
struct CsiPresenceSnapshot {
    uint8_t state = 0; // csi_radar::MotionState: 0 CALIBRATING, 1 STILL, 2 PRESENCE, 3 MOTION
    uint8_t score = 0; // fixed motion score, 0..100
    int8_t rssi = -100;
    uint32_t frames = 0;
    bool nativeCsi = false;
};

bool csi_presence_begin(uint8_t channel, const uint8_t bssid[6]);
void csi_presence_poll(CsiPresenceSnapshot &out);
void csi_presence_end();

#endif // __CSI_RADAR_H__
