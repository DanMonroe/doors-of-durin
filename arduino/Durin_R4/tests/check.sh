#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
out=$(mktemp -d)
trap 'rm -rf "$out"' EXIT
host=../Doors_of_Durin/test/host
compile() {
  "${CXX:-c++}" -std=c++17 -Wall -Wextra -Werror "$@"
}
compile -Itests tests/encoder.cpp -o "$out/encoder"
"$out/encoder"
motion() {
  name=$1
  config=$2
  suite=$3
  shift 3
  compile -DDURIN_HOST -DDURIN_DRY_RUN -Idry -I"$host/stubs" -I"$config" \
    -I../Doors_of_Durin/include "$@" src/motion.cpp "$host/stubs/fake_arduino.cpp" \
    "$suite" -o "$out/$name"
}
motion default "$host/config" "$host/tests.cpp"
motion open-limits "$host/config" "$host/tests.cpp" \
  -DDOD_LEFT_OPEN_LIMIT_ENABLED=1 -DDOD_RIGHT_OPEN_LIMIT_ENABLED=1
motion production-config ../Doors_of_Durin/include "$host/tests.cpp" -DDOD_TEST_PRODUCTION_CONFIG=1
for test_case in boot-inputs stop-held open-requires-home homing-bounce automatic-targets \
                 close-open-delay open-closing-stop stop-cancels-delay stop-at-deadline \
                 busy-knob-discard finite-jog-limit homing-timeout shield-failure; do
  "$out/default" "$test_case"
done

"$out/default" open-limit
"$out/open-limits" open-limit
"$out/open-limits" open-limit-jog
"$out/production-config" uncalibrated-config
motion timeout "$host/config" tests/timeout.cpp
"$out/timeout"
echo 'Encoder, motion matrix and injected timeout passed'
