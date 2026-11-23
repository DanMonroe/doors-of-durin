#ifndef TEST_ARDUINO_H
#define TEST_ARDUINO_H

#include <stdint.h>

using byte = uint8_t;
constexpr int HIGH = 1;
constexpr int LOW = 0;
constexpr int INPUT = 0;
constexpr int OUTPUT = 1;
constexpr int INPUT_PULLUP = 2;
constexpr int RISING = 3;
constexpr int A0 = 14;
constexpr int A1 = 15;
constexpr int A2 = 16;

namespace FakeArduino {
extern uint32_t clockMs;
extern int digitalValues[64];
extern int analogValues[32];
extern int outputValues[64];
extern void (*interruptHandler)();
void reset();
void advance(uint32_t elapsedMs = 1);
void setDigital(int pin, int value);
void setAnalog(int pin, int value);
}

inline uint32_t millis() { return FakeArduino::clockMs; }
inline int digitalRead(uint8_t pin) { return FakeArduino::digitalValues[pin]; }
inline int analogRead(uint8_t pin) { return FakeArduino::analogValues[pin]; }
inline void digitalWrite(uint8_t pin, uint8_t value) { FakeArduino::outputValues[pin] = value; }
inline void pinMode(uint8_t, uint8_t) {}
inline int digitalPinToInterrupt(int pin) { return pin; }
inline void attachInterrupt(int, void (*handler)(), int) { FakeArduino::interruptHandler = handler; }
inline void noInterrupts() {}
inline void interrupts() {}

#endif
