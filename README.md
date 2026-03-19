# ESP32-S3 Bluetooth-to-USB X-Input Bridge

Professional firmware for **ESP32-S3-N16R8** that bridges Bluetooth gamepads (PS5, Switch, Xbox, etc.) to a **wired Xbox 360 controller** over USB. Intended for use with **LG TV (GeForce Now)** and other hosts that accept only the Microsoft Xbox 360 controller.

## Features

- **USB X-Input (Xbox 360):** Presents as VID `0x045E`, PID `0x028E` with the correct 20-byte report format over native USB OTG (GPIO 19/20).
- **Bluetooth HID Host:** Connects to BT gamepads via ESP-IDF Bluedroid HID host; supports universal controller mapping (BlueRetro-style).
- **Config Mode:** SoftAP (`ESP32-Gamepad-Config`), Captive Portal, mDNS (`config.local`), lightweight web server for **BT scan, pairing, and button remapping**.
- **Normal Mode:** WiFi off to reduce BT coexistence; only USB + BT tasks run.
- **NVS:** Paired controllers and remap table stored in NVS.
- **Watchdog:** Task WDT and USB disconnect recovery.

## Hardware

- **Board:** ESP32-S3-N16R8 (16 MB Flash, 8 MB PSRAM).
- **USB:** Native USB OTG on GPIO 19 (D−) / GPIO 20 (D+).
- **BOOT button:** GPIO 0 — long press (2 s) enters Config Mode.

## Requirements

- **ESP-IDF v5.x** (tested with 5.1+).
- **TinyUSB** component with **Vendor** class enabled (see Build).

## Build

```bash
idf.py set-target esp32s3
idf.py build
idf.py flash monitor
```

- Default `sdkconfig.defaults` sets 16 MB Flash, 8 MB PSRAM, BT HID Host, TinyUSB, WiFi SoftAP, mDNS, NVS.
- **TinyUSB Vendor class:** The project provides `main/tusb_config.h` with `CFG_TUD_VENDOR=1`. Ensure the TinyUSB component uses this (e.g. include path from `main/`) or enable **Vendor** in `idf.py menuconfig` under TinyUSB if your IDF uses Kconfig for it.

## Usage

1. **First boot:** Device starts in **Config Mode** (WiFi AP + web UI). Connect to `ESP32-Gamepad-Config`, open `http://config.local` (or the AP IP), pair your controller and optionally remap buttons. NVS is marked “configured” so next boot is Normal Mode.
2. **Normal mode:** USB cable to TV/PC; power on. BT connects to the first paired controller; USB presents an Xbox 360 controller. No WiFi.
3. **Re-enter Config:** Long-press BOOT for ~2 s; BT is stopped, AP + web server start again.

## Architecture

| Task        | Priority | Role                                      |
|------------|----------|-------------------------------------------|
| `usb_task` | High     | `tud_task()`, read gamepad state, send 20-byte X-Input report |
| `bt_task`  | Medium   | Watchdog feed; optional reconnect logic   |
| `mode_task`| Low      | Poll BOOT button; long press → Config Mode |

- **HID → State:** `hid_map` turns BT HID reports into a normalized `gamepad_state_t`; remap table from NVS is applied.
- **State → USB:** `usb_xinput_send_report()` builds the 20-byte X-Input report and sends it via TinyUSB Vendor IN endpoint.
- **Web server** uses a buffer in **PSRAM** when available to keep internal RAM for USB/BT.

## File Overview

| File             | Purpose |
|------------------|--------|
| `main.c`         | App init, Bluedroid/TinyUSB init, task creation, Normal vs Config mode |
| `usb_xinput.c/h`| X-Input 20-byte report, TinyUSB descriptor callbacks |
| `usb_descriptors.c/h` | Xbox 360 device/config/string descriptors |
| `gamepad_state.c/h`   | Normalized buttons/axes; remap table type |
| `hid_map.c/h`        | HID report → gamepad_state (default + per-controller mapping) |
| `bt_hid_host.c/h`    | Bluedroid HID host; report callback → state; connect/disconnect |
| `nvs_config.c/h`     | Paired devices, remap, first-boot flag |
| `web_config.c/h`     | SoftAP, captive portal, mDNS, HTTP server (PSRAM buffer) |
| `board_io.c/h`       | BOOT button long-press detection |
| `watchdog.c/h`       | Task WDT, USB disconnect notification |

## X-Input Report Format (20 bytes)

- Byte 0: `0x00` (report type)
- Byte 1: `0x14` (length 20)
- Bytes 2–3: Button bitmask (little-endian): LB, RB, Guide, A, B, X, Y, D-pad U/D/L/R, Start, Back, LS click, RS click
- Byte 4: Left trigger (0–255)
- Byte 5: Right trigger (0–255)
- Bytes 6–9: Left stick X/Y, Right stick X/Y (0–255, center 128)
- Bytes 10–19: Reserved (zero)

## License

Use and modify as needed for your project. Descriptor layout follows public Xbox 360 USB documentation (e.g. Tattiebogle, Parts Not Included).
