#!/bin/sh
set -eu

script_dir=$(CDPATH= cd "$(dirname "$0")" && pwd)
project_dir=$(CDPATH= cd "$script_dir/../.." && pwd)
source_file="$project_dir/src/motortest1.cpp"
include_dir="$project_dir/include"
build_parent=${TMPDIR:-/tmp}
if [ "$build_parent" != / ]; then
  build_parent=${build_parent%/}
fi
build_dir=$(mktemp -d "$build_parent/doors-motor-tests.XXXXXX")

printf 'Temporary build directory: %s\n' "$build_dir"

compile() {
  name=$1
  config_dir=$2
  shift
  shift
  clang++ -std=c++17 -Wall -Wextra -Werror -pedantic "$@" \
    -I"$script_dir/stubs" -I"$config_dir" -I"$include_dir" \
    "$source_file" "$script_dir/stubs/fake_arduino.cpp" "$script_dir/tests.cpp" \
    -o "$build_dir/$name"
}

compile default "$script_dir/config"
compile open-limits "$script_dir/config" \
  -DDOD_LEFT_OPEN_LIMIT_ENABLED=1 -DDOD_RIGHT_OPEN_LIMIT_ENABLED=1
compile production-config "$include_dir" -DDOD_TEST_PRODUCTION_CONFIG=1

for test_case in boot-inputs stop-held open-requires-home homing-bounce automatic-targets \
                 close-open-delay open-closing-stop stop-cancels-delay stop-at-deadline \
                 busy-knob-discard finite-jog-limit homing-timeout shield-failure; do
  "$build_dir/default" "$test_case"
done

"$build_dir/default" open-limit
"$build_dir/open-limits" open-limit
"$build_dir/open-limits" open-limit-jog
"$build_dir/production-config" uncalibrated-config
