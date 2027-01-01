# Assembly & Commissioning Guide (CF64V V3.1 Mount)

Read the safety notes first before powering any board or attaching the timing belt.

## Safety Checklist

- Unplug the grinder from mains power before installing printed parts or touching the dial.
- **Tune the `MP1584EN` buck converter to `5.00 V` with a multimeter BEFORE connecting the CrowPanel.** Feeding `15 V` into the display will destroy the ESP32-S3 immediately.
- Keep the GT2 timing belt **off** until you have calibrated the `MKS SERVO42C` and verified the travel direction from the Web-UI.
- Note that the CrowPanel mounts rotated **`+90°` clockwise** for JST cable clearance. The firmware applies `270°` software rotation automatically.

## 1. Print the 3D Parts

All 11 parts print **support-free** on standard beds (`Part_02` is the largest at `113.3 x 123.5 x 112.0 mm`).

- **Material:** PETG or ABS is recommended near the stepper motor. PLA works as well because Auto-Hold releases motor coil power after 3 minutes of inactivity and immediately on display standby.
- **Walls / Infill:** 4 perimeters, 25 to 35% gyroid or grid infill, `0.2 mm` layer height.
- Print `Part_01_GT2_Zahnkranz_110T.STL` carefully with calibrated flow so the belt teeth seat cleanly without binding.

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

## 2. Install Brass Heat-Set Inserts

Press **16x `M3 x Ø 5.0 x L 5.0 mm`** brass heat-set inserts flush using a soldering iron:

- **12x** into `Part_04_EBox_Links`
- **2x** into the lower-right console bosses of `Part_02_Dachsattel_Komplett`
- **2x** into the front mounting bosses of `Part_06b_Deckel_Keil_30Deg`

Let all parts cool completely before tightening screws.

## 3. Wire & Tune Power

![Grind Control Wiring Diagram](wiring.svg)

1. Solder wires to the `15 V` USB-C PD trigger and the `MP1584EN` buck converter. `Part_04_EBox_Links` includes `3.0 mm` solder-pin clearance pockets underneath both boards.
2. Connect your USB-C PD supply (`15 V`, at least `2 A`) and measure `OUT+` / `OUT-` on the `MP1584EN` with a multimeter.
3. Turn the trim potentiometer until the output reads **`5.00 V`** (stay within `4.95–5.05 V`). Unplug power before continuing.
4. Snap the `MP1584EN` into its slot inside `Part_04_EBox_Links`.
5. Wire the CrowPanel 4-pin external JST UART header to the `MKS SERVO42C`:
   - `GPIO 43` (TX) -> SERVO42C `RX`
   - `GPIO 44` (RX) -> SERVO42C `TX`
   - `GND` -> SERVO42C `GND` (common ground with `15 V` and `5 V` rails)
   - Note: `GPIO 43` shares the CrowPanel's onboard LED pin; leave it dedicated to UART.

## 4. Center the Magnet & Configure MKS SERVO42C

1. Place `Tool_Magnet_Zentrierlehre_NEMA17.STL` over the rear shaft of the `17HD40005-22B` motor (align the cutout with the motor connector).
2. Glue the `6 x 2.5 mm` radial magnet centered on the shaft and wait until cured.
3. Remove the centering jig and mount the `MKS SERVO42C` PCB onto the rear of the motor.
4. Power up with `15 V` (belt still off) and configure the OLED menu directly on the SERVO42C:
   - Run **Cal** -> confirm `Cal OK`
   - **Mode:** `CR_UART`
   - **Baud:** `38400`
   - **MStep:** `16`

## 5. Flash Firmware & Connect WiFi

1. Open the [Browser Web Flasher](https://mrpsyco.github.io/GrindControl/) in desktop Chrome or Edge.
2. Connect the CrowPanel 2.1" Rotary via a data-capable USB-C cable.
3. Select **Stable**, click **Connect**, pick the serial port, and install.
4. Power the system and join the `GrindControl-Setup` WiFi network from your phone or laptop.
5. Enter your home WiFi credentials, wait for reboot, and open `http://grindcontrol.local` (or scan the QR code under **Setup -> WebUI** on the display).
6. Confirm the header shows `SERVO42C` instead of `SIM`.

## 6. Mechanical Assembly on the CF64V

1. Press `Part_01_GT2_Zahnkranz_110T` onto the CF64V dial ring so it sits square and flush.
2. Fit `Part_02_Dachsattel_Komplett` over the top of the grinder body and lock the underside with `Part_09_Klemmfuss_Rechts` and `Part_10_Klemmfuss_Links` (`4x M3 x 10 mm`).
3. Bolt `Part_05_Motorplatte_Links` with the NEMA 17 (`4x M3 x 8 mm` + washers) and `20T` GT2 pulley (9 mm width, 5 mm bore). Leave the set screws accessible so you can align the pulley plane with `Part_01`.
4. Attach `Part_04_EBox_Links` to the saddle (`4x M3 x 8–10 mm`) and mount `Part_05` (`1x M3 x 10 mm` upper + `2x M3 x 16 mm` lower through `Part_12a_Spannhalter_608ZZ`).
5. Assemble the `608ZZ` bearing onto the stepped sleeve and spacers from `Part_12b_608ZZ_Huelse_Set` (`1x M3 x 18 mm` + washer + `M3` DIN 934 nut in the rear slot of `Part_12a`).
6. Route the display cables through the rear channel of `Part_06b_Deckel_Keil_30Deg`, bolt the cover (`2x M3 x 8 mm` rear + `1x M3 x 8 mm` side), mount the CrowPanel into `Part_06a_Display_Becher` (`3x M3 x 6 mm`, rotated `+90°` CW for cable clearance), and secure `Part_06a` onto `Part_06b` (`2x M3 x 8–10 mm`).

## 7. Direction Check, Belt Tension & Zero Calibration

1. **Before fitting the belt:** Move `+5.0` from the Web-UI. On the CF64V dial, coarser (`+`) must rotate **counter-clockwise (CCW)** and finer (`-`) **clockwise (CW)**. If reversed, toggle **Settings -> Grinder Mechanics -> Invert motor direction**.
2. Slip the `6 x 300 mm` GT2 belt over the `20T` pulley and `110T` ring. Adjust pulley height so the belt runs flat with zero edge rubbing.
3. Slide the `608ZZ` tensioner vertically until the belt is snug without deflecting the motor shaft or causing tooth skipping during reversal. Tighten the `M3` lock nut.
4. Set the grinder to burr chirp / physical zero by hand (with **Freewheel** enabled on the display or Web-UI), then run **CAL 0** under **Setup -> Calibrate -> Set Zero** or in **Settings -> Motor & Calibration**.
5. Re-enable **Auto-Hold**, test moving back and forth (e.g., `20 -> 40 -> 20`), and verify the dial mark returns identically. If thread backlash is visible when moving coarser, tune **Anti-Backlash** between `0.5` and `1.0`.

## 8. GaggiMate Pro Sync & Bean Profiles

1. Open **Settings -> GaggiMate Connection** (or **Setup -> GaggiMate** on the display) and click **Discover** (or enter your host, e.g., `gaggimate.local`).
2. Enable **GM Auto-Sync on bean change** if you want switching a bean profile to select the linked GaggiMate brew profile automatically.
3. Add your beans under the **Beans** tab. Multiple beans can share the same GaggiMate profile.
4. Switch UI language between **EN** and **DE** anytime using the top-right button in the Web-UI; both the display and browser update together and persist in NVS.
