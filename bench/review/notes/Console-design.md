# Doors of Durin • Waveshare console review 01

Branch [feature/waveshare-4.3-console](https://github.com/DanMonroe/doors-of-durin/tree/feature/waveshare-4.3-console) starts from motor-safety-fixes at 27d03967f4f2ff71cba56687e85c29039cd2d857. Historical R3 review package. See the current R4 plan before wiring. Neither board needs to be connected.

## Try it on the Mac

Open simulator/Durin-console.html locally in a current Safari or Chrome. The upper 800 × 480 design scales with the window. Buttons below it stand in for the physical controls and test inputs. The screen itself has three local tabs. The blue arch, seven stars and twin trees reference Dan's closed-door video. The landscape is placeholder art.

1. Choose Open and watch each leaf travel independently. Choose Close during travel. Press STOP before the three seconds expire. No delayed move should occur. Open stays unavailable until Close finishes homing.
2. Move one slider. Only that side changes. These sliders set fictional percentages directly for review. Real potentiometers request finite relative jogs. The demo begins referenced for convenience. Actual startup must treat position as unknown.
3. During opening, disconnect the display. After 500 ms the illustration disappears. A reconnect reveals current travel. The independent controller can continue while the display is dark.
4. Inject a left timeout. Check Diagnostics and reset the demo. Reset has no hardware equivalent in this UI. Fault acknowledgement remains a separate decision.

Run node tests/console.cjs from the unzipped directory for deterministic logic checks with a simulated clock and minimal DOM. No libraries required. These tests exercise the UI model only.

## Proposed hardware boundary

Keep the Uno R3 and shield beneath the lower monitor. Keep the controls and indicators on the moving shelf wired to the Uno per Waveshare-wiring.svg. The old character LCD stays disabled. Retain physical STOP on D2 and preserve independent motor-power isolation. A broken normally open STOP lead can look inactive. A display timeout cannot detect a disconnected control harness at the Uno. Resolve independent cutoff access and cable supervision before motor commissioning.

Mount SKU 25948 flat on a structural carrier, with removable foam trim. Allow approximately 106.1 × 68 mm in plan before clearance. Measure the actual rear stack, cable bends, knob tops and lowest obstruction along the entire slide path. Trial a dummy with power disconnected. Keep a flexible service loop anchored at both ends away from slide hardware and motor leads. Leave STOP and the independent cutoff accessible during operation.

## Electrical review before connection

Section 06 shows a proposed continuously enabled, transmit-only 5 V driver with active-low receiver enable. It assumes a nonisolated link and compatible signal reference. Do not connect D1 directly to ESP GPIO. Verify the actual transceiver pinout, supply margin, polarity by signal function, onboard termination, bias, ground potentials and display power requirements. Confirm the Waveshare transmitter remains inactive through reset and startup before enabling the Uno driver. If this cannot be guaranteed, revise the interface before connecting. Keep power sources separate and prevent USB backfeed. Check the exact revision against the linked documentation.

## Firmware split and proposed wire format

Uno publishes read-only snapshots. A future ESP32 application validates them before updating local LVGL views. Never accept commands from this channel. Keep the existing motor loop and STOP priority independent. At 38,400 baud 8N1, a 24-byte record occupies 6.25 ms on the wire. Every 100 ms, queue one complete record only if sufficient UART buffer space is available. Otherwise drop it. No blocking waits, retries, debug text or serial writes in the STOP interrupt.

| Byte offsets | Proposed v1 field |
|---|---|
| 0–3 | D5 52 hex sync, version 1, total length 24 |
| 4–5 | Sequence, unsigned 16 bit, wraps |
| 6 | State 0 unknown, 1 idle, 2 opening, 3 closing, 4 delay, 5 jog, 6 stopped, 7 fault |
| 7 | Bits 0–5 left/right reference valid, left/right closed, STOP held, fault latched respectively |
| 8–11 | Left then right estimated angle, signed 16-bit tenths of a degree, −32768 unknown |
| 12–17 | A0, A1, A2 unsigned 16-bit ADC samples, 65535 unavailable |
| 18–19 | Fault code, 0 none, 1 unspecified, 2 left homing timeout if explicitly identified |
| 20–21 | Remaining close delay in ms, zero when inactive |
| 22–23 | CRC-16/CCITT-FALSE over bytes 0–21, polynomial 0x1021, initial 0xFFFF, no reflection or final XOR |

Use little-endian multibyte fields. Reject malformed records and duplicates, rescan for sync after corruption. After 500 ms without a fresh valid frame clear estimates, show offline and resynchronize on two consecutive valid sequences. Never infer motion from old data. Ignore USB boot traffic. Hide estimates after STOP, invalid reference or inconsistent switch state. Do not derive percentage from degrees until a travel scale is agreed. The browser demo does not encode or parse wire frames.

## Before hardware acceptance

- Confirm the two earlier position discrepancies have regression coverage and agreed recovery rules. Test calculated zero without a closed signal and an asserted closed switch at an open estimate.
- Verify real ESP32 board revision, power, receive mode, test frames, CRC failures, USB uploads, restart and sequence wrap on the bench with motor power isolated.
- Compare STOP response and step timing under serial saturation against the unchanged baseline. Check analog readings over the full shelf travel. Keep all production calibration gates unchanged. Physical testing and owner approval remain outstanding.

[Waveshare board documentation](https://www.waveshare.com/wiki/ESP32-S3-Touch-LCD-4.3) · [Electrical and mechanical drawings](https://files.waveshare.com/wiki/ESP32-S3-Touch-LCD-4.3/manual/ESP32-S3-Touch-LCD-4.3-Sch.pdf) · [Uno R3](https://docs.arduino.cc/hardware/uno-rev3/) · [Example driver](https://www.ti.com/product/SN75176B)
