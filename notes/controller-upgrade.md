# Doors of Durin | Controller upgrade handoff

**22 December 2026 · Hardware ordered, integration pending.** Read the [motor handoff](HANDOFF.md) and [commissioning plan](motor-control-plan.md) before changing motion code. Those documents describe the R3 baseline. This document records the proposed R4 system. The existing sketch, calibration and schematic have not been converted. Keep the working installation available for rollback.

## Orders and inventory

DigiKey ordered. The reviewed cart contained 67 units across 13 lines, $81.06 in merchandise. Extra cables were intentional. These quantities include bench spares.

| DigiKey number | Qty | Item |
|---|---:|---|
| 1050-ABX00087-ND | 1 | Arduino UNO R4 WiFi |
| 1597-101020692-ND | 2 | Seeed Grove AS5600, 101020692 |
| 1528-5626-ND | 1 | PCA9548 I²C multiplexer |
| 1528-4210-ND | 3 | 100 mm Qwiic cable |
| 1528-4528-ND | 6 | 100 mm Qwiic to Grove adapter |
| Z4550-ND | 2 | SS-01GL2-ED roller switches for open ends |
| CF14JT10K0CT-ND | 10 | 10 kΩ |
| CF14JT4K70CT-ND | 10 | 4.7 kΩ |
| CF14JT1K00CT-ND | 10 | 1 kΩ |
| BC1101CT-ND | 10 | 100 nF 50 V ceramic |
| P14413-ND | 5 | 100 µF 25 V electrolytic |
| P14441-ND | 2 | 470 µF 35 V electrolytic |
| P124233-ND | 5 | 10 µF 50 V electrolytic, replaces obsolete P11250-ND |

Ordered separately through OpenELAB per owner. [Waveshare ESP32-S3-Touch-LCD-4.3](https://www.waveshare.com/esp32-s3-touch-lcd-4.3.htm?sku=25948), SKU 25948, 800 × 480. Verify marking on arrival.

Reuse the Motor Shield V2.3, steppers, closed switches, WLED controller, Music Maker #1788, Vizio soundbar, Cat5 and matching JST SM pairs. Check bin for Mega 2560 or spare METRO 328, stacking headers, #2077 proto shields, #1609 proto board, M3 heat-set inserts and 5 V supply. Purchase history alone does not establish availability or spare power capacity.

## Proposed connections

| Path | Design and verification |
|---|---|
| R4 to motor shield | Primary Wire bus, A4/A5. Preserve left port 2 and right port 1. Check stacking and connector clearance. |
| R4 to encoders | 3.3 V Qwiic Wire1 to #5626 input via #4210. Channel 0 left and 1 right via #4528. Select one at a time. Keep separate from motor bus to avoid possible 0x70 ALLCALL overlap. |
| Physical controls | Preserve D2 active-high STOP with pulldown, A0 OPEN/CLOSE ladder, A1/A2 jog. Check ADC thresholds and GPIO current before reuse of D8/D9 indicators. |
| Endpoints | Keep closed inputs D12 left, D11 right. Add normally closed open switches to ground on D3 left, D4 right. Existing optional open inputs default disabled. Verify polarity and broken-wire response on bench. |
| Console | Proposed wired RS485 status from R4 Serial1 to display. Start with one-way telemetry. Select transceiver, termination, grounding and return path for settings before routing PCB. Physical controls remain wired to R4. |
| Audio | Separate Mega or METRO with [Music Maker](https://www.adafruit.com/product/1788). Check 2022 shield SPI jumpers before using Mega. Line out to Vizio AUX. Leave speaker terminals unused. Define command link alongside display interface. |
| Effects | Display recalls presets on existing WLED via Wi-Fi. Future staff carries active reader for passive door tag. Start with lighting only. Door operation must remain independent of effects and network. |

STOP takes priority. Freeze the last display estimate in amber and mark position unverified until reference is recovered. Silence grinding on STOP, fault and reversal delay. Play settling effects only at confirmed completion. Never let a stale effect command restart motion.

## Mechanical work and power

- Both encoder routes and tentative controller route are about 24 inches each. Aim for 30–36 inches total per encoder including pigtails. Pair SDA and SCL each with its own ground return. Keep motor wiring separate. Use four matched 4-pin JST SM pairs for two removable extensions. Label both ends and verify continuity before powering.
- Allow up to 48 inches for the detachable console. Location and height remain open. Use flexible cable for moving sections. AUX route is 18 inches, so a 3-foot stereo TRS lead should suffice.
- Check [Seeed modules](https://www.seeedstudio.com/Grove-12-bit-Magnetic-Rotary-Position-Sensor-AS5600-p-4192.html) for magnets on arrival. Reference candidate: two [K&J D42DIA](https://www.kjmagnetics.com/d42dia-neodymium-diametric-disc-magnet) diametric discs, 6.35 × 3.175 mm, plus optional spares. Magnets ordered. Confirm the delivered SKU, dimensions and quantity. See the [bench checkpoint](../bench/README.md) for measured model geometry.
- Measure each rotating center, hole depth, runout, clearance above fasteners and full swept envelope. Model a captive rotating magnet carrier and adjustable stationary sensor bracket in Fusion 360 for Prusa MINI. Verify field and angle across travel with nearby metal and energized motors before accepting fit. Mount switches independently.
- Rear mains switch and front DC toggle exist. Confirm supply labels, loads, toggle DC rating and which circuits remain powered including USB. Resolve fusing, regulation and independent motor cutoff before powered door trials. Firmware STOP and limit inputs alone cannot ensure mechanical safety.

## Development sequence

1. Reproduce R3 tests. Add regressions for calculated zero without closed switch and unexpected closed input at nonzero idle. Resolve reference loss and post-STOP jog behavior before motion.
2. Add a separate R4 build. Audit AVR-specific Wire timeout flags, bound bus failures, verify STOP latency and test without attached doors. Never assume the R3 binary or timeout implementation transfers.
3. Log both raw angles, field status, wraparound and disconnected sensors. Test full-length harnesses under motor noise. Calibrate each side separately. Define a latched fault response for unexpected limits, stale feedback and disagreement. No guessed travel angles.
4. Bench-test the themed display, audio and WLED separately. Simulate link loss, reset, missing SD card and failed Wi-Fi. Verify local controls and no automatic restart.
5. Follow the motor commissioning checklist. Record measurements and results before enabling automatic travel.
6. After verification, prototype on a spare shield, then design KiCad interface and optional console PCBs with labeled locking connectors, strain relief, test points and removable modules. Check dimensions in Fusion, run ERC/DRC and order prototypes before permanent installation.
