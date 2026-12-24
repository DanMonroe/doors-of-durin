#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
out=$(mktemp -d)
trap 'rm -rf "$out"' EXIT
host=../Doors_of_Durin/test/host
"${CXX:-c++}" -std=c++17 -Wall -Wextra -Werror -DDURIN_LINK -DDURIN_HOST \
  -DDURIN_DRY_RUN -Itests -I../Durin_R4/dry -I"$host/stubs" -I"$host/config" \
  -I../Doors_of_Durin/include ../Durin_R4/src/motion.cpp \
  "$host/stubs/fake_arduino.cpp" tests/system.cpp -o "$out/system"
"$out/system"
python3 tests/relay_test.py "$out/demo"
"${CXX:-c++}" -std=c++17 -Wall -Wextra -Werror tests/replay.cpp -o "$out/replay"
"$out/replay" "$out/demo"
"${CXX:-c++}" -std=c++17 -Wall -Wextra -Werror tests/screen.cpp -o "$out/screen"
"$out/screen"
"${CXX:-c++}" -std=c++17 -Wall -Wextra -Werror tests/diagnostics.cpp -o "$out/diagnostics"
"$out/diagnostics"
if [ "${1:-}" = --bench ]; then
  python3 tests/bench.py "$out/system"
fi
