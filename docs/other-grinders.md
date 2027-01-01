# Adapting Grind Control to Other Grinders

Grind Control does not hardcode CF64V ratios into the control loop. Once you design or print a bracket and ring gear for your grinder, configure all mechanical ratios directly under **Settings -> Grinder Mechanics (Universal)** in the Web-UI.

## How the Math Works

The firmware converts dial units into 16-bit multi-turn `MKS SERVO42C` encoder counts (`65536` counts per motor revolution):

```text
belt_ratio      = ring_teeth / pulley_teeth
counts_per_unit = (65536 * belt_ratio) / units_per_rev
```

Your existing grind setting is preserved automatically when you update these values, and the zero offset recalculates from the current encoder count.

## Parameters to Measure

### 1. Ring Teeth (`20–300`) & Pulley Teeth (`10–80`)

Count the exact teeth on your printed dial ring gear and your motor pulley.

- Default (CF64V V3.1): `110T` ring / `20T` pulley (`5.50:1` ratio)
- Example (custom DF64 ring): `96T` ring / `16T` pulley (`6.00:1` ratio)

Higher ratios give more torque and finer positioning resolution, at slightly slower travel speed.

### 2. Scale / 360° (`10–360`)

This is **NOT** the highest printed number on your dial unless the numbers wrap all the way around `360°`. It is how many dial units correspond to **one full 360° rotation**.

- **CF64V example:** Numbers `0–90` span `270°` (`3°` per unit). Therefore `360 / 3 = 120` units per revolution.
- **Full-circle `0–100` example:** Numbers `0–100` span `360°`. Therefore `units_per_rev = 100`.
- **Formula:** `units_per_rev = dial_range * (360 / dial_arc_degrees)`.

### 3. Thread Pitch (`0.30–2.00 mm/rev`)

Found under **Settings -> Motor & Calibration**. This value only affects the calculated **Burr Gap** readout in micrometers (`dial * pitch_mm * 1000 / units_per_rev`). Measure the axial travel of the upper carrier over one full `360°` turn with calipers if the pitch is not published.

### 4. Motor Direction (`Invert motor direction`)

Always test **with the belt removed first**.

- Command a move from `10.0` to `15.0` (coarser / `+`).
- If the motor turns the wrong way relative to your grinder's dial, toggle **Invert motor direction** and save.
- `On` (default): CCW = coarser (`+`), CW = finer (`-`).

### 5. Max. Scale Safety Limit (`90–180`)

Only raise **Max. Scale** above `90` after turning the grinder dial **by hand** to verify safe mechanical travel without bottoming out, unscrewing the carrier, or colliding with the bezel.

### 6. Anti-Backlash (`0.0–3.0`) & Motor Speed (`1–40`)

- **Motor Speed:** Start around `8–12` for quiet operation and high torque against burr-thread friction. Lower speeds increase hold margin against belt skipping.
- **Anti-Backlash:** When moving coarser, Grind Control overshoots by this amount, pauses briefly to settle, and approaches the final target moving finer. Set to `0.0` to disable, or tune between `0.5` and `1.0` depending on thread play and belt stiffness.

## Sharing Your Mount

If you design a printable mount for another grinder (DF64, DF64V, Niche, Eureka, etc.), you are welcome to link your STLs and verified `Settings -> Grinder Mechanics` parameters via a pull request or issue.
