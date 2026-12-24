# R4.9 • One-way USB communications bench

The computer copies R4.5 status frames to the Mega and ESP32-S3 over separate USB data cables. It prints their diagnostic output locally. Neither listener can request motion. No inter-board wiring, RS485 transceiver, Wi-Fi or WLED configuration is needed for this bench.

## Start without any boards

Use Python 3 with pyserial and a C++17 compiler. From this directory run the following.

```sh
python3 -m pip install pyserial
sh tests/check.sh
python3 tests/ports.py
```

The last test uses Unix pseudo-terminals on macOS or Linux. The first runs the actual dry motion loop with simulated inputs and tests the demo frames against the C++ receiver. Neither test opens physical ports.

## Build the optional firmware

Use the full repository checkout. These commands compile only.

```sh
pio run -d ../Durin_R4 -e r4_link_dry
pio run -d ../Durin_Audio -e mega_usb_listener
pio run -e panel_usb
```

| Target | Purpose |
|---|---|
| r4_link_dry | Binary USB output instead of debug text. Counter-only steppers. Real GPIO inputs. Same uncommissioned settings as r4_motion_dry. Keep build-only pending the [isolated R4 checks](../Durin_R4/README.md). |
| mega_usb_listener | Receives only binary status on USB. No keyboard commands. Prepare the [Music Maker and SD card](../Durin_Audio/README.md) and verify standalone playback first. |
| panel_usb | ESP32-S3 native USB CDC receiver using a generic development board profile. Reports state, degrees and fault codes back to the computer. No LCD drawing, touch driver or pin configuration for RS485. |

## First hardware rehearsal, after board identification

Leave the motor supply, motor shield and R4 disconnected. Verify the panel revision, USB connector and flash settings before uploading. Preserve any factory demo you need. Upload only the matching listener builds to the isolated Mega and ESP32-S3. Use low soundbar volume. Close all serial monitors. Identify each port by connecting one device at a time with `pio device list`. Substitute actual paths below.

```sh
python3 relay.py --demo --mega /dev/cu.MEGA --panel /dev/cu.PANEL
```

The computer plays a single sequence of status messages. Compare the lines prefixed with panel against the demo prompts. A prompt alone does not prove reception.

1. Idle is quiet. Opening starts grinding.
2. STOP silences grinding and reports unknown position.
3. Closing starts grinding again. A deliberate 1.2 second gap should trigger link loss after 500 ms and silence the Mega.
4. Closing reappears after reconnection. Audio stays silent until a new movement. Idle ends the exercise. No arrival cue is implied.

Missing angles appear as two dashes. Door codes 1 and 2 mean left and right. See [the protocol](../Durin_R4/src/console.h) for reason codes. The dry run supplies no measured angles. Check sound by ear. A disconnected USB port can terminate the relay. Correct the connection and restart it.

## Later three-board test

Once the R4 bench checks pass and its GPIO fixture is verified, the relay accepts `--r4 /dev/cu.R4` in place of `--demo`. Keep motor hardware disconnected. The R4 build publishes on transitions and every 100 ms when USB has room. It will not fake commissioning or replay scripted movements. Quit with Ctrl+C. Loss of telemetry never commands the R4 to stop. Use local STOP for motion.

The relay is a diagnostic aid. A stalled computer can delay data. The receiver timeout measures time since the last accepted frame. It is independent of the motor controls. Hardware timing, a dedicated wired link and a graphical display remain separate work.
