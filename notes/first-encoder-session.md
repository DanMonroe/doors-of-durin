# First session at home · isolated R4 encoders

**Goal** — identify the two bench sensors and record how each responds to its own magnet. Leave the installed R3, cabinet doors, motor shield and motor supply untouched. This session cannot establish door angles, home, safe travel or motor readiness.

Date __________  Operator __________  Firmware revision __________  Photos / log __________

## 1. Inventory before connecting anything

- [ ] Photograph the loose board markings, both sides of the multiplexer and each sensor, adapter labels and magnet packaging. Record actual parts below.
- [ ] Compare against the [proposed parts and routes](controller-upgrade.md) and [encoder map](../bench/Durin-Encoder-Map.png). Confirm connector orientation and pin assignments from the actual boards. Pause on any mismatch.
- [ ] Identify the separate UNO R4 WiFi. No shield, motor power, long extensions, or other peripherals belong on this bench.

| Item | Expected for this test | Actual / photo |
|---|---|---|
| Controller | UNO R4 WiFi, Qwiic Wire1 | |
| Multiplexer | Address 0x70, input and numbered outputs identified | |
| Sensors | Two AS5600 modules, each at 0x36 on its own channel | |
| Cables | Short Qwiic and matching sensor adapters | |
| Magnets | Confirm model, magnetization, quantity and size | |

## 2. Separate authorization points

1. **Before wiring**, review the actual parts and obtain explicit direction for electrical work. The planned route is Wire1 to the multiplexer input, channel 0 to left and channel 1 to right. Label the loose sensors L and R.
2. **Before upload**, verify the isolated USB-only board and its port against the [R4.1 guide](../arduino/Durin_R4/README.md). Record the port __________. Obtain separate upload direction. Only the motor-free `r4_encoder_bench` target belongs in this session.
3. **After an authorized upload**, open the serial monitor at 115200 baud. Save the original output. Each pass reports L and R, then attempts to deselect both channels. The sketch waits 250 ms between passes.

## 3. Record both channels at every step

Use the loose magnets only. Keep the other magnet still. Record counts or the exact error text. Do not turn the doors.

| Observation | L / channel 0 | R / channel 1 |
|---|---|---|
| Both magnets in place, stationary | | |
| Turn left slowly, note direction and counts before / after wrap | | |
| Turn right slowly, note direction and counts before / after wrap | | |
| Remove left magnet, then restore | | |
| Remove right magnet, then restore | | |
| Final stationary readings | | |

The raw count range is 0–4095. A transition between the ends of that range can be normal wraparound. Record the viewing direction used. The degrees printed are sensor angles. Do not copy them into door calibration.

## 4. Interpret the log

| Sketch output | What to record or review |
|---|---|
| MUX ERROR | Channel selection failed. Check the proposed input route and multiplexer identity. |
| MUX DISCONNECT ERROR | Deselect failed. Stop the session and review the shared bus before trusting channel identity. |
| SENSOR ERROR | The status register could not be read. Identify the affected branch. |
| NO MAGNET / FIELD TOO WEAK / FIELD TOO STRONG | Note magnet presence, orientation and spacing. Distinguish deliberate removal from unexpected loss. |
| ANGLE ERROR | A raw read failed or was out of range. Preserve the log for review. |

**Finish** — confirm that each label followed only its own magnet, both channels recovered after removal and no unexplained errors remain. If either channel fails, stop here and record what happened. Even a clean result ends this session. Extended cabling, installed alignment, switches and powered motion require separate review.

Result ☐ Independent response observed  ☐ Needs investigation  ☐ Not tested

Open issues __________________________________________________________________
