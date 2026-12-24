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

## R4.5 console protocol simulation

The R4 owns local motion. The planned first RS485 link sends status from the R4 to the Waveshare only. No Serial1 or transceiver driver is enabled. Both endpoints run in host tests using [console.h](src/console.h). The motion dry build includes the snapshot adapter. Only the feedback simulation supplies measured angles.

- Poll the publisher with a fresh snapshot. Send on state change or every 100 ms. These are simulation defaults.
- Feed bytes to Parser, then pass decoded status to Display. Only fresh status updates the screen. If 500 ms pass without an accepted update, show **Link lost** and unknown angles, and silence effects. Physical controls remain active. Communication alone never starts or cancels motion.
- For STOP, keep any last estimate visually separate in amber as unverified. The live angle fields are unavailable. Fault messages identify the affected side when known. The UI and audio behavior are future work.
- Use a 16-bit sequence per status, wrapping through zero. Reject repeats and older frames while online. After timeout a different sequence can resynchronize after reboot. Flush queued data on reconnection. This version cannot distinguish delayed buffered frames from a fresh session.
- In return-path tests only, command 1 requests a status refresh. ACK echoes the sequence and command, then the publisher can send a fresh snapshot. Other commands are denied. No motion command exists. The physical return channel remains undecided.

### Version 1 wire format

All multibyte values use big-endian order. Each frame contains 16 bytes.

| Offset | Meaning |
|---|---|
| 0–2 | 0x44, 0x52, version 1 |
| 3 | 1 status, 2 request, 3 accepted, 4 denied |
| 4–5 | Sequence number |
| 6 | State 0 unknown, 1 idle, 2 opening, 3 closing, 4 jogging, 5 reversal delay, 6 stopped, 7 fault |
| 7–8, 9–10 | Left and right angle in tenths of a degree, 0xffff unavailable |
| 11 | Reason enum in console.h, 0 when healthy |
| 12 | 0 unspecified, 1 left, 2 right |
| 13 | Command, 0 in status |
| 14–15 | CRC-16/CCITT-FALSE over bytes 0–13 |

Run `sh tests/check.sh` to exercise frame corruption, partial reads, timeout, reboot, wraparound, all command codes, simulated encoder faults and physical STOP during a display outage. Validate timing and electrical compatibility separately before wiring.

## Extended offline reliability check

From the repository root, run `sh arduino/Durin_R4/tests/check.sh --stress 20261224` with Python 3 and a C++17 compiler. Change the final integer for a different interruption sequence. Omitting the seed uses 20261224. The regular suite retains its 500-cycle check.

The extended run completes 10,000 uninterrupted open/close cycles in one process with synthetic endpoints, cumulative step counts and home checks. A separate 480 trials each start in a clean process so fault latches are never bypassed. Each event, selected door, direction and timing combination runs six times. Order, injection position and delay before releasing STOP or retrying are seeded. STOP is global. Timing is one tick after a step or on the next scheduled step in the host stub.

The trials cover disconnected, stale, weak, strong, missing, invalid, out-of-range and tracking samples, STOP alone and STOP with encoder loss. They check both simulated release calls, unchanged step counts, invalid references, unavailable angles, fault reporting or STOP priority, and refusal to reopen after restoring inputs. A failed trial prints the seed and case arguments. Repeat with the same seed and Python version to reproduce.

This tests host logic only. Simulated release calls cannot establish physical cutoff, actual timing, motor wear or safe operating limits.
