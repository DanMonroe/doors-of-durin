# Doors of Durin: motor control handoff

Read this first. It is written for an assistant (or person) with no prior context who is continuing the work. The detailed requirements live in `notes/motor-control-plan.md`; this file says what exists, what is true today, and what must not be done.

Snapshot taken 2026-12-21 from branch `motor-safety-fixes` at commit `cfe8a36` (committed 2026-11-23). The branch is pushed to `origin` (`DanMonroe/doors-of-durin`); no pull request exists and `main` does not contain this work.

## 1. What the project is

An Arduino Uno R3 controls two stepper-driven doors through an Adafruit Motor Shield V2.3. Physical controls: a STOP button, two OPEN/CLOSE buttons sharing one analog pin through a resistor ladder, two potentiometer knobs for small manual jogs, and a closed-limit switch per door. There are a green "ready" LED and a red "busy" LED. A 16x2 I2C LCD and per-door open-limit switches are optional and disabled by default.

The firmware is a single file, `arduino/Doors_of_Durin/src/motortest1.cpp`, replacing an older "GO button cycles states" design.

## 2. Hard rules (do not break these)

1. **No guessed calibration.** Opening angles, step-to-degree conversion, jog sensitivity, travel limits, speeds, accelerations and timeouts are deliberately unset (`0`/`false`) in `include/motor_control_config.h`. Do not invent values to get past the gates. Ask the owner.
2. **Do not enable hardware motion** or tell the user a change is safe to run on the doors. Nothing has been verified on real hardware.
3. **Software release is not a safety cutoff.** `Adafruit_StepperMotor::release()` only stops commanded winding drive. A brownout, hung MCU, failed driver or broken I2C bus can defeat it. Do not describe the firmware as providing physical safety.
4. **No blocking motion.** No `delay()` and no blocking `runToPosition()`. The 3-second CLOSE delay is nonblocking and uses a rollover-safe `millis()` comparison.
5. **STOP has first priority** in every loop pass, before delay expiry, commands, limit processing or stepping. The D2 interrupt handler only sets a flag. No Serial, Wire, release or stepping calls in the ISR.
6. **Do not edit `notes/doors-motor-schematic.svg`** without coordinating. The plan says another contributor owns it.
7. **Keep one firmware entry point.** `platformio.ini` selects `src/motortest1.cpp` by excluding `main.cpp`, `led_main.cpp` and `motor_main.cpp`. Do not silently re-enable the historical sound/SD programs: pins D3/D4 and D11/D12 conflict with them.
8. Test-fixture values in `test/host/config/motor_control_config.h` are synthetic. Never copy them into `include/`.

## 3. File map

| Path (under `arduino/Doors_of_Durin/` unless noted) | Purpose |
| --- | --- |
| `src/motortest1.cpp` | The active firmware (about 1265 lines): state machine, STOP, homing, opening, jogs, LEDs, optional LCD |
| `include/motor_control_config.h` | Every commissioning value and feature flag. Uncalibrated by design |
| `include/DOD_Display.h` | Optional LCD driver (assumes an unconfirmed PCF8574 backpack at `0x27`) |
| `include/pins.h` | Shared pin constants; STOP is `DOD_PIN_stopButton = 2` |
| `platformio.ini` | Build config. Env `motor_and_sound`, board `uno`. `upload_port` is hard-coded to `/dev/cu.usbmodem21401` |
| `test/host/run-tests.sh` | Builds and runs the host simulation with `clang++` |
| `test/host/tests.cpp` | The test cases (about 386 lines) |
| `test/host/stubs/` | Fake Arduino, Wire, Adafruit shield and AccelStepper |
| `test/host/config/motor_control_config.h` | Synthetic calibration used only by tests |
| `notes/motor-control-plan.md` (repo root) | Full requirements, open decisions, acceptance and commissioning checklists |
| `notes/doors-motor-schematic.svg` (repo root) | Proposed wiring schematic (not a verified build) |

## 4. Behavior implemented in the firmware

Pins: closed limits left D12 / right D11 (active LOW, `INPUT_PULLUP`); optional open limits left D3 / right D4 (normally closed to GND, HIGH means tripped or disconnected); green LED D8, red LED D9; button ladder A0; knobs left A1 / right A2; STOP D2 (active HIGH, interrupt on RISING plus level sampling). Left motor is shield port 2, right is port 1.

- **Reset or STOP:** cancel both targets, any jog, and any pending delayed CLOSE; invalidate both homed flags; release both motors from normal (non-ISR) code. OPEN is refused until a new CLOSE homes both doors. Releasing STOP never causes motion.
- **CLOSE:** homes each door independently to its own closed limit. A door whose limit is already asserted takes no steps. On reaching the limit that door stops, releases and zeroes its position while the other continues.
- **OPEN:** only after both doors are homed. Each door moves to its own absolute target and releases independently. Repeated OPEN does not accumulate travel.
- **CLOSE while opening:** STOP, wait 3 s nonblocking (both motors released, red LED on), then close. A STOP at any time, including at the expiry boundary, cancels it.
- **OPEN while closing:** STOP only. Nothing is queued.
- **Knob jogs:** a filtered change in a knob's ADC value above a deadband produces one capped finite move for that door. A stationary knob does nothing. Knob changes during motion, the delay, or held STOP are discarded.
- **LEDs:** green when idle and not faulted. Red when busy (either motor moving, or the delay). Both off while STOP is held. Red blinks while a fault is latched.
- **Faults:** a homing/opening/jog budget miss, invalid config on a required operation, shield init failure, or I2C timeout latches a fault and cancels/releases everything.
- **Uncalibrated production config:** no motor steps are produced, and an explicit CLOSE latches a fault. This is intended.

## 5. Where the plan and the code differ or are unresolved

- **Fault recovery is reset only.** The code never clears `controllerFault`; only a power cycle or reset does. The plan recommends physical inspection plus an explicit acknowledgement and a fresh CLOSE; the acknowledgement mechanism was never decided.
- **Fault blink exists in code**, but the plan says no fault indication pattern was agreed. Treat the blink as unconfirmed.
- **Revised requirement not implemented:** after STOP is released, manual knob jogs should work while closed limits are not asserted, even before a new CLOSE. Unresolved: whether eligibility is per door, and how opening travel is bounded without a valid home reference.
- **Checkbox status in the plan is stale.** Most `[ ]` boxes under "Agreed behavior" are implemented in code and exercised in host tests. Only the "Logic acceptance checklist" items marked `[x]` were explicitly checked off. The unchecked acceptance items (boot/limit combinations, timer rollover, simultaneous knobs and so on) have not been fully covered.
- **ADC thresholds** (`buttonBothMin/Max`, `buttonCloseMin/Max`, `buttonOpenMin/Max`, `buttonNeutralMin`) come from the proposed resistor ladder, not from measurement.
- **Recommended, unconfirmed policies** are flagged in config as `recommendedUnconfirmed...`: do not close a door already past its automatic target, and discard simultaneous significant changes on both knobs.

## 6. Decisions only the owner (Dan) can make

1. Automatic opening angle for each door, and whether they are equal.
2. Shaft-to-door-angle relationship per door (steps per revolution, stepping mode, gearbox/linkage, backlash, linearity).
3. Knob-to-jog mapping, which turning direction opens each door, and per-event jog cap.
4. Mechanical maximum travel, homing timeout and step budget, opening and jog budgets, acceptable STOP latency, switch debounce.
5. Behavior of OPEN after a manual jog has passed the automatic target (recommended: leave that door released).
6. Fault acknowledgement mechanism.
7. The exact LCD board, address and library.
8. Whether to add a physical motor-power cutoff and normally-closed supervised limit circuits (the plan recommends both).

## 7. Build and test

Host simulation (no hardware, needs `clang++`), from the repo root:

    ./arduino/Doors_of_Durin/test/host/run-tests.sh

Last run 2026-12-21: all 17 runs printed PASS (13 default cases, `open-limit` in two builds, `open-limit-jog`, `uncalibrated-config`). The suite uses fakes, so it checks control flow and commanded steps/releases only. It does not show wiring, electrical disconnect behavior, real library timing, motor current or torque, STOP latency, or mechanical safety.

Firmware build (needs PlatformIO; the plan notes Core 6.2.0 and that a build auto-updated `tool-scons`):

    cd arduino/Doors_of_Durin && pio run

Change `upload_port` in `platformio.ini` before uploading from a different machine. Do not upload to hardware that is wired to doors until the commissioning checklist in the plan has been followed with a physical cutoff available.

## 8. Suggested next steps

1. Get answers to section 6 from Dan, then fill in `motor_control_config.h` one door at a time during supervised commissioning.
2. Decide and implement the fault acknowledgement mechanism.
3. Resolve and implement (or drop) the post-STOP manual-jog requirement.
4. Measure the A0 ladder ADC values and update the button windows.
5. Close the remaining unchecked acceptance items with new host tests.
6. Work through the hardware commissioning checklist in the plan, with motor power isolated first.
7. Update the plan's checkboxes to match reality.

## 9. Working agreements

- Keep changes focused on motor control and its build, configuration and documentation.
- Do not claim anything passes or is safe beyond what was run. State what is simulated and what is untested on hardware.
- Nothing should be committed until Dan has seen the behavior and confirmed it.
