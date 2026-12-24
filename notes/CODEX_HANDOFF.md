# Doors of Durin • local Codex handoff

24 December 2026 · Dan Monroe · `DanMonroe/doors-of-durin` · `feature/uno-r4-controller`

## Start here

Dan built two foam-clad motorized cabinet doors on a wooden frame. The doors conceal a workstation. Each carries a portrait monitor. The Arduino sits below the lower central display. Keep the original installation available for rollback.

Open the repository root in VS Code. On Dan's Mac it is `/Users/danmonroe/projects/doors-of-durin`. A new local session should read [AGENTS.md](../AGENTS.md), this file and the relevant module guides. The original conversation and photos may be unavailable. Dan installed GitHub CLI and signed in to the Codex extension. Verify Git authentication and PlatformIO availability locally.

```sh
git status -sb
git remote -v
git log -5 --oneline
gh auth status
git fetch origin
```

Check the branch and local edits before syncing. On a clean feature branch use `git pull --ff-only origin feature/uno-r4-controller`. If histories diverge, inspect both sides with Dan. Work locally first. Review staged changes with `git diff --cached`. After an authorized push compare `git rev-parse HEAD` with `git ls-remote origin refs/heads/feature/uno-r4-controller`.

## What exists

| Area | Baseline and limits |
|---|---|
| [R3 motor handoff](HANDOFF.md) | Original firmware under arduino/Doors_of_Durin. Preserve the original drawings and commissioning gates. |
| [UNO R4 WiFi](../arduino/Durin_R4/README.md) | R4.1 isolated encoder diagnostic, R4.2 simulated steppers, R4.3 home checks, R4.4 simulated feedback, R4.5 framed status protocol. Physical validation pending, including R4.1. |
| [Browser prototype](../bench/Durin-Light-Sound.html) | Reference for Tolkien styling, lighting and sound. Distinguish demo behavior from implemented hardware functions. |
| [R4.8 audio](../arduino/Durin_Audio/README.md) | e328354. Mega standalone preview, Serial1 listener and card preparation script. GRIND.MP3 and SETTLE.MP3 come from the demo. USB preview can simulate arrival. Idle alone cannot confirm arrival. |
| [R4.9 communications](../arduino/Durin_Link/README.md) | 9409d7a. PC relays dry R4 status to Mega and ESP32-S3 via USB. Demo mode substitutes for the R4. The panel reports text to the computer. No LCD or touch driver yet. |

R4.9 host checks included simulated motion, STOP, loss and reconnection, virtual serial ports and 120 demo frames. The R4 dry link, Mega targets and generic ESP32-S3 receiver compiled in the prior workspace. The panel release build used a separate tool directory with optional debuggers omitted. Rebuild locally. No hardware upload, powered motor test, physical audio, display or encoder validation was established.

## Next milestone • R4.9.1

Build a separate graphical target for Waveshare ESP32-S3-Touch-LCD-4.3, SKU 25948, 800 × 480. Confirm the actual board marking, revision, pin map, display initialization and touch library against the vendor example. Keep panel_usb as a diagnostic fallback. Preserve any factory demo before flashing.

1. Reuse [the receiver](../arduino/Durin_Link/src/link.h) and [protocol](../arduino/Durin_R4/src/console.h). Test rendering from recorded or synthetic states before involving hardware. No motion requests on this link.
2. Show both door angles independently in tenths of degrees. Treat 0xffff as unavailable. Animate only valid measurements in live mode. Clearly label simulations. On STOP freeze the artwork, mark it unverified in amber and show **Position unknown**. Clear numeric angles. Faults identify the door and cause. At 500 ms without fresh status show **Link lost**. Never infer a confirmed endpoint from idle.
3. Provide maintenance diagnostics for all four switches and both encoders. Current status frames lack individual switch bits. Plan a compatible protocol extension and tests before showing live switches. A finger press and a cam press look identical electrically. In an isolated motor-disabled diagnostic mode show raw and debounced states without changing home, calibration or motion.
4. Plan separate left/right opening and closing speed controls with ease-in and ease-out, audio level, mute and WLED presets. Keep unavailable actions disabled or clearly simulated. Settings need a validated return path and bounds. Leave physical STOP independent.
5. Verify normal motion, STOP mid-travel, bad frames, missing angles, faults, timeout and reconnect. Record builds and separate any actual panel observations from simulation.

## Hardware and wiring decisions

See [the order, component values and proposed connections](controller-upgrade.md) and [motor plan](motor-control-plan.md). Ordered parts still need inventory and inspection. Prior plans may list alternate boards. Current roles follow below.

- **Motion** — UNO R4 WiFi with existing Adafruit Motor Shield V2.3. Primary Wire A4/A5, left port 2 and right port 1. D2 active-high STOP with pulldown, A0 OPEN/CLOSE ladder, A1/A2 jog. Verify ADC thresholds and wiring. Closed switches left D12 and right D11. Proposed normally closed roller switches left D3 and right D4 for fully open. Keep both physical open limits alongside angle feedback. Verify broken-wire behavior and polarity before enabling.
- **Position** — Separate 3.3 V Wire1 Qwiic bus to PCA9548 #5626. Select one channel at a time for two Grove AS5600 #101020692 sensors, left 0 and right 1. This avoids shared sensor addresses and a possible motor bus ALLCALL conflict. DigiKey order includes extra #4210 and #4528 cables, two SS-01GL2-ED switches and passive parts. Extras were intentional.
- **Audio** — Confirm availability of Mega 2560. Existing Adafruit Music Maker #1788 needs revision and Mega SPI checks. Follow the audio guide. Use stereo line out to a verified Vizio analog AUX input. Leave amplified outputs unused. Audio stops on STOP, fault or link loss. Reconnection mid-move stays quiet. Add an explicit completion event before automatic settling.
- **Placement** — Controller may go near the sliding keyboard shelf. Final location, cover clearance and moving cable slack remain open. Several routes were estimated at 24 inches and audio at 18 inches. Measure actual paths. Dan has Cat5 and detachable connectors. Verify matching families, pinouts and signal quality. Final RS485 layout, transceivers, termination and power budget are undecided. Never connect differential lines directly to logic pins.
- **Power** — Existing rear mains switch and a separate supply-to-Arduino toggle. Toggle mounting remains open. Verify what each actually disconnects. Do not assume either removes all motor energy. Defer a permanent connector PCB until the wiring is validated.

## Mechanical work deferred

The bracket, sleeve and screw inside the 8 mm opening move with the door. The sleeve's set screw couples it to the motor shaft. Dan ordered magnets. Verify diametric magnetization and dimensions. Center a magnet on the door axis with a fixed sensor above it. A combined printed holder and rotating cam could trip a stationary open roller switch. Use the two accessible 4 mm bracket holes. The other two sit under the door. Look for `door_mount_bracket/bracket_sketch.jpg`.

Measure hole spacing, recess depth, screw head, pivot center, sensor gap, fastener clearance, switch travel and full swept clearance on both sides before CAD. Dan has digital calipers, Fusion 360 and a Prusa Mini. A loosened coupling can allow the motor and door to move separately. It does not isolate motor power. Hand movement invalidates assumptions based on steps. Use unpowered mechanical checks and separate sensor diagnostics. Do not disable tracking faults to permit disconnected motor tests.

## Lighting and optional experiences

- Existing WLED controller works independently. Purple interior monitor surrounds backlight the portrait screens. Each short interior symbol strip lights the square above its monitor. Left is the city monitor in Dan's photo. Keep these separate from exterior artwork.
- Exterior halves are approximately mirrored. Unequal arch lettering may explain differing counts. Verify each direction, pixel range and word boundary with a chase before assigning segments. Preserve existing presets and back up configuration before changes.
- R4.10 concept while closed — illuminate inscription groups in sync with a supplied recording of “Speak friend and enter.” No final mapping or speech file yet.
- R4.11 concept — after playback ends, briefly listen for “friend” or optionally “Mellon.” Avoid self-triggering. Start with lights only. Any future opening request must pass local R4 checks. Microphone and recognition hardware remain undecided.
- Optional wizard staff would carry a powered reader for the passive tag already in the door. Keep normal controls usable without the staff, voice, Wi-Fi or effects.

## Repeatable checks

From the repository root with C++17, Python 3, pyserial and PlatformIO available, run the checks relevant to each change. The ports test uses Unix pseudo-terminals. These commands do not flash hardware.

```sh
sh arduino/Durin_R4/tests/check.sh
sh arduino/Durin_Audio/tests/check.sh
sh arduino/Durin_Link/tests/check.sh
python3 arduino/Durin_Link/tests/ports.py
pio run -d arduino/Durin_R4 -e r4_encoder_bench -e r4_motion_dry -e r4_link_dry
pio run -d arduino/Durin_Audio -e mega_audio -e mega_listener -e mega_usb_listener
pio run -d arduino/Durin_Link -e panel_usb
```

Start physical work with the isolated R4.1 guide. Keep motor hardware disconnected and motion builds build-only. Record measured values, actual board revisions and remaining uncertainties here as they become known.
