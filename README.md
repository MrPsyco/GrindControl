# Grind Control

Universal closed-loop stepper grind-dial controller, touch/rotary display UI, and GaggiMate integration for espresso and filter grinders.

- **Browser Web Flasher:** https://mrpsyco.github.io/GrindControl/
- **Latest Release:** https://github.com/MrPsyco/GrindControl/releases/latest
- **Guides:** [Assembly & Commissioning](docs/assembly.md) | [Adapting to Other Grinders](docs/other-grinders.md) | [Wiring Diagram](docs/wiring.svg)
- **License:** Firmware under **GPL-3.0** (3D-printed CAD STLs will be published separately on Printables under **CC BY-NC-SA 4.0**)

## Showcase

| Completed CF64V V3.1 Mount | Profile Switch Demo (Unedited) |
|:--------------------------:|:------------------------------:|
| ![Grind Control mounted on CF64V](docs/images/hero-cf64v.jpg) | ![Profile switching and return-to-position demo](docs/images/demo.webp) |

### Web-UI (`http://grindcontrol.local`, EN / DE)

| Grinder Control | Settings & Calibration |
|:---------------:|:----------------------:|
| ![Web-UI Grinder Tab](docs/images/webui-grinder.png) | ![Web-UI Settings Tab](docs/images/webui-settings.png) |

## Features

- **Universal grinder mechanics:** Ring teeth, pulley teeth, scale units per 360° revolution, thread pitch, max scale, and motor direction are all configurable directly in the Web-UI.
- **Dual UI (EN / DE):** Circular LVGL touch + rotary UI on the Elecrow CrowPanel 2.1" Rotary plus a responsive Web-UI (`http://grindcontrol.local`). Language switches live between **English** (default) and **German** and stays synced between both interfaces.
- **GaggiMate Pro sync:** Automatic mDNS discovery, live status/temperature readout, and optional profile switching when you change beans.
- **Precision & persistence:** Two-stage anti-backlash approach (coarse overshoot, settle, fine return), standstill detection, micro-trim correction, and 64-bit NVS multi-turn encoder recovery across reboots and power loss.
- **Safe power handling:** Auto-Hold releases motor coils after 3 minutes of inactivity and immediately on display standby so PLA mounts stay cool.
- **OTA updates:** Direct HTTPS pull from GitHub Releases (`Stable` and `Nightly` channels) with Mozilla CA bundle TLS verification and streaming SHA-256 checking, plus local `.bin` upload and ArduinoOTA fallback.

## Quick Start (Browser Flasher)

1. Open the [Browser Web Flasher](https://mrpsyco.github.io/GrindControl/) in desktop Chrome or Edge.
2. Plug the Elecrow CrowPanel 2.1" Rotary (ESP32-S3) into USB-C with a data cable.
3. Choose **Stable** (recommended) or **Nightly**, click **Connect**, select your serial port, and install.
4. After reboot, connect to the WiFi AP `GrindControl-Setup` and enter your home WiFi credentials.
5. Visit `http://grindcontrol.local` (or scan the QR code under **Setup -> WebUI** on the display).

## Hardware & BOM

### Electronics & Drive

| Qty | Part | Notes |
|-----|------|-------|
| 1 | Elecrow CrowPanel 2.1" HMI ESP32-S3 Rotary Display | `480x480` RGB ST7701S, CST820 touch, rotary encoder |
| 1 | MKS SERVO42C closed-loop stepper driver | UART mode (`CR_UART`), magnetic encoder |
| 1 | NEMA 17 stepper `17HD40005-22B` | `42 x 42 x 40 mm`, `1.8°`, `1.5 A` |
| 1 | GT2 timing pulley `20T` (9 mm width, 5 mm bore) | Mounted on motor shaft |
| 1 | GT2 closed timing belt `6 x 300 mm` | Connects `20T` pulley to `110T` printed ring |
| 1 | Ball bearing `608ZZ` (`22 x 8 x 7 mm`) | Used in bolt-on belt tensioner |
| 1 | USB-C PD trigger board (`15 V`) | Main motor power supply |
| 1 | `MP1584EN` buck converter | Adjusted to **5.00 V** before connecting the CrowPanel |

### Fasteners (CF64V V3.1 Mount)

- 16x brass heat-set inserts `M3 x Ø 5.0 x L 5.0 mm` (12x E-Box, 2x top saddle, 2x 30° display wedge)
- 4x `M3 x 8–10 mm` (saddle to E-Box)
- 3x `M3 x 10 mm` motor plate (or 2x `M3 x 16 mm` lower + 1x `M3 x 10 mm` upper when the `608ZZ` tensioner is mounted)
- 4x `M3 x 8 mm` + washers (NEMA 17 motor)
- 2x `M3 x 8 mm` (rear cover) + 1x `M3 x 8 mm` (side cover mount)
- 2x `M3 x 8–10 mm` (display cup to 30° wedge)
- 3x `M3 x 6 mm` (CrowPanel mounting)
- 4x `M3 x 10 mm` (bottom clamp feet)
- 1x `M3 x 18 mm` + 1x `M3` DIN 934 nut + washer (`608ZZ` belt tensioner)

## Wiring & Pinout

![Grind Control Wiring Diagram](docs/wiring.svg)

| From | To | Notes |
|------|----|-------|
| USB-C PD `15 V` | MKS SERVO42C `VM` / `GND` | Motor power |
| USB-C PD `15 V` | `MP1584EN` `IN+` / `IN-` | Tune output to **5.00 V** with a multimeter first |
| `MP1584EN` `OUT+` / `OUT-` | CrowPanel `5V` / `GND` | Display & ESP32-S3 power |
| CrowPanel JST `GPIO 43` (TX) | MKS SERVO42C `RX` | UART1 `38400` baud |
| CrowPanel JST `GPIO 44` (RX) | MKS SERVO42C `TX` | UART1 `38400` baud |
| CrowPanel `GND` | MKS SERVO42C `GND` | Common reference |

Note: `GPIO 43` is shared with the onboard LED on the CrowPanel. Do not drive it as an LED while UART is connected.

## MKS SERVO42C Required Settings

Configure these directly on the SERVO42C OLED menu before attaching the belt:

1. Center the `6 x 2.5 mm` magnet on the motor shaft (the V3.1 STL set includes a centering jig).
2. Run **Cal** and confirm `Cal OK`.
3. Set **Mode** to `CR_UART`.
4. Set **Baud** to `38400`.
5. Set **MStep** to `16`.

See the full [Assembly & Commissioning Guide](docs/assembly.md) before closing the belt loop.

## 3D-Printed Parts (CF64V V3.1 Mount)

All 11 parts print **support-free** (fits standard beds; largest part `Part_02` is `113.3 x 123.5 x 112.0 mm`). CAD STLs will be released on Printables under **CC BY-NC-SA 4.0**. For other grinders, see [Adapting to Other Grinders](docs/other-grinders.md).

| Part | File | Print Orientation (up) |
|------|------|------------------------|
| 1 | `Part_01_GT2_Zahnkranz_110T.STL` | Flat (`+Z`) |
| 2 | `Part_02_Dachsattel_Komplett.STL` | Inverted, roof flat on bed (`+Z`) |
| 3 | `Part_04_EBox_Links.STL` | Back wall flat on bed (`+Z`) |
| 4 | `Part_05_Motorplatte_Links.STL` | Flat (`+Z`) |
| 5 | `Part_06a_Display_Becher.STL` | Rear rim/bridge flat on bed (`+Z`) |
| 6 | `Part_06b_Deckel_Keil_30Deg.STL` | Cover underside flat on bed (`+Y`) |
| 7 | `Part_09_Klemmfuss_Rechts.STL` | Flat |
| 8 | `Part_10_Klemmfuss_Links.STL` | Flat |
| 9 | `Tool_Magnet_Zentrierlehre_NEMA17.STL` | Flat (`+Z`) |
| 10 | `Part_12a_Spannhalter_608ZZ.STL` | Front flat on bed (`Z=0`) |
| 11 | `Part_12b_608ZZ_Huelse_Set.STL` | Flat (`+Z`) |

## OTA Updates

Under **Settings -> Firmware Update (OTA)** in the Web-UI:

- **Stable:** Tracks the latest tagged `v*` GitHub Release (`/releases/latest/download/manifest.json`).
- **Nightly:** Tracks rolling automated builds from `main` (`/releases/download/nightly/manifest.json`).
- Local `.bin` upload and ArduinoOTA (`grindcontrol.local`) remain available as fallbacks.

Current dial position and zero offset are saved to NVS and LCD DMA is stopped before flashing.

## Build from Source

```bash
python -m unittest discover -s tests -v
pio run -e crowpanel_21_s3
python scripts/merge_factory_bin.py --out dist/firmware-factory.bin
```

To flash over USB or OTA via PlatformIO:

```bash
pio run -e crowpanel_21_s3 -t upload
pio run -e crowpanel_ota -t upload
```

## License

- **Firmware, Web-UI, documentation, and scripts:** [GNU General Public License v3.0](LICENSE).
- **3D-printed CAD models / STLs (Printables):** CC BY-NC-SA 4.0 (personal and non-commercial use with attribution).
