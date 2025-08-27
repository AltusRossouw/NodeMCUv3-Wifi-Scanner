# ESP8266 Wi‑Fi Scanner (NodeMCU v3 + PlatformIO)

A minimal PlatformIO project for a NodeMCU v3 (ESP8266) that starts a Wi‑Fi Access Point, serves a tiny web UI, and scans for nearby Wi‑Fi networks on demand.

## Requirements
- NodeMCU v3 (ESP8266)
- VS Code + PlatformIO extension (or PlatformIO Core/CLI)
- Micro‑USB cable

## Quick Start
1. Open this project in VS Code with PlatformIO.
2. Connect your NodeMCU via USB.
3. Build and upload:
   - In VS Code: PlatformIO > Upload
   - Or CLI: `pio run -t upload`
4. After upload, open the serial monitor at 115200 baud to see logs:
   - In VS Code: PlatformIO > Monitor
   - Or CLI: `pio device monitor -b 115200`
5. Connect your computer/phone to the ESP AP:
   - SSID: `WiFiScanner-ESP8266`
   - Password: `scan12345`
6. Open http://192.168.4.1 in your browser and click “Scan”.

## Project Structure
- `platformio.ini` — PlatformIO environment for `nodemcuv2` (ESP8266)
- `src/main.cpp` — Firmware: AP + HTTP server + simple HTML UI + scan endpoint

## Configuration
- Change AP SSID/password:
  - In `src/main.cpp` edit `AP_SSID` and `AP_PASSWORD` (min 8 chars).
- Station mode (join your router instead of hosting an AP):
  - Replace `WiFi.mode(WIFI_AP_STA)` with `WiFi.mode(WIFI_STA)`
  - Add `WiFi.begin("YourSSID", "YourPass");` and wait for `WiFi.localIP()`
  - Browse to the printed IP instead of 192.168.4.1
- Speeds (optional):
  - Serial monitor: `monitor_speed = 115200` in `platformio.ini`
  - Upload: `upload_speed = 921600` (lower if uploads fail)

## HTTP Endpoints
- `/` — Serves the HTML UI.
- `/scan` — Triggers a Wi‑Fi scan and returns JSON:
  ```json
  {
    "count": <number>,
    "networks": [
      {
        "ssid": "Example",
        "bssid": "AA:BB:CC:DD:EE:FF",
        "rssi": -51,
        "channel": 6,
        "encryption": "WPA2-PSK (CCMP)",
        "hidden": false
      }
    ]
  }
  ```

## Notes
- Scanning is blocking and can take a few seconds; the UI shows “Scanning...” meanwhile.
- The device runs in AP+STA by default to allow scanning while serving the UI.
- If you don’t see the AP, power cycle the board and check the serial log.
- If scans find zero networks, try moving closer to routers or away from interference.

## License
Public domain / Do what you want. 