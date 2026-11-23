#include "Arduino.h"

namespace FakeArduino {
uint32_t clockMs = 0;
int digitalValues[64] = {};
int analogValues[32] = {};
int outputValues[64] = {};
void (*interruptHandler)() = nullptr;

void reset() {
  clockMs = 0;
  for (int& value : digitalValues) value = LOW;
  for (int& value : analogValues) value = 0;
  for (int& value : outputValues) value = LOW;
  interruptHandler = nullptr;
  digitalValues[2] = LOW;
  digitalValues[3] = LOW;
  digitalValues[4] = LOW;
  digitalValues[11] = HIGH;
  digitalValues[12] = HIGH;
  analogValues[A0] = 1023;
  analogValues[A1] = 300;
  analogValues[A2] = 300;
}
void advance(uint32_t elapsedMs) { clockMs += elapsedMs; }
void setDigital(int pin, int value) { digitalValues[pin] = value; }
void setAnalog(int pin, int value) { analogValues[pin] = value; }
}
