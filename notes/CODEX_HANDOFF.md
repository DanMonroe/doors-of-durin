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

## Electronics field guide · 25 December

The [workbook companion](../bench/field-guide.html) and [six-page PDF](../bench/Durin-Field-Guide.pdf) include component sketches, endpoint and signal diagrams, seven cable tag pairs, a three-output DC load worksheet and symptom lookup. See the [field guide notes](../bench/README.md#electronics-field-guide). Power plans have separate local storage and JSON backups. No ratings were inferred for the installed supply. The diagrams apply only to isolated benches. Permanent wiring, mains, motor power and live tests remain on hold.

Chrome passed electronics.test.cjs and field-guide.test.cjs after print spacing, sensor rendering and test label matching corrections. Checked mobile width, all six print pages, missing ratings, voltage conflicts, separate outputs, overloads and backup recovery. All test inputs were synthetic. No hardware accessed.

## Installed supply inventory · 25 December

Dan recalls a silver metal enclosure with screw terminals and ruled out the purchased Adafruit #658 as the installed system supply. Manufacturer, ratings, loads and spare capacity remain unknown. The [workbook](../bench/electronics.html) records label text and photo references and exports a separate text worksheet. Chrome verified inventory export, reload, legacy import preserving inventory, version 2 restore, mobile layout and four print pages after a duplicate photo ID was corrected. No hardware contact.

## Interactive assembly workbook · 25 December

[Open the offline workbook](../bench/electronics.html) or read the [usage notes](../bench/README.md#interactive-assembly-workbook). Review and physical checklists are independent. Entries are self-reported and never authorize wiring, power or uploads. Chrome passed `node bench/electronics.test.cjs` for counts, route highlighting, local recovery, valid and invalid imports, blocked storage, narrow layout, offline isolation and four-page printing. No hardware checked.

## Illustrated electronics bench guide

[Printable build instructions](../bench/Durin-Electronics.pdf) and [HTML source](../bench/electronics.html) cover inventory, short Wire1 routing, loose magnet checks and later independent Mega and Waveshare benches. Chrome print and mobile layout checked. Confirm actual Vlogic switch, pull-ups, adapters, shield SPI revision and display SKU before electrical work. Keep permanent power, motor and WLED wiring on hold. No upload or physical tests.

## Offline LED effect designer · 25 December

The [designer](../arduino/Durin_Link/README.md#led-effect-designer) uses the existing photo stack and three SVG groups with overlapping timings, silver-blue defaults and independent RGB controls. SVG clip paths separate the trees, columns and arch into independent tracks. These masks depend on the existing artwork coordinates. Optional symbol splitting expands five tracks to 15. Chrome verified contrasting tree and column colors on the photo, version 3 round trips and both older file imports. Save effects separately before refresh. Chrome verified the color overlay, file round trip, invalid file rejection, Sleep and narrow layout. The physical LED layout and color response remain unknown. No WLED connection.

## Single LED observations

The [offline worksheet](../arduino/Durin_Link/README.md#single-led-observation) records brightness and additional zones per single-address marker. Chrome verified range rejection, brightness validation, secondary zone filtering, undo and version 2 map round trips. No actual LED observations, WLED changes or hardware testing. Tree and column independence remains unknown.

## LED zone filtering

The offline editor filters pins, list rows and chase steps by artwork zone. Controller summaries, overlap checks and saved maps retain every zone. Chrome verified original marker numbering, empty zones and returning to all zones. No live controller access.

## Controller mapping progress

The offline map now summarizes each controller above the marker list. Chrome verified descending counts, shared numbering across separate devices, case-insensitive grouping, pending markers and internal gaps after import. The summary and chase share gap calculations. No physical endpoints or wiring verified.

## Map recovery

Recorded markers survive a same-tab refresh using session storage. Save JSON before closing. Chrome verified restoration, invalid draft rejection, clearing on undo and manual saving availability after a storage failure. Playback stays inactive. No hardware access.

## Offline chase

The [map review](../arduino/Durin_Link/README.md#offline-chase) runs on demand in the browser. Chrome map tests passed for unassigned marker stepping, descending addresses, internal gaps, single playback and Sleep without automatic resume. Exterior tests passed. Physical strip endpoints, individual positions and controller assignments remain unverified. No WLED connection.

## Local photo overlay

The [LED map overlay](../arduino/Durin_Link/README.md#local-door-photo-overlay) uses an ignored local still from the four-second mark. Alignment is approximate. Chrome verified the opacity presets, slider, fixed artwork pin coordinates and fallback without the still. No physical mapping or WLED access.

## Offline exterior LED mapping

Dan confirmed the current WLED effect is randomized blue lighting. Preserve it and back up configuration and presets before live work. The [map editor](../arduino/Durin_Link/README.md#offline-exterior-led-map) uses the original artwork with no preassigned pixels. JSON drafts are local and independent of controller settings. Chrome passed mapping, exterior and workshop checks. Physical addresses, direction, word boundaries and live identification remain pending. No controller access.

## Exterior lighting study

[West-gate preview](../arduino/Durin_Link/README.md#exterior-lighting-preview) reuses the repository gate SVG. Silent illustrative sweep and independent opening fades only. Physical word groups, segment directions, recorded cue timing and live brightness remain unknown. No WLED commands or audio. Chrome visual review found an initially dark SVG, fixed with explicit paint attributes and verified at full reveal. Exterior and workshop browser tests passed. City development remains paused.

## Desktop preferences

Commissioning documents pushed at 4421283. [Settings backup and restore](../arduino/Durin_Link/README.md#desktop-settings-backup-and-restore) is under Show maintenance. Preview JSON v1 only. Chrome workshop tests passed for independent profiles, defaults, download and restore, six invalid inputs and interruption by motion, Sleep and link loss. No hardware calibration, device communication or city changes. Hardware verification remains pending.

## First hardware session preparation

At ed1467b, the R4 host suite including seed 20261224 passed again (10,000 cycles plus 480 interruptions). PlatformIO compiled r4_encoder_bench. Use the [isolated encoder worksheet](first-encoder-session.md) to inventory loose parts before any separate wiring or upload decision. No devices accessed, no upload or physical checks. City work remains on hold.

## Extended R4 reliability checks

[Host stress suite](../arduino/Durin_R4/README.md#extended-offline-reliability-check) passed with seeds 20261224 and 42. Each final run completed 10,000 uninterrupted round trips (400,000 left and 500,000 right simulated steps) plus 480 independent interruption trials, half on a scheduled step. Both runs also passed the regular R4 suite. No firmware, calibration or hardware changes. Powered behavior remains unverified.

## R4.9.7 desktop readiness

City development is on hold at f58c0a6. [Offline startup checks](../arduino/Durin_Link/README.md#r497-offline-startup-checks) inspect packaged frames and control handlers. Show maintenance for live demo blockers, command availability and hardware status. Reports include readiness. Chrome initially caught an incorrect split SVG boundary check. The corrected workshop suite passed including missing-frame lockout, STOP retention and individual encoder samples. Link, integrated bench and virtual ports passed. No firmware change, upload or hardware validation.

## Living City preview

Individual building levels are available below the city artwork. Version 2 scene files include five window multipliers. Version 1 imports default them to 100%. Node scheduler and Chrome workshop tests passed including isolation, reset and version 2 round trip. No device mapping.

After f8809ae, the [activity scheduler](interior-city.md#living-city-activities) adds five activity modes alongside master Sleep. The ore lift is opt-in. Chrome checked the Play ore delivery once shortcut below the illustration on narrow and desktop layouts and confirmed that the recurring setting stays off. The Node clock test passed for timing, frequencies, ordered Showcase and exclusions. Chrome passed the workshop suite with lift-to-hammer sequencing, Quiet Office interruption, Night, Festival, Showcase, Sleep and door isolation. Offline only, with no firmware or controller assignments.

## No unattended operation

Dan will turn off master power when away. No presence sensing is planned. Sleep is a separate at-home browser control. Chrome verified that Wake leaves city effects off and preserves STOP and fault latches. See [city notes](interior-city.md#no-unattended-operation). No automatic start on return, power recovery or reconnect. This has not been implemented or verified on hardware. The browser city starts off and requires Start preview after hiding or collapsing it.

## City daylight and local scene files

The offline city now has a scrubber and optional accelerated day. Chrome workshop tests passed for midnight rollover, pause, manual override, local JSON save and restore, and rejection of an invalid level without partially applying the file. The [city notes](interior-city.md) include an inventory table for Dan’s existing lights. No controller assignments or new hardware decisions.

## Interior lighting resumed

Dan approved offline LED work after R4.9.6. The [city study](interior-city.md) records the existing servo waterfall, lighting ideas, optional mirror and lift, and controller questions. Rebuild the preview and expand Khazad-dûm. The study has no live connection and leaves the existing WLED presets and door firmware untouched. Chrome passed the workshop suite including sunlight suppression during alignment, optional lift visibility, custom levels, blackout, door isolation and narrow layout. Earlier LED holds below are historical.

## R4.9.6 offline reliability

24 December 2026 · [Exercises and JSON report](../arduino/Durin_Link/README.md#r496-reliability-exercises). Rebuild the desktop preview and open Show maintenance. Host R3, R4, Mega audio, Link, integrated bench and virtual ports passed. The dry feedback suite completed 500 full cycles and checked opening and closing stalls, early left open limit with an independent peer, simultaneous and intermittent encoder loss, and cold restart from mid-travel samples. No automatic restart or OPEN without reference was observed in the cold test.

Chrome initially exposed malformed incident frame keys. Fixed the generator and added SVG validation. Node Playwright then passed including per-door counts, restart, tracking and dual-loss displays, reconnect lockout and downloaded JSON contents. No firmware, hardware or LED changes. Physical commissioning and electrical power-loss behavior remain unverified.

## Compact browser layout

After 9a9ee42, the desktop preview moves the command row above the panel in windows up to 660 CSS pixels tall. Chrome workshop tests verified the simulated STOP button on load and after scrolling through maintenance at 320×568, 844×390, 1024×600 and 800×480. This does not test the physical panel or emergency cutoff.

## R4.9.5 desktop workshop

24 December 2026 · [Offline worksheet](offline-commissioning.md) and desktop rehearsal only. The desktop preview starts with maintenance collapsed. Show maintenance or Diagnostics opens the tools. Chrome verified that hiding them ends active exercises and clears pending voice input. Maintenance records session events and complete demo cycles. Calibration samples are fictional. Typed voice recognition has no device access or motion output. The three-step guide highlights the next action and explains locked input. Chrome verified focus after Prompt finished, Enter submission and clearing a pending reply on fault. Mute and zero volume suppress the rest of the current demo move. LED work remains on hold.

Host R3, R4, audio, Link, integrated bench and virtual ports passed, including simultaneous STOP and left encoder loss, fault recovery checks and interrupted audio. Chrome workshop checks use Node Playwright after rebuilding the preview. No firmware changes, hardware tests or physical settings.

## Integrated offline bench

24 December 2026 · R3, R4, Mega audio, Link and virtual port checks passed. With PlatformIO's Python environment on PATH and Node.js 20, the integrated run relayed 25 frames across three virtual ports with all 15 split positions and no return traffic. It checked graphical status, simulated audio and offline WLED decisions. All eight targets compiled with a signedness warning in the Adafruit VS1053 library. Rebuilt the preview and checked opening, STOP, reset, dropout and reconnect in Chrome via JavaScript Playwright. Python Playwright was unavailable for the full browser suite. No uploads or physical validation.

## R4.9.4 • desktop settings simulation

24 December 2026 · [Speed and Effects](../arduino/Durin_Link/README.md#r494-desktop-settings) are browser-only overlays. The offline preview combines the two halves of synthetic C++ frames to show independent per-door profiles. Chrome tests passed for separate arrivals, speed and ramp settings, silent volume and mute, preset brightness, STOP, fault and link loss. Firmware settings remain disabled. No hardware values, settings transport, audio playback or WLED requests were introduced.

## R4.9.3 • simulated switch and encoder diagnostics

24 December 2026 · [Isolated input test and wire format](../arduino/Durin_Link/README.md#r493-isolated-input-test). Rebuild the preview below. From idle select Diagnostics then Start isolated input test. Four independent raw and debounced level pairs and two uncalibrated counts use synthetic data only. The graphical receiver accepts an optional same-sequence companion to v1. The dry sender and USB demo still have no physical switch or encoder data. No wiring, polarity, debounce, motion or calibration changes.

Host protocol and Chrome tests passed for pairing, legacy recovery, invalid or absent samples, manual toggles, individual sensor loss, STOP, timeout and reconnect. Both panel targets compiled. Physical behavior remains unverified.

## R4.9.2 • offline desktop preview

Run `python3 arduino/Durin_Link/preview/build.py` and open the generated Durin-Preview.html in that folder. The [desktop replay](../arduino/Durin_Link/README.md#r492-desktop-preview) uses synthetic frames rendered by the actual C++ screen code. Chrome navigation, motion, STOP, missing angle, fault, dropout and reconnect checks passed, along with the Link suite and virtual ports. No firmware change or hardware test in this step.

## R4.9.1 • graphical USB bench

24 December 2026 · Local build and simulation only. The [graphical target and preview instructions](../arduino/Durin_Link/README.md#r491-graphical-bench) use the Waveshare 4.3 profile with Arduino-ESP32 3.3.3. Both environments share the pinned platform because the previous 4.0 framework lacks panel APIs and switching versions displaced cached packages. Keep panel_usb as the default text fallback. The 800 × 480 canvas requires 768,000 bytes of runtime PSRAM beyond the static build report.

Host R3, R4, audio, link and virtual ports checks passed. The Link suite now exercises the graphical renderer, navigation, missing data, STOP freeze, invalid and duplicate frames, faults, timeout and reconnect. Desktop SVG previews use approximate fonts. USB v1 cannot distinguish demo from dry input, so the screen always labels simulation. Use the host fixture for angle previews. Neither the dry sender nor the relay demo supplies angles.

Next, verify the physical model, revision, memory, pin map and factory example and preserve the factory demo before separately authorized hardware work. No upload, display, touch alignment, physical latency, audio, encoder or motion validation. Switch telemetry and settings remain unavailable.

## R4.9.1 design and verification checklist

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
sh arduino/Durin_Link/tests/check.sh --bench
python3 arduino/Durin_Link/tests/ports.py
pio run -d arduino/Durin_R4 -e r4_encoder_bench -e r4_motion_dry -e r4_link_dry
pio run -d arduino/Durin_Audio -e mega_audio -e mega_listener -e mega_usb_listener
pio run -d arduino/Durin_Link -e panel_usb -e panel_graphics
```

Start physical work with the isolated R4.1 guide. Keep motor hardware disconnected and motion builds build-only. Record measured values, actual board revisions and remaining uncertainties here as they become known.
