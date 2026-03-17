# WiFi Scanner — WifiPanda

The built-in WiFi Scanner demo showcases the ESP32-S3's WiFi scanning capabilities together with LVGL graphics on the BigTreeTech Panda Touch 5" display. It runs automatically on every boot.

## Features

- **Real-time WiFi scanning** — discovers nearby access points using `WiFi.scanNetworks()`
- **SSID grouping** — multiple BSSIDs sharing the same SSID are grouped together (up to 25 SSID groups, up to 10 BSSIDs per group)
- **Auto-refresh** — automatically re-scans every 5 seconds after the previous results are displayed
- **Manual refresh** — tap the **Scan** button to trigger an immediate rescan
- **Signal strength visualization** — RSSI shown with bar indicators:
  - `||||` = Excellent (≥ −50 dBm)
  - `|||`  = Good (−50 to −60 dBm)
  - `||`   = Fair (−60 to −70 dBm)
  - `|`    = Weak (−70 to −80 dBm)
  - `dBm`  = Very weak (below −80 dBm)
- **Security indicator** — `L` (yellow) = encrypted network; blank = open network
- **Sorted results** — displayed strongest-first by RSSI
- **Scrollable list** — touch and scroll to browse all discovered networks
- **Drill-down details** — tap any SSID row to see a list of individual BSSIDs with RSSI, channel, and encryption type; tap any BSSID row for full AP details

## UI Layout

```
+--------------------------------------------+
|  WiFi Scanner (12 networks)                |
|  Ready                                      |
+--------------------------------------------+
|  W  HomeNetwork          L ||||  -48  Ch:6  |
|  W  OfficeWifi           L |||   -62  Ch:11 |
|  W  OpenGuest              ||    -71  Ch:1  |
|  W  Neighbor_2.4G        L |     -79  Ch:6  |
|  ...                                        |
+--------------------------------------------+
|              [ Scan ]                       |
+--------------------------------------------+
```

Tapping an SSID row opens a detail card listing each individual AP (BSSID) under that network name.

## Display Elements

| Element      | Description                                      |
|-------------|--------------------------------------------------|
| **W** icon  | Green "W" prefix for every row                   |
| **SSID**    | Network name (truncated to 20 chars with `.`)    |
| **L**       | Yellow lock icon for encrypted networks          |
| **Bars**    | Signal strength bars based on RSSI value         |
| **Ch:N**    | WiFi channel number                              |

## Technical Details

- **Platform**: ESP32-S3 with LVGL v9.3.0
- **Max SSID groups**: 25
- **Max BSSIDs per group**: 10
- **Max APs displayed**: top 20 by signal strength
- **Auto-refresh interval**: 5 seconds (configurable via `REFRESH_INTERVAL_MS` in `src/wifi_scan_demo.h`)
- **Scan mode**: synchronous (`WiFi.scanNetworks(false)`)

## How It Works

1. On startup, `pt_wifi_scan_demo_create()` builds the LVGL UI and immediately triggers the first scan.
2. `WiFi.scanNetworks(false)` is called after disconnecting from any existing network.
3. `pt_wifi_scan_demo_update()` is polled from the main `loop()` via `WiFi.scanComplete()`.
4. Completed results are grouped by SSID, sorted by RSSI, and rendered in the scrollable list.
5. After the display is updated the auto-refresh timer starts; 5 seconds later a new scan begins automatically.
6. Tapping **Scan** cancels auto-refresh and forces an immediate rescan.

## Files

| File | Purpose |
|------|---------|
| `src/wifi_scan_demo.h` | Simple flat-list WiFi scanner (reference implementation) |
| `src/main.cpp` | Full WiFi scanner: SSID grouping, drill-down AP details, entry point |
| `src/pt/pt_display.h` | Display + LVGL initialisation |
| `platformio.ini` | PlatformIO project configuration |

## Usage

1. Connect the Panda Touch via USB-C.
2. Build and upload:
   ```bash
   pio run -t upload --upload-port /dev/ttyUSB0
   ```
3. The scanner starts automatically on boot.
4. Tap any SSID row to drill into its individual access points.
5. Tap **Scan** to force an immediate refresh.

## Notes

- Hidden networks (SSID broadcast disabled) do not appear in results.
- Each scan takes roughly 1–3 seconds depending on channel density.
- The demo calls `WiFi.disconnect(true)` before scanning to release any existing connection; do not call this demo alongside code that manages a WiFi connection.
