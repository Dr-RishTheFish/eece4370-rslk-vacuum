# Firmware reference

[Back to the project](../README.md) · [Pin assignments](#pin-assignments) · [LED states](#led-states) · [Build and calibration](#build-and-calibration)

## Navigation states

```mermaid
stateDiagram-v2
    [*] --> IDLE: Blinking Cyan (Wait for S1 or S2)
    IDLE --> FIND_BOUNDARY: S1 (Safe) / S2 (Fast)
    FIND_BOUNDARY --> ALIGN_FIRST_LINE: Black line detected
    ALIGN_FIRST_LINE --> FOLLOW_EDGE_TO_CORNER: Rotate LEFT onto line
    FOLLOW_EDGE_TO_CORNER --> CORNER_TURN_LEFT: Corner (five or more sensors or four on the turn side)
    CORNER_TURN_LEFT --> SWEEP_FIRST_EDGE: Turn LEFT 90 deg
    SWEEP_FIRST_EDGE --> BOUNDARY_ADVANCE: First perp. corner reached
    SWEEP_PASS --> OBSTACLE_TURN_180: Port 4 Bumper ISR
    OBSTACLE_TURN_180 --> SWEEP_PASS: Back up + 180 deg turn + flip parity
    SWEEP_PASS --> BOUNDARY_ADVANCE: Far boundary line hit
    BOUNDARY_ADVANCE --> SWEEP_PASS: 1-width advance complete (90 deg turn)
    BOUNDARY_ADVANCE --> FINAL_EDGE_FOLLOW: Opposite corner detected
    FINAL_EDGE_FOLLOW --> DONE: Final corner reached
    DONE --> [*]: Motors off + Solid Green LED
```

## Hardware architecture

```mermaid
flowchart LR
    MCU["MSP432P401R LaunchPad<br/>48 MHz Cortex-M4F"]
    QTR["8-Ch QTRX Line Sensor<br/>P7.0..P7.7 | P5.3 & P9.2"]
    MOT["Dual DRV8838 Drivers<br/>TA0.3/TA0.4 PWM | DIR | nSLP"]
    ENC["Hall-Effect Encoders<br/>P5.0/P5.2 IRQ | P10.4/P10.5 Dir"]
    BMP["6x Bump Switches<br/>Port 4 Falling-Edge ISR"]
    UI["LaunchPad S1/S2 + RGB<br/>& 4x Chassis Blinkers"]

    QTR -->|Digital Reflectance| MCU
    ENC -->|Wheel Ticks| MCU
    BMP -->|Collision Interrupt| MCU
    MCU -->|10 kHz PWM + Brake| MOT
    MCU -->|State Colors| UI
```

## Pin assignments

| Subsystem | Signal | MSP432 Pin | Notes |
| :--- | :--- | :--- | :--- |
| **QTRX-8 Line Sensor** | `CTRL EVEN` / `CTRL ODD` | `P5.3` / `P9.2` | Active HIGH IR emitter control |
| **QTRX-8 Line Sensor** | `S0..S7` (Right → Left) | `P7.0..P7.7` | 10 µs charge, ~1000 µs read |
| **Left Motor (DRV8838)** | `DIR_L` / `PWML` / `nSLPL` | `P5.4` / `P2.7` (`TA0.4`) / `P3.7` | 10 kHz Timer_A0 PWM |
| **Right Motor (DRV8838)** | `DIR_R` / `PWMR` / `nSLPR` | `P5.5` / `P2.6` (`TA0.3`) / `P3.6` | 10 kHz Timer_A0 PWM |
| **Bump Switches** | `Bump0..Bump5` (Right → Left) | `P4.0, P4.2, P4.3, P4.5, P4.6, P4.7` | Negative logic, Port 4 ISR |
| **Encoders** | `ELA/ELB` & `ERA/ERB` | `P10.5/P5.2` & `P10.4/P5.0` | Port 5 rising-edge ISR |
| **LaunchPad UI** | `S1` / `S2` / `RGB` | `P1.1` / `P1.4` / `P2.0..P2.2` | Mode select & status LED |
| **Chassis Blinkers** | `FL` / `FR` / `BL` / `BR` | `P8.0` / `P8.5` / `P8.6` / `P8.7` | Turn & collision indicators |

> **Hardware Safety:** Always remove the **5V jumper** on the MSP432P401R LaunchPad before mating it onto the TI-RSLK MAX chassis board.

## LED states

<p align="center"><img src="images/indicators.png" width="376" alt="Status colors and the four chassis indicator positions from the lab report"></p>

| LaunchPad State | RGB LED Color | Meaning |
| :--- | :--- | :--- |
| **Idle** | Blinking **Cyan** | Ready — press **S1** (`Safe`) or **S2** (`Fast`) |
| **Countdown** | **Yellow** (S1) / **Magenta** (S2) | 1-second launch delay |
| **Step 1 (`FIND_BOUNDARY`)** | **Blue** | Searching for initial black boundary |
| **Step 2 (`ALIGN_FIRST_LINE`)** | **Yellow** | Rotating left onto boundary |
| **Step 2 (`FOLLOW_EDGE_TO_CORNER`)** | **Cyan** | Following boundary CCW to first corner |
| **Step 3 (`SWEEP_FIRST_EDGE`)** | **Magenta** | Following perpendicular boundary |
| **Step 3 (`SWEEP_PASS`)** | **White** | Sweeping straight across room interior |
| **Step 3 (`BOUNDARY_ADVANCE`)** | **Yellow** | Turning & advancing 1 sensor width |
| **Step 4 (Obstacle Hit)** | **Red** | Bumper ISR triggered → 180° turnaround |
| **Step 5 (`FINAL_EDGE_FOLLOW` → `DONE`)** | **Green** (+ all blinkers) | Following final edge → stopped |

## Build and calibration
1. Import the repository root as an `MSP432P401R` project in **Code Composer Studio**.
2. **Build** (`Project → Build Project`) and **Debug/Flash** (`Run → Debug`).
3. To run bench sensor diagnostics, set `#define RUN_DIAG_ON_BOOT 1` in [`main.c`](../main.c) (set back to `0` for floor runs).
4. Fine-tune `TICKS_90_DEG`, `TICKS_180_DEG`, and `TICKS_ONE_WIDTH` in [`Tachometer.h`](../Tachometer.h) if needed for your floor surface.

## Design notes and AI disclosure

- **Calibration versions.** The lab report describes four consecutive corner readings. The [checked-in state machine](../VacuumFSM.c) sets `CORNER_DEBOUNCE_CNT` to two and accepts either five active channels or all four on the turning side. Use the source constants when reproducing this revision.
- **Limits.** A bumper interrupt requests a motor stop, but some timed maneuvers can continue. The robot has no dedicated lift detector. Keep it on a contained floor surface and away from drop-offs.
- **Line Sensor Pin Discrepancy:** The course specification (Fig. 8 caption) states the QTRX-8 is interfaced to Ports 5 and 7, whereas the schematic and TI-RSLK MAX User Guide (`SEKP166`, pp. 15–16) show `CTRL EVEN` on `P5.3` and `CTRL ODD` on `P9.2`. Both `P5.3` and `P9.2` are driven in [`Reflectance.c`](../Reflectance.c).
- **AI Disclosure:** Developed with assistance from Antigravity (Gemini) for driver scaffolding, state-machine design, and hardware debugging on the physical TI-RSLK MAX robot.
