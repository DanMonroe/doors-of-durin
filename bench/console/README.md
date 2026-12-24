# R4.6 · Editable Waveshare concept

From the repository's bench directory run the following with Python 3.

```sh
python3 console/build.py
open Durin-R4-Console.html
```

On other systems, open the generated HTML in a browser. It runs offline. The optional browser check uses Playwright with Chromium installed. Run `python3 console/test.py` from the same directory.

Edit panel.html and rebuild. The theme object holds the page names, motto, demo speeds and timeout. Keep page names consistent with section IDs. The builder reuses SVG artwork and existing sound clips from Durin-Light-Sound.html. Keep the original demo beside this folder.

The 800 × 480 panel has five tabs. Buttons below it simulate the separate physical controller. Try STOP midway, then Close / Home. Disconnect during opening to see the display lose its readings while the simulation continues. Reset demo clears simulated faults. Setup changes travel for the current browser session only.

This is an interface study with a local JavaScript model. It does not decode R4.5 packets, run on the ESP32, send commands, calibrate hardware or contact WLED. Preview angles, timings and scenes are illustrative. The final firmware still needs measured endpoints, real telemetry and touch testing on the display.

Speed defaults to Both. Left and Right edit individual settings. Mixed means the two values differ. Adjusting a slider in Both applies only that setting to both doors. The range is 25–150% of the original animation rates. The full travel estimate uses the slower door and excludes reversal delay. Changes apply at the next move and last until reload or Restore both. No controller settings are sent.

Ease in and Ease out apply to both directions. Each slider sets a smooth velocity ramp from 0 to 3 seconds. Zero disables that ramp. Short moves reduce peak speed and ramp duration. STOP and faults interrupt immediately. The travel estimate includes both ramps.

Opening and closing delays are independent per door (0–3 seconds). Sync arrival is optional. It slows the earlier finisher while keeping the selected delays and respecting both speed limits. A stationary door stays put. The time display includes start delays and excludes the reversal interlock. STOP cancels pending starts. Restore both clears all delays and synchronization and resets both speed and easing profiles.

### Maintenance simulation

From Diagnostics, select Maintenance while idle. The browser stops simulated motion and sound, invalidates home and locks motion commands. Move the angle sliders to represent moving each leaf by hand. Tap a switch to simulate an unexpected signal. A mismatch never sets home. Changing that angle clears its overrides. Exit leaves motion stopped and requires a new simulated Close / Home before Open. Link loss blocks edits. No physical interlock or live switch telemetry is implemented.

For real tests, isolate motor power, secure the doors and verify independent support before disturbing any drive hardware. A loose set screw is not positive separation. Keep motor-only tests separate from sensor-only tests. Confirm the magnet follows the door if testing manual movement. Recheck alignment and home before commissioning.
