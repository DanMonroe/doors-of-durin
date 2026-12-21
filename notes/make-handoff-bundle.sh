#!/bin/sh
# Concatenate the handoff document, plan, firmware, config, tests and schematic into
# one text file that can be pasted or uploaded to another assistant.
# Usage: notes/make-handoff-bundle.sh [output-file]   (default: notes/handoff-bundle.txt)
set -eu

repo=$(CDPATH= cd "$(dirname "$0")/.." && pwd)
out=${1:-"$repo/notes/handoff-bundle.txt"}
fw=arduino/Doors_of_Durin

files="
notes/HANDOFF.md
notes/motor-control-plan.md
$fw/platformio.ini
$fw/include/motor_control_config.h
$fw/include/pins.h
$fw/include/DOD_Display.h
$fw/src/motortest1.cpp
$fw/test/host/README.md
$fw/test/host/run-tests.sh
$fw/test/host/tests.cpp
$fw/test/host/config/motor_control_config.h
$fw/test/host/stubs/Arduino.h
$fw/test/host/stubs/Wire.h
$fw/test/host/stubs/AccelStepper.h
$fw/test/host/stubs/Adafruit_MotorShield.h
$fw/test/host/stubs/fake_arduino.cpp
notes/doors-motor-schematic.svg
"

: > "$out"
printf 'Doors of Durin handoff bundle. Generated from commit %s. Start with notes/HANDOFF.md.\n' \
  "$(git -C "$repo" rev-parse --short HEAD)" >> "$out"

for f in $files; do
  printf '\n\n===== FILE: %s =====\n' "$f" >> "$out"
  cat "$repo/$f" >> "$out"
done

printf 'Wrote %s (%s bytes)\n' "$out" "$(wc -c < "$out" | tr -d ' ')"
