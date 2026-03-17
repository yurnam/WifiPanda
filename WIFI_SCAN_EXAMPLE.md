# WiFi Scanner Example for PandaTouch

This example demonstrates how to use the ESP32-S3's WiFi scanning capabilities with LVGL graphics on the PandaTouch display.

## Features

- **Real-time WiFi scanning** - Scans for nearby WiFi access points every 5 seconds
- **Auto-refresh** - Automatically updates scan results periodically
- **Manual refresh** - Tap the button to manually trigger a new scan
- **Signal strength visualization** - Shows RSSI with signal bars (|||| = excellent)
- **Security indicator** - Shows "L" for encrypted networks
- **Sorted results** - Access points are sorted by signal strength (strongest first)
- **Scrollable list** - Touch and scroll through all discovered networks

## UI Layout

```
+----------------------------------+
|  WiFi Scanner                    |
|  WiFi Access Points: XX found    |
+----------------------------------+
|  [W] NetworkName1   L |||-65 Ch:6|
|  [W] NetworkName2        |-70 Ch:11|
|  [W] NetworkName3   L || -78 Ch:1|
|  ...                            |
+----------------------------------+
|            [ Refresh ]           |
+----------------------------------+
```

## Display Elements

- **WiFi Icon** (W) - Always shown for each entry
- **SSID** - Network name (truncated if too long)
- **Security** - "L" indicates WPA/WPA2 encryption
- **RSSI** - Signal strength in dBm with visual bars:
  - `||||` = Strong signal (-50dBm to -60dBm)
  - `| ||` = Good signal (-60dBm to -70dBm)
  - `||` = Fair signal (-70dBm to -80dBm)
  - `|` = Weak signal (below -80dBm)
- **Channel** - WiFi channel number

## Technical Details

- **Platform**: ESP32-S3 with LVGL v9.3.0
- **Max APs displayed**: Top 20 networks shown from up to 32 discovered
- **Auto-refresh interval**: 5 seconds
- **Memory usage**: ~34% RAM, ~30% Flash

## How It Works

1. On startup, creates LVGL UI with scrollable list container
2. Triggers WiFi scan using `WiFi.scanNetworks()`
3. Polls `WiFi.scanComplete()` to detect when scan finishes
4. Parses results into struct array with SSID, RSSI, channel, encryption type
5. Sorts by signal strength and displays top networks
6. Automatically re-scans every 5 seconds or on button press

## Files

- `src/wifi_scan_demo.h` - Main WiFi scanner logic and UI code
- `src/main.cpp` - Entry point that calls the demo functions
- `platformio.ini` - PlatformIO project configuration

## Usage

1. Connect PandaTouch via USB
2. Deploy with: `pio run && pio deploy`
3. Device automatically starts scanning on boot
4. Tap button to manually refresh

## Notes

- WiFi must be disconnected from any network to scan properly
- Scanning takes ~2 seconds per scan
- Hidden networks (SSID broadcast disabled) won't appear in results
