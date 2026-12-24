# Doors of Durin | Controller bench checkpoint, December 2026

DigiKey, OpenELAB display and magnets ordered. Check actual magnet SKU and quantity when delivered. Retain extra cables. Console mounting remains undecided. Use a separate existing Mega or METRO for the Music Maker.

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
