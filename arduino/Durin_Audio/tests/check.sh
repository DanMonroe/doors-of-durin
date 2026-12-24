#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
out=$(mktemp -d)
trap 'rm -rf "$out"' EXIT
compile(){
  "${CXX:-c++}" -std=c++17 -Wall -Wextra -Werror "$@"
}
compile tests/audio.cpp -o "$out/policy"
"$out/policy"
host=../Doors_of_Durin/test/host
compile -DDURIN_HOST -DDURIN_DRY_RUN -I../Durin_R4/dry -I"$host/stubs" \
  -I"$host/config" -I../Doors_of_Durin/include ../Durin_R4/src/motion.cpp \
  "$host/stubs/fake_arduino.cpp" tests/integration.cpp -o "$out/integration"
"$out/integration"
