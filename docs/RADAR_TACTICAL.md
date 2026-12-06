# Tactical Radar — Measurement Model, Alarms and Honest Limits

> **Language / 语言:** **English** | [简体中文 (Simplified Chinese)](RADAR_TACTICAL_ZH.md)

The tactical radar (`src/modules/others/radar.{h,cc}`) renders nearby Wi-Fi access points and BLE
emitters on a plan-position indicator (PPI) and grades them for passive early warning. The
measurement math lives in [`src/modules/others/radar_metrics.h`](../src/modules/others/radar_metrics.h)
and is covered by the host-native suite `test/cpp/test_radar_metrics.cc`.

This page documents exactly what is measured, what is inferred, and what a single-radio ESP32
physically cannot measure — so an operator never mistakes a display convention for data.

---

## 1. What is measured

| Quantity | Source | Displayed as |
| :--- | :--- | :--- |
| RSSI | Wi-Fi scan results / BLE advertisement reports | `-72dBm` |
| Range | Inverse log-distance model of the smoothed RSSI | `12.4m` |
| Range uncertainty (±1σ) | Propagated filtered RSSI spread | `12.4m~3` |
| Range rate (closure) | Difference of consecutive ranges over elapsed time | signal-bar arrow, `Motion` row |
| Alert signatures | SSID/BSSID/encryption/OUI/company-ID/manufacturer data analysis | tracker, UAV, RF tool, evil twin flags |
| Remote ID fix | ASTM F3411 BLE service data (UUID `0xFFFA`) | `RID` row, true-position plot |
| CSI presence | Wi-Fi CSI window (RSSI-variance fallback on SoCs without CSI) | `PRESENCE` / `MOTION!` HUD dot |
| Perimeter state | Latched range comparison against the armed radius | `PERIM 10m`, `!4.2m`, `PERIM:` events |
| Proximity state | Latched range comparison against the tracked contact's proximity radius | `NEAR` / `PROX` chip, proximity pips |
| Bearing | **Only** after the triangulation wizard (three sampled positions) | `Brg 137 SE` |

### Range model

```
d = 10 ^ ((refRssi1m - rssi) / (10 · n))
```

- `refRssi1m` is the RSSI expected at one metre. BLE uses the advertisement TX power minus the
  41 dB one-metre path loss (iBeacon uses its calibrated value); Wi-Fi uses the scanner reference.
- `n` is the path-loss exponent, selectable at runtime because it depends on the site:
  **Open 2.0**, **Suburban 2.6** (default), **Urban 3.2** (concrete, metal studs, debris).
  Switching the model re-derives all cached ranges immediately.
- The model is clamped to 0.25 m … 250 m, so a malformed or saturated RSSI can never produce an
  infinite range, a NaN, or a blip outside the dish.

### One-point calibration

The default reference RSSI (`-45 dBm` Wi-Fi, `-59 dBm` BLE) is only a guess for a
generic device. **Radar menu → Calibrate @1m** fixes it: pick an emitter, hold the
device exactly one metre away, press `SEL` and the sampled RSSI becomes the
reference. An emitter that advertises its own reference (BLE TX power, iBeacon
calibration) always keeps it; the operator calibration replaces the guessed
default for everything else. The result is stored in `/radar_cal.json` (SD first,
LittleFS fallback) and re-applied to every cached contact immediately, so the
ranges and their ±1σ windows tighten without waiting for the next sweep.

### Remote ID drones

Drones that comply with **ASTM F3411 Remote ID** broadcast their identity, position
and often their operator's position in BLE service data under UUID `0xFFFA`. The
radar decodes those frames (`src/modules/others/radar_remoteid.h`) and:

- raises the contact as a UAV alert with its 20-character UAS ID;
- when the radar itself has a position (live GPS or a saved anchor), plots the
  drone at its **true** relative position instead of a slot bearing, sets the
  range from the reported WGS84 coordinates (±5 m, GPS class) and derives the
  closing rate from consecutive fixes;
- shows UAS type, baro/geo altitude, heading and speed in the device inspector,
  logs `UAV-RID <id> <alt>m`, and appends `rid,rid_alt_m,rid_heading_deg,
  rid_speed_mps,rid_uas_id,rid_op_lat,rid_op_lon` to the CSV.

Frames are validated before use: zeroed (`0,0`) positions, out-of-range
coordinates, unknown protocol versions and truncated payloads are dropped, and a
BLE service-data blob may carry several concatenated 25-byte messages. Remote ID
message packs as used by Wi-Fi NAN/Beacon are not decoded — the BLE legacy
transport sends single messages, which is what this scanner hears.

### CSI presence window

RSSI scanning can only see devices that transmit; a person behind a wall is
invisible unless they carry a radio. The firmware already ships a Wi-Fi **CSI**
motion/presence engine (`src/modules/wifi/csi_radar.cc`), and the tactical radar
now borrows it for a bounded window: **Radar menu → CSI Presence 8s** locks a
chosen AP's channel, starts the CSI receiver (or the RSSI-variance fallback on
SoCs without `CONFIG_ESP_WIFI_CSI_ENABLED`), shows the live `CALIB / STILL /
PRESENCE / MOTION!` state with a 0–100 motion score, and stops automatically
after eight seconds or on `ESC`.

While the window is open the tactical sweep is paused — one radio cannot be in
promiscuous CSI mode and hopping BLE/Wi-Fi sweeps at the same time. The verdict
is logged as `CSI MOTION|PRESENCE <rssi>dBm`, announced with one chirp, and kept
as a coloured dot next to the HUD header for 15 seconds. This detects *movement
and presence*, not identity or distance: it is explicitly a complementary
sensor for radio-silent humans, not a replacement for the RSSI ranging model.

### Cross-session follower memory

A tracker that follows the operator between places is invisible to any single
session. The radar therefore keeps a small persisted record per identity
(`/radar_followers.json`, SD first, LittleFS fallback): a salted hash of radio +
MAC, a label, two coarse **~110 m place cells**, first/last sighting and a
sighting count. Requirements for the `FOLL` flag:

- a position for the radar itself (live GPS or a saved anchor) at both sightings,
- the identity seen in **two distinct place cells**,
- and, when a wall clock is available, at least ten minutes between the two
  sightings (in-room jitter never leaves one cell, and a single visit is not
  "following").

Records expire after a week and are capped at 32 identities, so the file stays
tiny. The flag raises the contact to the alert list, shows `FOLL`, logs
`FOLLOW: <label> <places>p` and appends `follow_places,follow_sightings` to the
CSV. The MAC is never stored in clear: only the hash and a short label.

### Range uncertainty

```
σ_d = d · ln(10) · √(σ_rssi² + 1 dB²) / (10 · n)
```

`σ_rssi` is an EWMA of the squared residual between each raw frame and the smoothed level, so a
contact heard through heavy multipath reports a wider `~` window than a stable one. The 1 dB term
is the ESP32 RSSI quantisation floor, which keeps the readout from claiming better than ~9 %
accuracy. Two consequences follow directly from the formula: doubling the inferred range doubles
the absolute error, and a stronger (`n`) obstruction model shrinks the error for the same spread.

### Range rate

Closure is `(previous range - current range) / elapsed time`, EWMA-filtered, clamped to
±12 m/s, and decays to zero when a contact stops being re-measured (2.5 s hold). Positive means
the emitter is closing on the operator. `> 0.4 m/s` draws the filled arrow on the signal bar and
a `>` marker in the threat console; `< -0.4 m/s` draws the muted opening arrow and `<`.

---

## 2. Priority grading

`radar_metrics::gradeContact()` is the only source of the `CLEAR / LOW / HIGH / CRIT` labels used
by the scope, HUD, interactive list and threat console:

| Grade | Condition |
| :--- | :--- |
| `HIGH` | An alert signature flagged (evil twin, tracker, UAV, RF tool, stalker) **or** a perimeter breach |
| `LOW` | Inside 4 m |
| `CRIT` | Any combination that reaches three: alert signature, perimeter breach, inside 4 m, closing faster than 0.8 m/s within 15 m |

Close range combined with a fast inward range rate is the one combination that reaches `CRIT`
without any signature flag, because it is the measured signature of an emitter walking at the
operator.

---

## 3. Perimeter alarm

- Arm radius cycles `OFF → 5 m → 10 m → 15 m` (menu item, `P` on QWERTY keyboards, or the
  `Perimeter Watch 10m` entry which starts the radar with a 10 m ring already armed).
- The ring is drawn dashed on the dish at its true range and turns solid red while a contact is
  inside it. A strip under the status header names the closest/highest-priority intruder.
- Each entry fires one short two-tone burst (2.2 kHz / 1.5 kHz) and writes a `PERIM:` line to the
  event log; re-arming clears the latches. The 15 % hysteresis release means a contact hovering on
  the ring cannot retrigger the alarm every sweep.
- Alarms respect the global `Radar Beep` and `Sound` settings; with sound disabled the visual
  path (ring, strip, `!` markers, event log) still works.

---

## 4. Tracked-device proximity beep

- Lock a contact (`L`, the menu's `Lock` / `Fox-Hunt / Geiger`, or a second blip tap) and the radar
  pings while that contact's measured range stays inside the armed proximity radius.
- The radius cycles `OFF → 2 m → 5 m → 10 m → 20 m` from the radar menu
  (`Proximity Beep: 5m`) or with `O` on QWERTY keyboards. It starts armed at 5 m.
- Cadence tightens with the measured range: a slow ~0.9 s pip on the ring up to a fast ~0.15 s
  close-range alarm, while the pitch rises from 1.4 kHz to 2 kHz — so walking onto the contact is
  audible without looking at the screen.
- RF pentest hardware (Flipper Zero, Pwnagotchi, Hak5 / Marauder) is identified on the track and
  gets a distinguishable dual chirp instead of a single pip.
- The range is only trusted while the locked contact is still being re-measured (6 s freshness
  window), so a lost emitter stops the pings instead of repeating a frozen distance. The 30 %
  release hysteresis keeps a contact hovering on the radius from chattering.
- The ping yields to the Geiger ticks (when enabled) and to the perimeter alarm burst, and it
  respects the global `Radar Beep` and `Sound` settings. The Fox-Hunt header chip shows `NEAR`
  (inside radius), `PROX` (armed, outside), `BEEP` (Geiger ticks) or `MUTE`.

---

## 5. Display conventions

- **True-scale rings.** The plotted radius is linear in distance, like a real PPI. The two rings
  always sit at one third and two thirds of the selected range and are labelled with those true
  distances; the outer range label is the selected span.
- **Bearing scale.** The bezel carries 30° ticks and `000 / 090 / 180 / 270` labels. Bearing 000
  is up, matching the triangulation fix, so a fixed contact plots at its true bearing.
- **Sweep paint and trails.** A blip renders at full phosphor brightness while the sweep beam
  crosses its arc and dims once the beam is more than half a revolution away. Each contact keeps
  four coarse `(angle, range)` history points, drawn as a fading trail, so radial motion is
  visible between sweeps.
- **Slot bearing.** A single-radio RSSI scan cannot measure angle of arrival: RSSI is a scalar.
  Contacts without a triangulation fix are therefore plotted on a stable, deterministic slot (a
  hash of the MAC, with Wi-Fi additionally clustered by channel) so the same emitter keeps the
  same position on the dish. This is a display convention, not a bearing measurement — use
  `Locate / Triangulate` (three sampled positions, 2 m baseline) to obtain a real bearing, which
  is then labelled `Brg NNN` and never moves back to the slot scale.

---

## 6. Operator controls

| Input | Action |
| :--- | :--- |
| `UP / DOWN` (or trackball) | Select a contact / step the threat list |
| `LEFT / RIGHT` | Cycle the view (Scope → Table → Fox-Hunt → Threat console) |
| `SEL` | Radar menu (inspect, lock, calibrate @1m, CSI presence, zoom, filter, perimeter, proximity radius, propagation model, CSV export) |
| Touch | Softkey bar on ≥240×180 panels; tap a blip to focus, tap again to lock |
| `V` `Z` `F` `L` | View / zoom / radio filter / lock |
| `N` `G` `B` `O` | Noise filter / Geiger audio / radar beep / proximity radius |
| `P` `M` | Perimeter radius / path-loss model |
| `R` `Q` | Clear contacts / exit |

---

## 7. CSV export

`Export CSV` writes `/radar_log.csv` (SD first, LittleFS fallback) with one row per visible
contact:

```
ms,radio,category,subtype,vendor,name,mac,auth,ch,rssi,peak_rssi,dist_m,pkts,dwell_s,flags,
rel_x,rel_y,lat,lon,sigma_m,closure_mps,priority,in_perimeter,path_loss,
follow_places,follow_sightings,rid,rid_alt_m,rid_heading_deg,rid_speed_mps,
rid_uas_id,rid_op_lat,rid_op_lon
```

`sigma_m` is the ±1σ range error, `closure_mps` the smoothed range rate, `priority` the 0–3 grade,
`in_perimeter` the latch state at export time, and `path_loss` the propagation model label.
`follow_places` / `follow_sightings` are the persisted cross-session counts, and `rid` is `1` when
the contact broadcast an ASTM F3411 Remote ID fix, followed by its altitude, heading, speed, UAS ID
and operator coordinates (empty/zero when the frame did not carry them). The first 19 columns are
unchanged from earlier firmware, so existing log consumers keep working.

---

## 8. Authorized use

The radar is a passive receiver: it never joins, associates, probes, deauthenticates, jams or
transmits at the scanned emitters. Range, closure and priority are advisory estimates derived
from RSSI, with the uncertainty window printed explicitly for that reason. Use it only for
authorized security research, personal safety in your own environment, or lab testing, in line
with [`SECURITY.md`](../SECURITY.md).
