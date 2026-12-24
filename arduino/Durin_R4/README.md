# UNO R4 WiFi controller

**Hardware validation pending.** The board has not arrived. Neither target has been uploaded or tested on a physical R4.

## R4.1 encoder bench

This is a separate, motor-free PlatformIO project. Keep the R3 installation intact. The entry point includes the [same sketch](../../bench/DurinEncoders/DurinEncoders.ino) used by Arduino IDE. Keep the full repository layout.

1. Read the [bench checkpoint](../../bench/README.md). Use only the isolated R4 WiFi with the short Qwiic harness. No motor shield or motor supply.
2. From this directory build with `pio run -e r4_encoder_bench`. The first run needs access to the PlatformIO registry.
3. Only after confirming the isolated board and its port with `pio device list`, use PlatformIO Upload for that board. Open the serial monitor at 115200 baud. Never upload this diagnostic to an installed controller.
4. Turn one magnet at a time. Check the matching channel, wraparound and field errors per the handbook. Record both readings before extending the cables.

## Offline check

From this directory with a C++17 compiler run

```sh
c++ -std=c++17 -Wall -Wextra -Werror -Itests tests/encoder.cpp -o /tmp/durin-encoder-test
/tmp/durin-encoder-test
```

A successful run exits silently. It exercises the shared diagnostic with fake Wire1 and Serial objects. It cannot establish board compatibility, physical wiring, real bus timeouts or motor safety. The blocking bench loop must stay separate from future motion firmware.

## R4.2 motion dry run

From the repository's `arduino/Durin_R4` directory run the offline checks with a C++17 compiler.

```sh
sh tests/check.sh
```

This runs the encoder simulation, 17 R3 regression cases against the new entry point, and an injected bus timeout during CLOSE. The timeout check verifies that both step counts stay frozen even after a fresh CLOSE request. Synthetic calibration is confined to host tests. The production configuration test checks the uncommissioned interlock.

Build each target separately with PlatformIO.

```sh
pio run -e r4_encoder_bench
pio run -e r4_motion_dry
```

The encoder bench remains the default. The motion target reuses the [R3 state machine](../Doors_of_Durin/src/motortest1.cpp) with simulated Wire, shield and stepper drivers. Its board build uses real GPIO inputs and LED outputs with the original uncommissioned configuration. Serial at 115200 reports simulated signed step counts, STOP and fault state. Counts are commands, never measured angles. The simulated stepper does not model acceleration or electrical timing.

**Keep the motion target build-only.** Leave the motor shield and motor supply disconnected. When the board arrives, start with the isolated R4.1 bench above. Record the board build result, channel readings, magnet response and field errors before connecting any other hardware.

## R4.3 closed-position checks

The dry run compares the estimated position of each idle, homed door with its closed switch. A released switch at zero or a pressed switch away from zero latches a fault. After the last closing jog step reaches zero, the next sample must show contact. Contact must remain stable through the configured debounce interval. Missing or interrupted contact at zero also latches a fault.

Both simulated motors release and both home references become unknown. Serial reports `REF=L` or `REF=R` for the first inconsistent door. `REF=-` means no reference fault was recorded. STOP and new commands cannot clear a latched fault. Inspect the switch, wiring and alignment before resetting and homing again. There is no automatic retry.

The offline runner adds six reference cases, including a fault while the other motor moves. It adjusts a temporary copy of the legacy fixture so each closed switch releases on that door's first opening step. The original R3 source and tests stay unchanged.

These checks use step counts and switch inputs. They cannot detect every disconnection or a stall between endpoints. The strict next-sample rule needs physical validation for switch timing and bounce before motor use.

## R4.4 simulated AS5600 feedback

Run `sh tests/check.sh` for the full suite. Only the host feedback tests enable `DURIN_FEEDBACK_TEST`. The R4.1 bench remains the only target that reads real encoders. The dry firmware still has no sensor input or motor output.

The simulation supplies independent AS5600 status, raw angle and timestamp samples before each motion loop. Each channel uses a closed offset and polarity to convert a 12-bit reading into degrees from closed, including through the 4095/0 boundary. This model assumes a direct pivot and travel below 180°. All calibration, timing and tolerance values in `tests/feed.h` are fictional.

The monitor compares measured travel since startup with cumulative signed step commands. A mismatch can indicate a stall, slip or calibration error. The monitor cannot distinguish those causes. A bad field, missing sensor, stale reading, out-of-range angle or tracking error latches a stop for both simulated doors. A healthy field alone cannot prove mechanical alignment.

For a future display, use the measured degrees only for a current valid sample. On a fault, discard both readings and show position unknown with the failed channel and reason. The restart test supplies known calibration and recovers angles without restoring homing or accepting OPEN. There is no persistent calibration storage, automatic restart, touchscreen transport or physical feedback loop yet.

## Next development gates

Both ARM builds compiled and linked with PlatformIO renesas-ra 1.9.0 and Arduino Renesas UNO 1.6.0. The offline checks passed. Verify the R4.1 physical bench when the board arrives. Validate the simulated reference checks against measured switch timing. Verify R4 pin mappings, interrupt handling, a bounded real I²C transport and actual motor driver timing before commissioning. Follow the [motor handoff](../../notes/HANDOFF.md) and [upgrade plan](../../notes/controller-upgrade.md).
