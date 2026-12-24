#include <cassert>
#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_MotorShield.h>
void setup();
void loop();

static void tick(int ms) {
  while (ms-- > 0) {
    FakeArduino::advance();
    loop();
  }
}

int main() {
  FakeArduino::reset();
  setup();
  tick(60);
  FakeArduino::setAnalog(A0, 340);
  tick(100);
  auto* motors = Adafruit_MotorShield::instance->motors;
  const long left = motors[0].stepCount, right = motors[1].stepCount;
  assert(left > 0 && right > 0);
  Wire.raiseTimeout();
  tick(100);
  FakeArduino::setAnalog(A0, 1023);
  tick(100);
  FakeArduino::setAnalog(A0, 340);
  tick(100);
  assert(!Wire.getWireTimeoutFlag());
  assert(motors[0].stepCount == left && motors[1].stepCount == right);
}
