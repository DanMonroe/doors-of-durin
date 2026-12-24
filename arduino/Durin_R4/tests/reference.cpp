#include <Arduino.h>
#include <Adafruit_MotorShield.h>
#include <cassert>
#include <string>

void setup();
void loop();
bool simulationFault();
bool simulationHomed(int door);

static void tick(int count) {
  while (count-- > 0) {
    FakeArduino::advance();
    loop();
  }
}

static void button(int adc) {
  FakeArduino::setAnalog(A0, 1023);
  tick(60);
  FakeArduino::setAnalog(A0, adc);
  tick(60);
}

int main(int argc, char** argv) {
  assert(argc == 2);
  const std::string scenario(argv[1]);
  FakeArduino::reset();
  FakeArduino::setDigital(12, LOW);
  FakeArduino::setDigital(11, LOW);
  setup();
  button(340);
  tick(50);
  assert(simulationHomed(0) && simulationHomed(1));
  auto* motors = Adafruit_MotorShield::instance->motors;
  if (scenario == "lost-home") {
    FakeArduino::setDigital(11, HIGH);
  } else {
    FakeArduino::setAnalog(A1, 400);
    tick(40);
    assert(motors[0].stepCount > 0);
    FakeArduino::setDigital(12, HIGH);
    tick(130);
    assert(motors[0].signedSteps == 7 && !simulationFault());
    if (scenario == "idle-closed") {
      FakeArduino::setDigital(12, LOW);
    } else if (scenario == "peer-moving") {
      FakeArduino::setAnalog(A2, 400);
      tick(40);
      assert(motors[1].stepCount > 0 && motors[1].stepCount < 7);
      FakeArduino::setDigital(12, LOW);
    } else {
      FakeArduino::setAnalog(A1, 300);
      for (int i = 0; i < 150 && motors[0].signedSteps; ++i) tick(1);
      assert(motors[0].signedSteps == 0);
      if (scenario == "confirmed-zero") {
        FakeArduino::setDigital(12, LOW);
        tick(30);
        assert(!simulationFault() && simulationHomed(0));
        return 0;
      }
      if (scenario == "bouncing-zero") {
        FakeArduino::setDigital(12, LOW);
        tick(4);
        assert(!simulationFault() && FakeArduino::outputValues[8] == LOW);
        FakeArduino::setDigital(12, HIGH);
      } else {
        assert(scenario == "missing-zero");
      }
    }
  }
  const auto left = motors[0].stepCount, right = motors[1].stepCount;
  tick(30);
  assert(simulationFault() && !simulationHomed(0) && !simulationHomed(1));
  assert(FakeArduino::outputValues[8] == LOW);
  FakeArduino::setDigital(2, HIGH);
  tick(20);
  FakeArduino::setDigital(2, LOW);
  button(520);
  button(340);
  assert(simulationFault());
  assert(motors[0].stepCount == left && motors[1].stepCount == right);
}
