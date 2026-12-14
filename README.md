# Grind Control

Universal closed-loop stepper dial controller, touch/rotary HMI, and GaggiMate integration for espresso and filter grinders.

## Hardware

- **Controller & Display:** Elecrow CrowPanel 2.1" HMI ESP32-S3 Rotary Display (`480x480` RGB, CST820 touch + rotary encoder)
- **Motor:** MKS SERVO42C closed-loop stepper over UART (`38400` baud)
- **Grinder Mechanics:** Configurable in the Web-UI (`Ring Teeth`, `Pulley Teeth`, `Units/Rev`, `Thread Pitch`, `Max Scale`, `Backlash Compensation`, `Motor Direction`)

## Features

- Dual UI: CrowPanel circular LVGL interface + embedded responsive Web-UI (`http://grindcontrol.local`)
- Bean profile storage (up to 20 profiles in NVS) with optional GaggiMate profile auto-sync
- Standstill-gated positioning + anti-backlash approach + NVS multi-turn encoder recovery
- Display-DMA safe OTA updates:
  - **GitHub Direct-Pull OTA (`Stable` / `Nightly`):** Pulls `manifest.json` and `firmware.bin` over HTTPS with ESP-IDF Mozilla CA bundle verification and streaming SHA-256 check
  - **Local `.bin` Upload & ArduinoOTA** fallback

## GitHub OTA Channels

- **Stable:** Latest tagged release (`v*`) via `/releases/latest/download/manifest.json`
- **Nightly:** Rolling automated build from `main` via `/releases/download/nightly/manifest.json`

## Build & Test

```bash
python -m unittest discover -s tests -v
pio run -e crowpanel_21_s3
```
