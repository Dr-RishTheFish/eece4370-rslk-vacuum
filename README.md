# EE/CE 4370 — Autonomous Robotic Vacuum Cleaner (TI-RSLK MAX)

## Hardware Safety First
> **WARNING:** Remove the **5V jumper** on the MSP432P401R LaunchPad before plugging it onto the TI-RSLK MAX chassis board (TI-RSLK MAX User Guide `SEKP166`, pp. 3, 10).

---

## Code Composer Studio (CCS) Setup
1. Open **Code Composer Studio** and select a workspace.
2. Go to **File → New → CCS Project...**
   - **Target:** `MSP432P401R`
   - **Project name:** `RSLK_Vacuum`
   - **Template:** `Empty Project (with main.c)`
3. Copy all `.c` and `.h` files from `/Users/rishthefish/Downloads/4370/` into your CCS project folder (replacing the default `main.c`).
4. Build the project (**Project → Build Project** or `Ctrl+B` / `Cmd+B`).
5. Flash to the LaunchPad via USB (**Run → Debug**).

---

## Controls & RGB LED State Codes
- **Idle (Waiting to start):** Blinking **Cyan**
  - Press **S1 (`P1.1`)** → Start autonomous cleaning routine
- **1-second launch delay:** Solid **Yellow**
- **Step 1 (`FIND_BOUNDARY`):** **Blue**
- **Step 2 (`ALIGN_FIRST_LINE`):** **Yellow** (+ Front-Left blinker)
- **Step 2 (`FOLLOW_EDGE_TO_CORNER`):** **Cyan**
- **Step 3 (`SWEEP_FIRST_EDGE`):** **Magenta**
- **Step 3 (`SWEEP_PASS`):** **White**
- **Step 3 (`BOUNDARY_ADVANCE`):** **Yellow** (+ Left/Right turn blinker)
- **Step 4 (Obstacle Bumper ISR):** **Red** (+ Rear blinkers)
- **Step 5 (`FINAL_EDGE_FOLLOW` → `DONE`):** Solid **Green** (+ all 4 chassis blinkers on completion)

---

## Physical Calibration Checklist
1. **Bench Sensor Check (`RUN_DIAG_ON_BOOT = 1` in `main.c`):**
   - Slide the robot over white floor vs. 30 mm black tape. RGB LED should turn **Green** when centered, **Yellow** when off-center, and **Off** on white.
   - If white floor triggers falsely, decrease `QTR_READ_WAIT_US` in `Reflectance.h` (e.g., `800U`). If black tape is missed, increase it (e.g., `1200U`).
   - Press each of the 6 bump switches (`Bump0..Bump5`) and verify all 4 chassis blinkers flash.
   - Set `RUN_DIAG_ON_BOOT` back to `0` for autonomous runs.
2. **Odometry Tuning (`Tachometer.h`):**
   - `TICKS_90_DEG` (default `180`): Adjust up/down by 5–10 ticks if 90° turns under/over-rotate on your floor.
   - `TICKS_180_DEG` (default `360`): Tune so obstacle 180° turns align straight back along the pass.
   - `TICKS_ONE_WIDTH` (default `96`, ~59 mm): Tune so successive passes have slight overlap (~5–8 mm) with zero missed strips.
3. **Motor Direction Check:**
   - If either wheel spins backward when commanded forward, flip `DIR_FWD`/`DIR_REV` for that channel in `Motor.c` or swap the encoder direction sign in `Tachometer.c` (`PORT5_IRQHandler`).

---

## Documentation Discrepancy Note (For Final Report)
- **Project Spec Fig. 8 caption (p. 5)** states the 8-channel line sensor is interfaced to ports 5 and 7 (`S0` on `P7.0` to `S8` on `P7.7`).
- **Fig. 8 schematic** and **TI-RSLK MAX User Guide (pp. 15–16)** show `CTRL EVEN` is on **`P5.3`**, `CTRL ODD` is on **`P9.2`** (Port 9), and the 8 channels are `0..7` (`P7.0..P7.7`). Both `P5.3` and `P9.2` are driven in `Reflectance.c`.
