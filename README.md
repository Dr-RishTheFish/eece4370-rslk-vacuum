![Autonomous robotic vacuum — a schematic of alternating sweeps on the TI-RSLK MAX](docs/images/coverage.svg)

<p align="center">
  <a href="#field-tests">Field tests</a> &nbsp; · &nbsp;
  <a href="#collision-recovery">Collision recovery</a> &nbsp; · &nbsp;
  <a href="#navigation">Navigation</a> &nbsp; · &nbsp;
  <a href="#run-the-robot">Run the robot</a> &nbsp; · &nbsp;
  <a href="docs/firmware.md">Firmware reference</a>
</p>

Our three-person team built a robot that finds a taped boundary, sweeps the floor in parallel passes and stops at the far corner. The challenge was knowing **when to follow the line and when to ignore it**. On the perimeter, eight infrared sensors guide the robot. Between edges, wheel encoders keep it straight.

<p align="center">
  <img src="docs/images/robot.jpg" width="601" alt="The assembled TI-RSLK MAX from above, at an angle and from underneath, showing the LaunchPad, drive wheels and sensor board">
  <br>
  <sub>UT Dallas EE/CE 4370 · Fall 2026 · Our lab prototype uses the sensor array as a simulated vacuum intake. It has no suction motor.</sub>
</p>

## Field tests

<table>
<tr>
<td width="43%" align="center"><img src="docs/images/arena.jpg" width="381" alt="Rectangular black tape boundary on a white test surface"></td>
<td valign="middle">

**Safe mode (S1) &nbsp; ~84 seconds**<br>
More consistent navigation and stopping position.

**Fast mode (S2) &nbsp; ~60 seconds**<br>
About 24 seconds faster, with a brief reverse pulse to limit overshoot.

</td>
</tr>
</table>

We tested on an approximately **51 × 32 cm** taped course. Across roughly three to four trials, run times varied by about three to four seconds. Fast mode cut the reported completion time by **about 29%**. We preferred safe mode when the final stopping position mattered.

These observations come from our lab report. The [current corner detection settings](docs/firmware.md#design-notes-and-ai-disclosure) differ from the reported test configuration.

## Collision recovery

<p align="center">
  <img src="docs/images/collision.jpg" width="454" alt="Three lab photos showing the robot approaching a water bottle, contacting it and turning away">
  <br>
  <sub>Obstacle test with a water bottle. The front switches detect contact.</sub>
</p>

The [Port 4 interrupt handler](BumpInt.c) stops the motors and records the hit. During an interior pass, the [navigation loop](VacuumFSM.c) backs up **40 encoder ticks**, turns **180°** and reverses the next turn direction. That last step keeps the robot moving into the next strip of floor after it returns to the boundary.

<details>
<summary>Compare the photos with the recovery diagram</summary>

![Three stages of bumper recovery showing approach, impact and reversed heading](docs/images/recovery.png)

The robot can encounter the same obstacle again. It repeats the maneuver without building a map.

</details>

## Navigation

![Navigation flow from mode selection through perimeter tracking, interior sweeps, collision recovery and the final stop](docs/images/navigation.png)

| Stage | What the firmware does | Why it matters |
| --- | --- | --- |
| Find the edge | Sample eight reflectance channels, brake at the tape and turn left. | The robot can start inside the course without a fixed heading. |
| Follow the perimeter | Adjust the two motor duties using proportional and derivative feedback. | The robot can center itself over the line as it approaches a corner. |
| Cross the interior | Balance wheel encoder counts and ignore boundary detections for the first 60 ticks. | The tape just crossed cannot immediately end the new pass. |
| Change lanes | Turn 90°, advance 96 ticks, then turn another 90°. | The nominal 58.6 mm shift leaves about 7.4 mm of overlap across a 66 mm sensor span. |
| Finish | Resume line tracking on the opposite edge, stop at the last corner and light all four indicators. | The operator can verify completion without a debugger. |

### Inside the controller

<p align="center">
  <img src="docs/images/hardware.png" width="630" alt="Reflectance sensors, encoders and bumpers feed the MSP432, which drives two motors and status LEDs">
</p>

The MSP432P401R runs at **48 MHz**. [Motor.c](Motor.c) divides a 12 MHz timer clock into 1,200 counts for **10 kHz PWM**. [Reflectance.c](Reflectance.c) reads the tape, [Tachometer.c](Tachometer.c) tracks wheel motion and [VacuumFSM.c](VacuumFSM.c) selects the control method for each stage.

## Run the robot

> [!IMPORTANT]
> Remove the **5V jumper** before mounting the LaunchPad on the TI-RSLK MAX chassis. Use a contained floor surface away from drop-offs. The bumpers do not provide a universal emergency stop.

1. Import the repository root into **Code Composer Studio** as an existing CCS project. Select the MSP432P401R target.
2. For a bench check, set `RUN_DIAG_ON_BOOT` to `1` in [main.c](main.c), build and flash. Check the sensor and bumper indicators. Restore `0` and flash again for floor runs.
3. Place the robot inside the taped course. When the LED blinks cyan, press **S1** for safe mode or **S2** for fast mode. Movement begins after one second.
4. If turns fall short or passes overlap too much, check the [calibration constants](Tachometer.h) against your surface.

[Pin assignments](docs/firmware.md#pin-assignments) · [LED states](docs/firmware.md#led-states) · [State diagram](docs/firmware.md#navigation-states) · [Design notes and AI disclosure](docs/firmware.md#design-notes-and-ai-disclosure)

---

*Photos and figures from our Fall 2026 embedded systems lab report. The banner illustrates the planned route, not a recorded trajectory.*
