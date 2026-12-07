# ESP32-WROOM-32 Deauther Port + Web Flasher

Architectural port of `SpacehuhnTech/esp8266_deauther` to ESP32-WROOM-32 (`D0WDQ6`) on Arduino-ESP32 + FreeRTOS, paired with a standalone Web Serial flasher (`flasher/index.html`).

## Module Mapping (`esp8266_deauther` -> ESP32)

| Original Module | ESP32 Equivalent | Implementation Notes |
|---|---|---|
| `wifi.cpp` | `include/wifi_engine.h`, `src/wifi_engine.cpp` | `esp_wifi_80211_tx(WIFI_IF_AP, ...)` + `esp_wifi_set_promiscuous_rx_cb()` + `ieee80211_raw_frame_sanity_check` override |
| `Scan.cpp` | `WiFiEngine::startScan()`, `wifi_sniffer_cb()` | Channel hopping across Ch 1-13 on Core 0, parsing Beacons (`0x08`), Probe Requests (`0x04`), and Data (`ToDS`/`FromDS`) |
| `Accesspoints.cpp`, `Stations.cpp`, `SSIDs.cpp` | `include/targets.h`, `src/targets.cpp` | Static fixed-capacity pools (`64` APs, `96` STAs, `32` SSIDs) protected by FreeRTOS mutex |
| `settings.cpp` | `include/settings_mgr.h`, `src/settings_mgr.cpp` | Persistent NVS storage via `Preferences` (`deauther` namespace) |
| `web_interface` | `include/web_ui.h`, `src/web_server.cpp` | `PROGMEM` single-page UI + `WebServer` on `192.168.4.1` (`/scan`, `/deauth`, `/beacon`, `/settings`, `/targets`, `/select`) |
| `CLI.cpp` | `include/cli.h`, `src/cli.cpp` | Serial 115200 baud CLI (`scan`, `show`, `select`, `deauth`, `beacon`, `stop`, `status`, `save`) |
| Dual-Core Scheduler | `src/main.cpp` | `wifiTask` pinned to Core 0 (`WIFI_TASK_CORE`), `uiTask` pinned to Core 1 (`UI_TASK_CORE`) |

## `libnet80211.a` Deauth Frame Bypass

Precompiled `libnet80211.a` (`ieee80211_output.o`) blocks `0xC0` deauthentication frames inside `ieee80211_raw_frame_sanity_check()`. Two complementary bypasses are configured:
1. `src/wifi_engine.cpp` defines `extern "C" int ieee80211_raw_frame_sanity_check(int32_t, int32_t, int32_t) { return 0; }` paired with `-Wl,-zmuldefs` in `platformio.ini`.
2. `patches/patch_libnet80211.py` runs as a PlatformIO `pre:` script to back up `libnet80211.a` to `libnet80211.a.orig` and weaken `ieee80211_raw_frame_sanity_check` in `ieee80211_output.o` via `xtensa-esp32-elf-objcopy`.

## Integration Guide: Compile `.bin` Images & Flash via Browser

### 1. Compile Firmware & Generate `.bin` Artifacts
Run PlatformIO in the project root:
```bash
pio run -e esp32dev
```
After compilation succeeds, PlatformIO outputs the three flash images at:
- Bootloader (`0x1000`): `.pio/build/esp32dev/bootloader.bin`
- Partitions (`0x8000`): `.pio/build/esp32dev/partitions.bin`
- Firmware (`0x10000`): `.pio/build/esp32dev/firmware.bin`

### 2. Host the Web Flasher Locally
Web Serial API requires `localhost` or `https://`. Serve `flasher/` with Python:
```bash
python -m http.server 8000 --directory flasher
```
Open `http://localhost:8000/` in Chrome or Microsoft Edge.

### 3. Flash ESP32-WROOM-32 from Browser
1. Connect the ESP32-WROOM-32 via USB.
2. Click **Connect Device** and select the USB-UART COM/tty port (hold `BOOT` if your board lacks auto-reset).
3. Select the three compiled `.bin` files:
   - `0x1000` -> `.pio/build/esp32dev/bootloader.bin`
   - `0x8000` -> `.pio/build/esp32dev/partitions.bin`
   - `0x10000` -> `.pio/build/esp32dev/firmware.bin`
4. Click **FLASH FIRMWARE** and wait for 100% completion + automatic reset.

### 4. Connect to Deauther UI
- WiFi SoftAP: `ESP32-Deauther` / password `deauther32`
- Web Interface: `http://192.168.4.1/`
- Serial CLI: `115200` baud (`pio device monitor -b 115200`)
