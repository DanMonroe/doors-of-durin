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
# The original fixture releases both switches while the doors are idle.
# Model release on each door's first opening step in the temporary copy.
sed '/^void homeAtClosedLimits()/,/^}/ {
  /setDigital(.*LimitPin, HIGH);/d
}
s/^    loop();$/    const bool leftZero = position(0) == 0, rightZero = position(1) == 0;\
    loop();\
    if (leftZero \&\& position(0) == 1) FakeArduino::setDigital(leftLimitPin, HIGH);\
    if (rightZero \&\& position(1) == -1) FakeArduino::setDigital(rightLimitPin, HIGH);/' "$host/tests.cpp" > "$out/cases.cpp"
motion default "$host/config" "$out/cases.cpp"
motion open-limits "$host/config" "$out/cases.cpp" \
  -DDOD_LEFT_OPEN_LIMIT_ENABLED=1 -DDOD_RIGHT_OPEN_LIMIT_ENABLED=1
motion production-config ../Doors_of_Durin/include "$out/cases.cpp" -DDOD_TEST_PRODUCTION_CONFIG=1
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
motion reference "$host/config" tests/reference.cpp
for scenario in lost-home idle-closed peer-moving missing-zero bouncing-zero confirmed-zero; do
  "$out/reference" "$scenario"
  echo "PASS $scenario"
done
echo 'Encoder, motion matrix, injected timeout and reference checks passed'
motion feedback "$host/config" tests/feedback.cpp -DDURIN_FEEDBACK_TEST
motion feedback_limits "$host/config" tests/feedback.cpp -DDURIN_FEEDBACK_TEST \
  -DDOD_LEFT_OPEN_LIMIT_ENABLED=1 -DDOD_RIGHT_OPEN_LIMIT_ENABLED=1
"$out/feedback_limits" early-limit
# Only the two sensor samples survive the process boundary.
samples=$("$out/feedback" cut)
"$out/feedback" cold $samples
echo 'PASS early open limit and cold restart mid-travel'
for scenario in both-loss intermittent closing-stall endurance normal link left-loss stop-loss validation restart stall slip lost missing weak strong stale invalid range; do
  "$out/feedback" "$scenario"
  echo "PASS feedback $scenario"
done
compile tests/console.cpp -o "$out/console"
"$out/console"
echo 'PASS console protocol'
if [ "${1:-}" = --stress ]; then
  python3 tests/stress.py "$out/feedback" "${2:-20261224}"
fi
