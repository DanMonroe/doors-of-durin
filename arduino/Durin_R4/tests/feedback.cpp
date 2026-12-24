#include <Arduino.h>
#include <Adafruit_MotorShield.h>
#include <cassert>
#include <string>
#include "feed.h"
#include "../src/console.h"
using namespace fixture;
void setup();
void loop();
bool simulationFault();
bool simulationHomed(int);

static auto motor(int i) { return &Adafruit_MotorShield::instance->motors[i]; }
static void tick(int n, bool freezeRight = false) {
  while (n-- > 0) {
    FakeArduino::advance();
    for (int i = 0; i < 2; ++i) {
      const auto& c = calibration[i];
      const int steps = (i ? -1 : 1) * motor(i)->signedSteps;
      FakeArduino::setDigital(i ? 11 : 12, steps ? HIGH : LOW);
      if (!(freezeRight && i))
        sample[i].raw = (4096 + c.closedRaw + c.polarity * steps * c.countsPerStep) % 4096;
      sample[i].timeMs = millis();
    }
    loop();
  }
}

int main(int argc, char** argv) {
  assert(argc == 2);
  const std::string scenario(argv[1]);
  if (scenario == "validation") {
    Monitor monitor;
    auto c = calibration[0];
    Sample value{true, 0x20, 506, UINT32_MAX - 5};
    assert(monitor.check(c, value, 4, 0, true).error == Error::home);
    assert(monitor.check(c, value, 4, 0, false).error == Error::ok);
    assert(monitor.check(c, value, 21, 0, false).error == Error::stale);
    c.polarity = 0;
    assert(monitor.check(c, value, 4, 0, false).error == Error::calibration);
    return 0;
  }
  FakeArduino::reset();
  setup();
  for (auto& s : sample) s = {true, 0x20, 0, 0};
  if (scenario == "restart") {
    sample[0].raw = 506;
    sample[1].raw = 3844;
    loop();
    assert(reading[0].degrees() == 45 && reading[1].degrees() == 22.5f);
    assert(!simulationFault() && !simulationHomed(0) && !simulationHomed(1));
    for (int ms = 0; ms < 150; ++ms) {
      FakeArduino::advance();
      if (ms == 60) FakeArduino::setAnalog(A0, 520);
      for (auto& s : sample) s.timeMs = millis();
      loop();
    }
    assert(!simulationFault() && !simulationHomed(0) && !simulationHomed(1));
    assert(!motor(0)->stepCount && !motor(1)->stepCount);
    return 0;
  }
  tick(60);
  FakeArduino::setAnalog(A0, 340);
  tick(100);
  assert(simulationHomed(0) && simulationHomed(1));
  FakeArduino::setAnalog(A0, 1023);
  tick(60);
  FakeArduino::setAnalog(A0, 520);
  tick(55, scenario == "stall");
  assert(motor(0)->stepCount && motor(1)->stepCount);
  if (scenario == "left-loss" || scenario == "stop-loss") {
    const long l = motor(0)->stepCount, r = motor(1)->stepCount;
    sample[0].connected = false;
    const bool stop = scenario == "stop-loss";
    if (stop) FakeArduino::setDigital(2, HIGH);
    loop();
    const auto snapshot = consoleSnapshot();
    if (stop) assert(snapshot.state == console::stopped);
    else assert(snapshot.state == console::fault && snapshot.door == 1);
    assert(!simulationHomed(0) && !simulationHomed(1));
    sample[0].connected = true;
    FakeArduino::setDigital(2, LOW);
    FakeArduino::setAnalog(A0, 1023);
    tick(100);
    FakeArduino::setAnalog(A0, 520);
    tick(200);
    assert(motor(0)->stepCount == l && motor(1)->stepCount == r);
    assert(!simulationHomed(0) && !simulationHomed(1));
    if (!stop) assert(simulationFault());
    return 0;
  }
  if (scenario == "link") {
    console::Publisher tx;
    console::Display screen;
    console::Frame frame;
    console::Message packet;
    const auto now = millis();
    assert(tx.poll(consoleSnapshot(), now, frame));
    assert(console::decode(frame, packet) && screen.receive(packet, now));
    assert(screen.view(now).state == console::opening);
    assert(screen.view(now).left != console::unavailable);
    tick(500); // No console traffic while the local controller completes OPEN.
    assert(!screen.online(millis()) && screen.view(millis()).state == console::unknown);
    assert(screen.view(millis()).left == console::unavailable);
    assert(consoleSnapshot().left == 176 && consoleSnapshot().right == 220);
    FakeArduino::setAnalog(A0, 1023);
    tick(60);
    FakeArduino::setAnalog(A0, 340);
    tick(70);
    assert(consoleSnapshot().state == console::closing);
    FakeArduino::setDigital(2, HIGH);
    tick(1);
    const long l = motor(0)->stepCount, r = motor(1)->stepCount;
    assert(tx.poll(consoleSnapshot(), millis(), frame));
    assert(console::decode(frame, packet) && screen.receive(packet, millis()));
    assert(screen.view(millis()).state == console::stopped);
    assert(screen.view(millis()).right == console::unavailable);
    FakeArduino::setDigital(2, LOW);
    tick(200);
    assert(motor(0)->stepCount == l && motor(1)->stepCount == r);
    return 0;
  }
  if (scenario == "normal") {
    tick(400);
    assert(!simulationFault() && reading[0].counts == 200 && reading[1].counts == 250);
    FakeArduino::setAnalog(A0, 1023);
    tick(60);
    FakeArduino::setAnalog(A0, 340);
    tick(400);
    assert(!simulationFault() && simulationHomed(0) && simulationHomed(1));
    assert(!reading[0].counts && !reading[1].counts);
    return 0;
  }
  Error expected = Error::tracking;
  if (scenario == "stall") tick(40, true);
  else if (scenario == "slip") sample[1].raw -= 60;
  else if (scenario == "lost") { sample[1].connected = false; expected = Error::disconnected; }
  else if (scenario == "missing") { sample[1].status = 0; expected = Error::missing; }
  else if (scenario == "weak") { sample[1].status = 0x30; expected = Error::weak; }
  else if (scenario == "strong") { sample[1].status = 0x28; expected = Error::strong; }
  else if (scenario == "stale") { sample[1].timeMs -= 26; expected = Error::stale; }
  else if (scenario == "invalid") { sample[1].raw = 4096; expected = Error::invalid; }
  else { assert(scenario == "range"); sample[1].raw = 2000; expected = Error::range; }
  const long left = motor(0)->stepCount, right = motor(1)->stepCount;
  loop();
  const auto state = consoleSnapshot();
  assert(state.state == console::fault && state.door == 2);
  assert(state.left == console::unavailable && state.right == console::unavailable);
  if (scenario == "stall") assert(state.reason == console::tracking);
  assert(simulationFault() && failedDoor == 1 && reading[1].error == expected);
  assert(!simulationHomed(0) && !simulationHomed(1));
  sample[1] = {true, 0x20, 0, millis()};
  tick(200);
  assert(motor(0)->stepCount == left && motor(1)->stepCount == right);
}
