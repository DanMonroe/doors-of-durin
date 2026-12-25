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

### Integrated simulation

With Node.js 20, pyserial and Unix pseudo-terminals available, run `sh tests/check.sh --bench`. This includes the standard checks and then routes fragmented frames through the Python relay to the Mega audio policy and both panel receivers. The test checks byte delivery, the absence of return traffic, STOP, timeout, reconnection and fault handling.

After the dry loop, synthetic frames exercise angles, encoder readings and invalid or repeated messages. A Node.js check maps screen titles to offline WLED decisions using test preset numbers. No commands go to WLED, and playback checks use a simulated speaker.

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

## R4.9.1 graphical bench

Keep the default text receiver for troubleshooting. Build the separate graphical receiver from this directory with `pio run -e panel_graphics`. Neither target needs a board to compile. The first build downloads the pinned dependencies.

This build assumes [Waveshare ESP32-S3-Touch-LCD-4.3](https://www.waveshare.com/wiki/ESP32-S3-Touch-LCD-4.3), SKU 25948, 16 MB flash and octal PSRAM. The [Waveshare-authored profile](https://github.com/esp-arduino-libs/ESP32_Display_Panel/blob/v1.0.4/src/board/supported/waveshare/BOARD_WAVESHARE_ESP32_S3_TOUCH_LCD_4_3.h) supplies the ST7262 RGB timing and data pins, GT911 touch on SDA 8 / SCL 9 with interrupt 4, and CH422G reset and backlight sequencing. Confirm the exact revision, memory, USB port and pinout against the actual board and its factory example. Preserve the demo before any separately approved upload.

The screen labels the entire USB bench as simulation. Protocol v1 has no source marker. Only the four bottom tabs accept touch. No touch sends a command. Speed and Effects list disabled features. Diagnostics shows both angles and reserves four switch readings. The current dry build and relay demo provide no measured angles. Dashes mean unavailable. Amber leaves retain their last known geometry. Idle never establishes an endpoint.

To review the same drawing operations with approximate desktop fonts and synthetic angles, run the following from this directory. Open the SVG files in the printed temporary directory.

```sh
preview=$(mktemp -d)
c++ -std=c++17 tests/screen.cpp -o "$preview/screen"
"$preview/screen" "$preview"
echo "$preview"
```

## R4.9.2 desktop preview

From this directory on macOS, build and open the offline touchscreen replay.

```sh
python3 preview/build.py
open preview/Durin-Preview.html
```

The generated HTML is ignored by Git. Rebuild it after renderer changes. It needs no server, serial ports or installed Python packages. The builder uses C++17 to feed synthetic frames through the panel receiver and save all four tabs at 61 animation positions. The browser selects these snapshots with desktop fonts. This tests the interface without emulating LCD timing or the physical touch controller.

Try Open, then STOP. Reset demo clears the simulated latch. Drop link freezes the demo and shows link loss after 500 ms. Reconnect does not resume animation. Missing left angle uses a simulated jog frame. The firmware settings remain read-only. The desktop controls below are simulated. Optional browser checks use Playwright and installed Chrome via `python3 preview/test.py`.

## R4.9.3 isolated input test

In the desktop preview, choose **Reset demo**, **Diagnostics**, then **Start isolated input test**. Toggle any combination of the four simulated switch inputs. Each cell shows raw and debounced electrical levels. An amber mismatch lasts 600 ms in this demonstration only. No physical debounce interval or switch polarity has been selected. A finger and a cam can produce the same electrical signal.

The left and right encoder buttons independently remove or restore fixed synthetic 12-bit samples. Raw counts never establish door angles or home. Movement controls are disabled during this test. STOP, reset, leaving Diagnostics or dropping the link discards all overrides. Reconnecting does not re-enter the test.

### Optional diagnostic companion

The normal dry sender and Python relay demo still send only v1 status. The fixture in preview/frames.cpp generates an optional 16-byte companion. Only the graphical panel presents these samples. No GPIO sampling or return channel has been added.

| Bytes | Meaning |
|---|---|
| 0–3 | DR, version 2, kind 5 |
| 4–5 | Sequence of the immediately preceding accepted v1 status |
| 6–8 | Valid, raw HIGH and debounced HIGH masks. Bits 0–3 are left closed, left open, right closed and right open. Unused and invalid bits must be zero. |
| 9–10, 11–12 | Left and right encoder counts, 0–4095 or 0xffff unavailable |
| 13 | Reserved zero |
| 14–15 | Same CRC as v1 over bytes 0–13 |

All multi-byte values are big-endian. Each accepted status clears earlier samples. A companion cannot extend the 500 ms status timeout, confirm an endpoint or alter STOP or fault state. Legacy parsers skip the companion and resynchronize at the next status.

## R4.9.4 desktop settings

Rebuild the standalone preview with `python3 preview/build.py`. Choose Speed while idle. Select each door separately and adjust its opening speed, closing speed, ease-in and ease-out. The time estimates are for a full simulated sweep. Try 200% left opening speed and 50% right, then select Doors and Open. The faster leaf finishes independently. The simulation uses 61 positions per leaf and smooth velocity ramps. These values have no physical calibration.

Effects has a silent output meter, volume, mute, a simulated WLED color strip and brightness. The meter follows simulated movement. STOP and fault silence it and select Pause or Warning. Link loss blanks the strip and silences the meter. Reconnection cannot restart movement. No audio files play and no device commands are sent.

Reset demo clears motion and faults but keeps settings. Reset speeds restores both motion profiles. Reloading the page resets all session settings. The desktop overlays do not change the panel firmware.

## R4.9.5 desktop workshop

Run `python3 preview/build.py` and open `preview/Durin-Preview.html`. Click **Show maintenance** below the simulated panel for fault injection, session history, calibration and voice exercises. Diagnostics also opens maintenance. Hiding it ends isolated testing, discards unfinished reviews and clears voice input. STOP remains available in the command row. Follow the [commissioning worksheet](../../notes/offline-commissioning.md). Maintenance keeps the last 20 transitions and review events in memory. Complete demo cycles require an uninterrupted full open and return. The silent meter stays off after mute or zero volume until a new move.

Run `node preview/workshop.test.cjs` with Chrome and Node Playwright installed. An optional PLAYWRIGHT_PATH can point to an existing Playwright package. This check complements the Python browser suite. The workshop has no microphone, serial, audio playback or persistent calibration access.

## R4.9.6 reliability exercises

Rebuild the preview and choose **Show maintenance**. All readings and faults are synthetic. The browser exercises show outcomes. The separate R4 host tests run the dry controller logic.

1. Choose Open. Once the left angle changes, choose **Trip left open limit**. The left sample freezes and the right door can finish. Close both and check that only the right cycle count increased. The demo blocks another Open until Reset demo clears the injected limit.
2. Reset, start travel and select **Right tracking fault**, **Lose both encoders** or **Simulate restart**. The controller reports the first failed encoder, so the dual loss screen identifies the left one. A restart shows unknown position. Reconnect does not clear these exercises.
3. Choose **Download diagnostic report** before resetting. The local JSON contains simulation status, per-door cycles, current and last demo angles in degrees, calibration status, recovery guidance and the last 20 events with UTC timestamps. Unknown current angles are null. Only the isolated input test supplies switch pairs (raw / settled) and encoder presence. No replies or recordings are included.
4. Reset demo returns to the starting fixture. Reload clears session history. Neither action establishes a real reference. Physical fault recovery still requires investigation and the separate commissioning process.

Run `sh ../Durin_R4/tests/check.sh` from this directory for 500 simulated round trips with step and endpoint checks, stalls in either direction, early left open limit, simultaneous and intermittent sensor loss and a cold process restart carrying only mid-travel sensor samples. It does not model electrical power transients or physical endurance.

## Interior lighting study

After rebuilding with `python3 preview/build.py`, expand **Khazad-dûm · Interior lighting** below the preview controls. [City notes](../../notes/interior-city.md) describe the five scenes, independent levels, optional visual cues and open controller decisions. Edit `preview/city.html` and rebuild. The study runs locally without WLED, serial or servo access.

### Living City

After rebuilding, choose Start preview in Khazad-dûm and expand Activities and frequency. See the [mode guide](../../notes/interior-city.md#living-city-activities). Run `node preview/activities.test.cjs` for deterministic scheduler checks and `node preview/workshop.test.cjs` for browser integration.

## R4.9.7 offline startup checks

Rebuild the preview and select **Show maintenance**. Startup checks and readiness displays the last local check time alongside live simulated conditions. At page load the browser checks the stored frame references and SVG boundaries for 2,740 display frames, plus the presence of the Open, Close, STOP, Reset and link button handlers. These checks do not exercise the controls or contact a board. If the checks fail, rebuild with `python3 preview/build.py` and reload.

**Recheck preview** repeats the local checks without starting travel or clearing a stop or fault. Try STOP, recheck, and inspect Available commands. Use Reset demo, select Diagnostics and start the isolated input test to compare the two encoder samples. The downloadable report includes the checks and readiness rows. Hardware calibration, physical switch behavior, audio and touchscreen operation remain unverified.

## Desktop settings backup and restore

Rebuild with `python3 preview/build.py`. Open the preview and choose **Show maintenance** → **Settings backup and restore**.

1. **Save settings** downloads the current preferences to `durin-preview-v1.json`. Save before resetting or reloading if you want to keep your changes.
2. While the demo is idle and connected, choose **Load settings** and select the saved file. Review the proposed values, then choose **Apply settings** or **Cancel**.
3. **Preview defaults** uses the same review step. It proposes both doors at 100% opening and closing with 0.6 s ramps, volume 60% unmuted and Moonlight at 80% brightness. These are simulation defaults only.
4. Starting travel, entering diagnostics input testing or a calibration rehearsal, a fault, STOP, Sleep, link loss, Reset demo or closing the settings panel cancels pending changes. Reset demo retains applied preferences. Reloading the page starts a fresh session.

The initial format is `durin-preview` version 1, limited to 8 KiB. It accepts only left and right opening and closing rates (25–200% in increments of 5), ease-in and ease-out (0–3 s in tenths), integer volume and brightness percentages, boolean mute and a known scene name. Unsupported versions and invalid or unexpected fields are rejected before application. Calibration, travel limits, motion state, commands, credentials, device addresses and city settings are excluded. No board or WLED traffic is generated.

## Exterior lighting preview

Rebuild with `python3 preview/build.py`, refresh the HTML and expand **Exterior lighting · West-gate**. Choose Play reveal or drag Sequence to review the four silent cues. The nine-second timeline, colors and brightness are illustrative. The arch sweeps from left to right across the original SVG lettering. Cue labels do not identify translations, exact word positions, physical pixels or recorded speech timing.

After the reveal, use the separate Open control. The two halves narrow and fade independently with the synthetic door samples. Close reverses that effect. The preview uses normalized progress, not measured hinge angles. STOP, a fault, invalid position, lost link, Sleep, hiding the tab or collapsing the section clears the reveal. Reopen and deliberately replay it. Lights off only affects this exterior study. No settings are sent to WLED. Colors and levels are session-only and separate from the Effects strip and settings backup.

The builder extracts only path data from the original gate SVG under gates-fiverr. Review group boundaries if replacing the artwork. Run `node preview/exterior.test.cjs` with the same Chrome and Playwright setup as the workshop suite.

## Offline exterior LED map

Run `python3 preview/build.py`, refresh Durin-Preview.html and expand **Exterior LED map · offline**. The map uses the original front-facing artwork. It does not contact WLED, open serial ports or change the installation.

1. Tap a location, choose the artwork zone and optionally describe it. For example, label each star separately or identify a particular branch. The dotted line is the artwork center. Side labels are visual hints only.
2. Leave both LED fields blank for an amber draft. Choose **Add marker**. Marker numbers identify list entries and can change after deletion. They are independent of LED addresses.
3. Later, back up the current WLED configuration and presets, including the existing randomized blue effect. Verify the controller, numbering, physical direction and word boundaries independently before recording them. Do not infer the other door by symmetry.
4. Use the same controller name for every run on that device. Enter its zero-based global pixel index as First LED. Leave Last LED blank for one pixel. Both ends count, so 8 → 0 describes nine pixels in descending order. Use separate markers for discontinuous runs. Green markers have recorded addresses, which the tool cannot physically verify.
5. Select a pin or list row to edit it. Tap empty artwork to move the selection, then choose **Update marker**. **New marker** clears the form. **Undo** reverses up to 20 list changes, including imports.
6. **Save map** downloads the recorded list as durin-exterior-map.json. Unsaved form edits are excluded. **Load map** validates the entire file before replacing the list. Save before closing the tab. This draft format is separate from settings backups, WLED presets and the lighting reveal. There is no live pixel chase yet.

Use **Show pins and chase by artwork zone** to isolate one area. Finish recording an edit before switching zones because hiding the selected marker clears its form. Pin numbers stay the same. Changing zones stops playback and resets the chase to the first matching marker. **All zones** restores the full view. Validation, totals, gaps, session recovery and downloads always include the whole map.

The summary above the marker list groups controller names regardless of capitalization. Each row counts assigned LEDs, shows how many recorded markers have addresses and lists gaps between runs. Markers without a controller appear separately. A fully assigned marker list can still have gaps. Strip lengths and physical coverage remain unknown.

When browser session storage is available, refreshing the same tab restores recorded markers automatically. Adding, updating, removing, undoing or loading a map updates this draft. Removing the last marker clears it. Form edits, undo history, the photo and chase playback are excluded. If the editor reports a storage problem, use **Save map** before refreshing.

Use `node preview/led-map.test.cjs` with the workshop Chrome setup to exercise draft markers, range validation, editing, file round trips and offline isolation.

### Single LED observation

This offline worksheet records results from a separate physical test. It cannot turn a pixel on or adjust WLED. Back up the controller configuration and presets before planning live tests.

1. Tap the photo or select a single-address marker. Choose the main lit area under **Artwork zone**. Fill in the controller and First LED. Leave Last LED blank for a new single address. An existing range must be split into nonoverlapping markers before recording individual observations.
2. Expand **Single LED observation**. Enter the brightness percentage used in the test and check any other zones that lit up. For example, select **Tree · branches** above and check **Pillar** here. Leave brightness and additional zones blank for untested LEDs.
3. Choose **Add marker** or **Update marker**. The same address appears under both zone filters and counts once. The summary counts LEDs observed lighting both trees and pillars. Zero shared observations does not establish independence at other brightness levels or untested addresses.
4. Use **Save map** to keep the results. Maps with observations use version 2. Older maps remain readable. Each marker holds one observation. To remove it, select the marker, clear the observation fields and update the marker.

### LED effect designer

Expand **LED effect designer** in the exterior map. Press **Play** for a 12-second silver-blue sequence. Drag **Preview** to inspect any moment. Pick a track to adjust its RGB color, brightness, start and duration. The five tracks are Inscription, Trees, Columns, Arch and Emblems. Both trees share one track, including the branches that wrap around the columns. Both columns and their baseline share another. To compare them, set Trees to green, leave Columns blue and drag Preview to 10 seconds. They work without any mapped markers.

Choose **Separate stars and symbols** to copy the Emblems settings into individual tracks for the crown, central star, anvil and hammer, lower symbol and seven stars numbered left to right. Star 4 sits directly above the crown. Scroll the track list to reach all 15 controls. Save a copy before splitting if you want to return to grouped editing. New effects save as version 3. Loading version 1 or 2 copies the former combined track into Trees, Columns and Arch and preserves the emblem layout.

Fade, Rise and the two sweeps hold their final level. Breathe peaks halfway through its duration and goes dark at the end. **Rewind** returns to zero. **Silver-blue palette** restores only the colors. The photo controls mix the underlying artwork and the local photo. Any light recorded in the photo stays visible.

Use **Save effect** before refreshing. **Load effect** replaces all tracks from a valid durin-effect.json and waits for Play. Effects are separate from map files and WLED presets. Closing the designer, hiding the tab or entering Sleep rewinds the preview. There is no hardware output. Run `node preview/designer.test.cjs` with the same Chrome setup as the map tests.

### Offline chase

Expand **Review map · offline chase** under the drawing. Use **All markers** to check placement before you know the addresses. Select a controller to step through its assigned LED numbers in marker order. A range recorded as 8 through 0 plays backward. The cyan ring stays on the section while the number changes.

Use **Previous** and **Next** for individual steps or choose a speed and press **Play once**. Playback stops at the end. Sleep, hiding the tab or closing the review pauses it. Editing the map resets the run. Nothing is sent to WLED.

Gap checks cover only the numbers between recorded ranges on the selected controller. The preview cannot infer missing LEDs at either end of a strip or verify physical positions.

### Local door photo overlay

The optional ignored file `preview/door-reference.local.jpg` is a 1920 × 1080 frame at about four seconds from Dan's current installation video. Keep it beside the generated HTML and rebuild after adding it. The CSS perspective transform is specific to that framing. A different camera position needs new alignment. Without this file the editor uses the original artwork alone.

Photo, Blend and Artwork select 0%, 45% and 100% artwork opacity. Drag the slider for intermediate views. Pins use the same drawing coordinates throughout. The photo and blend level are excluded from saved JSON. This is a visual guide only. Verify physical LED positions independently.
