# Doors of Durin | Controller bench checkpoint, December 2026

DigiKey, OpenELAB display and magnets ordered. Check actual magnet SKU and quantity when delivered. Retain extra cables. Console mounting remains undecided. Use a separate existing Mega or METRO for the Music Maker.

## Interactive assembly workbook

Open [electronics.html](electronics.html) locally in a browser. No server or controller is required. The four **Review away from home** boxes track reading separately from 25 bench checks. Use the section links to jump between the parts list, cable routes, sensor test and sound/display tasks. Select **Input**, **Left · 0** or **Right · 1** above the harness diagram to trace one cable. Each section has its own notes. The sensor table accepts counts or error text from both channels.

Expand **Installed power supply · inventory** to record the label and photo references. **Download inventory sheet** creates a text copy with blank lines for missing details. The field count tracks data entry only. Ratings, connected loads and available capacity still need verification. The guide stores filenames and notes only. Version 2 progress backups include the inventory. Importing a version 1 backup retains the local inventory.

**Export progress** downloads checkmarks, readings and notes as JSON. Use it before moving or replacing the HTML file, clearing browser data or changing devices. Local storage for files varies by browser. **Import progress** asks before replacing the current workbook. Keep credentials out of notes. Printing gives a blank four-page guide. The workbook cannot connect to hardware or grant approval for any electrical work.

Run `node bench/electronics.test.cjs` from the repository root with Playwright and Chrome installed. Set PLAYWRIGHT_PATH to the Playwright package directory if needed.

## Electronics field guide

Open [field-guide.html](field-guide.html) locally next to the workbook, or print the [six-page PDF](Durin-Field-Guide.pdf). The guide works offline. Manufacturer links are optional. Its drawings show identifying features and cable destinations. Verify the printed markings, connector orientation and revision on each actual board before separate approval for bench work.

| Page | Use |
|---|---|
| 1 | Sort the R4, multiplexer, Grove sensors, short adapters, Mega and audio shield, and display. |
| 2 | Trace E0, EL and ER by signal name and printed port. Keep U1 disconnected during assembly. |
| 3 | Distinguish the standalone audio stack from the two-cable USB listener demo. |
| 4 | Print seven pairs of cut-out tags and record USB ports. |
| 5 | Compare running and peak DC demand with each documented output limit. |
| 6 | Filter symptoms by subsystem on screen. Printing includes all symptoms. |

### Using the power planner

1. Start with the installed supply inventory in the workbook. Enter verified ratings manually in [Power planner](field-guide.html#power). Each ID represents one independent DC output. Multiple screw terminals on the same output share one ID. Use short source references such as a label photo filename.
2. List only loads actually on that output. Check the WLED controller, strips, logic boards and any converters individually. Leave an unknown load named but unassigned until traced. Do not count independent USB sources, monitors or the soundbar against the cabinet supply without evidence. Motor loads require separate engineering review.
3. Choose one consistent unit per row. For example, use the pixel count and documented current per pixel, or one complete strip and its total current. Never enter both. Use the same approach for boards and shields. For a converter use its input demand on the upstream row and budget its output separately. Do not assume lossless conversion.
4. Record simultaneous peak input current per unit, including startup. A blank or mismatched load blocks comparison for that output. Unassigned loads prevent reporting spare capacity. Totals apply only to listed loads. Check shared source limits, derating and protection separately before hardware decisions.
5. **Save plan** exports a separate JSON file. **Load plan** replaces the current planner after confirmation. Workbook progress backups do not include power plans. Use **Print worksheet** for the current entries. Browser storage can be unavailable for local files.

To regenerate the blank guide, open field-guide.html in a fresh Chrome profile with JavaScript enabled and print on US Letter at 100% with background graphics on, browser headers and footers off and no extra margins. Check for six pages and no personal data. Run `node bench/field-guide.test.cjs` and `node bench/electronics.test.cjs` from the repository root using the Chrome setup above.

## First session back

1. Start with the [illustrated electronics guide](Durin-Electronics.pdf) and [encoder worksheet](../notes/first-encoder-session.md). The [HTML source](electronics.html) works offline. To regenerate the PDF, print from Chrome at 100% on US Letter with background graphics on, headers and footers off and no extra margins.
2. Build the [isolated R4 diagnostic](../arduino/Durin_R4/README.md) offline. PlatformIO target `r4_encoder_bench` includes the same sketch as DurinEncoders/DurinEncoders.ino. Keep the installed R3 intact. Review actual hardware before separate wiring, USB power and upload decisions. No motor shield or motor supply.
3. Measure both installed pivots. GitHub 3D_printer_parts/door_bracket.stl and .3mf nominal geometry is 101 x 76 x 3.175 mm with 8 mm center bore and four 4 mm holes on a 24 mm bolt circle. Verify bore depth, overhead space, fastener sweep and magnet size before modeling a captive carrier in Fusion for Prusa MINI.
4. Collect supply labels, switch wiring, shield jumper and audio board photos. Final power, cutoff, communications, firmware port, sensor mounts and PCB are pending. Follow the repository commissioning plan.

Open Durin-Light-Sound.html offline for the simulated screen, lights and sound. STOP comparison is an earlier concept. Neither controls hardware. No production audio files are included. The [controller upgrade plan](../notes/controller-upgrade.md) has the ordered BOM, wiring plan and next development steps. Original source, legacy designs and motor handoff remain in GitHub.

## File guide

- [Handbook](Durin-Illustrated-Handbook.pdf) includes all four pages of the earlier visual guide. See also the [map](Durin-Encoder-Map.png), [bench schematic](Durin-Bench-Guide.pdf) and [diagnostic](DurinEncoders/DurinEncoders.ino).
- From this directory run `node testfx.cjs` for the current simulator and `(cd review && node tests/console.cjs)` for the first prototype. The review directory is historical R3 design material. Do not use its wiring as an R4 installation guide.
- Python guide sources use ReportLab. The simulator build uses NumPy and SciPy. The committed HTML works locally without a build.
- The additions CSV records only the seven passive component lines, including the replacement 10 uF part. Already ordered. Do not import again.

## Door pivot and encoder placement

The builder confirmed that the bracket and the screw inside its 8 mm center hole rotate with the door. The door mounts to a sleeve over the motor shaft. The set screw is in that sleeve, separate from the center screw.

Use the rotating bracket as the reference for the magnet carrier. Check whether the center screw is concentric with the pivot and whether the carrier can clear the screw head and surrounding hardware throughout travel. The 8 mm hole is occupied. Plan for a stationary sensor bracket on the frame.

With the drive isolated and the door independently supported, verify that the reading follows manual door movement. This description establishes which parts rotate together. It does not establish the load path or clearance for powered shaft tests.
