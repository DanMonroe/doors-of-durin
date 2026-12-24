// Compile the original state machine with counter-only motor and bus adapters.
#include <Arduino.h>
#ifndef DURIN_DRY_RUN
#error This target must never use a real motor shield
#endif
#ifndef DURIN_HOST
#if !defined(ARDUINO_UNOR4_WIFI) && !defined(ARDUINO_UNOWIFIR4)
#error Select Arduino UNO R4 WiFi
#endif
// AccelStepper's test double normally includes its own Arduino clock.
#define TEST_ARDUINO_H
#endif
#define setup motionSetup
#define loop motionLoop
#include "../../Doors_of_Durin/src/motortest1.cpp"
#undef setup
#undef loop
#if !defined(TEST_WIRE_H) || !defined(TEST_ADAFRUIT_MOTOR_SHIELD_H) || !defined(TEST_ACCEL_STEPPER_H)
#error All three simulated drivers are mandatory
#endif

#ifdef DURIN_LINK
#include "../../Durin_Link/src/link.h"
#ifdef DURIN_HOST
#include "bench_port.h"
#endif
#endif

void setup() {
#ifndef DURIN_HOST
  Serial.begin(115200);
  analogReadResolution(10);
#endif
  motionSetup();
}

#ifdef DURIN_FEEDBACK_TEST
#include "../tests/feed.h"
namespace {
feedback::Monitor monitors[MOTOR_COUNT];
void sampleFeedback() {
  for (uint8_t i = 0; i < MOTOR_COUNT; ++i) {
    const long commanded = shieldMotors[i]->signedSteps * DODMotorConfig::openDirection[i];
    const bool closed = motors[i].homed && motors[i].phase == MOTOR_IDLE &&
                        stepperFor(i).currentPosition() == 0;
    fixture::reading[i] = monitors[i].check(fixture::calibration[i], fixture::sample[i],
                                          millis(), commanded, closed);
    if (fixture::reading[i].error != feedback::Error::ok) {
      fixture::failedDoor = i;
      latchFault();
      return;
    }
  }
}
}
#endif

namespace {
char referenceFault = '-';
void checkReferences() {
  for (uint8_t i = 0; i < MOTOR_COUNT; ++i) {
    if (!motors[i].homed) continue;
    const bool atZero = stepperFor(i).currentPosition() == 0;
    const bool closed = digitalRead(limitPins[i]) == LOW;
    const bool idleMismatch = motors[i].phase == MOTOR_IDLE && atZero != closed;
    const bool missedContact = motorIsClosing(i) && atZero && !closed;
    if (idleMismatch || missedContact) {
      referenceFault = i == LEFT ? 'L' : 'R';
      latchFault();
      return;
    }
  }
}
}

void loop() {
  // Leave STOP consumption to the original loop, including short ISR pulses.
  if (!controllerFault && !stopInterruptPending && digitalRead(DOD_PIN_stopButton) == LOW) {
    checkReferences();
#ifdef DURIN_FEEDBACK_TEST
    if (!controllerFault) sampleFeedback();
#endif
  }
  bool closingJog[MOTOR_COUNT] = {};
  for (uint8_t i = 0; i < MOTOR_COUNT; ++i) {
    closingJog[i] = motors[i].phase == MOTOR_JOGGING && motorIsClosing(i);
  }
  motionLoop();
  for (uint8_t i = 0; i < MOTOR_COUNT; ++i) {
    // A final step can reach zero between switch samples. Keep the target
    // exhausted and the motor released. The next pass must see contact and
    // enter normal debounce, or fault before any new command is accepted.
    if (closingJog[i] && motors[i].phase == MOTOR_IDLE && motors[i].homed &&
        stepperFor(i).currentPosition() == 0) {
      motors[i].phase = MOTOR_JOGGING;
      motors[i].motionDirection = DODMotorConfig::closeDirection[i];
      updateIndicators(millis());
    }
  }
#ifdef DURIN_LINK
  static durin::Sender sender;
  sender.send(Serial, consoleSnapshot(), millis());
#elif !defined(DURIN_HOST)
  static uint32_t lastReport = 0;
  const uint32_t now = millis();
  if (now - lastReport >= 500 && Serial && Serial.availableForWrite() >= 56) {
    lastReport = now;
    Serial.print("SIM L=");
    Serial.print(shieldMotors[LEFT]->signedSteps);
    Serial.print(" R=");
    Serial.print(shieldMotors[RIGHT]->signedSteps);
    Serial.print(" STOP=");
    Serial.print(stopWasHeld);
    Serial.print(" FAULT=");
    Serial.print(controllerFault);
    Serial.print(" REF=");
    Serial.println(referenceFault);
  }
#endif
}

#ifdef DURIN_HOST
bool simulationFault() { return controllerFault; }
bool simulationHomed(int door) { return motors[door].homed; }
#endif

#include "console.h"
// Status for host fixtures and the optional USB dry run.
console::Snapshot consoleSnapshot() {
  using namespace console;
  Snapshot s;
  if (controllerFault) {
    s.state = fault;
    s.reason = controller;
    if (referenceFault != '-') {
      s.reason = reference;
      s.door = referenceFault == 'L' ? 1 : 2;
    }
#ifdef DURIN_FEEDBACK_TEST
    if (fixture::failedDoor >= 0) {
      const int i = fixture::failedDoor;
      s.door = i + 1;
      s.reason = Reason(calibration + int(fixture::reading[i].error) - 1);
    }
#endif
    return s;
  }
  if (stopWasHeld || stopInterruptPending || digitalRead(DOD_PIN_stopButton) == HIGH) {
    s.state = stopped;
    return s;
  }
  if (delayedClosePending) s.state = delayClose;
  else if (automaticOpeningActive) s.state = opening;
  else if (anyClosingMotion()) s.state = closing;
  else if (anyMotorMoving()) s.state = jogging;
  else if (motors[LEFT].homed && motors[RIGHT].homed) s.state = idle;
#ifdef DURIN_FEEDBACK_TEST
  if (s.state != unknown) {
    for (int i = 0; i < 2; ++i) {
      const auto& reading = fixture::reading[i];
      if (reading.error == feedback::Error::ok &&
          uint32_t(millis() - fixture::sample[i].timeMs) <= fixture::calibration[i].maxAgeMs) {
        const int counts = reading.counts < 0 ? 0 : reading.counts;
        (i ? s.right : s.left) = (counts * 3600 + 2048) / 4096;
      }
    }
  }
#endif
  return s;
}
