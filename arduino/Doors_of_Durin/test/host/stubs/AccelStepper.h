#ifndef TEST_ACCEL_STEPPER_H
#define TEST_ACCEL_STEPPER_H

#include <stdint.h>
#include <stddef.h>
#include "Arduino.h"

class AccelStepper {
 public:
  using StepFunction = void (*)();
  AccelStepper(StepFunction forward, StepFunction backward)
      : forwardStep(forward), backwardStep(backward) {
    instances[instanceCount++] = this;
  }

  long currentPosition() const { return current; }
  long distanceToGo() const { return target - current; }
  void setCurrentPosition(long position) {
    current = position;
    target = position;
    nextStepAt = millis() + stepIntervalMs;
  }
  void moveTo(long position) {
    target = position;
    nextStepAt = millis() + stepIntervalMs;
  }
  void setMaxSpeed(float value) { maxSpeed = value; }
  void setAcceleration(float value) { acceleration = value; }
  bool run() {
    if (distanceToGo() == 0 || static_cast<int32_t>(millis() - nextStepAt) < 0) return false;
    long prior = current;
    current += distanceToGo() > 0 ? 1 : -1;
    nextStepAt = millis() + stepIntervalMs;
    if (current > prior) forwardStep();
    else backwardStep();
    return current != prior;
  }
  void reset() {
    current = 0;
    target = 0;
    nextStepAt = 0;
    maxSpeed = 0;
    acceleration = 0;
  }
  static AccelStepper* at(size_t index) { return index < instanceCount ? instances[index] : nullptr; }
  static void resetAll() {
    for (size_t index = 0; index < instanceCount; ++index) instances[index]->reset();
  }

  static constexpr uint32_t stepIntervalMs = 10;
  static AccelStepper* instances[4];
  static size_t instanceCount;

 private:
  StepFunction forwardStep;
  StepFunction backwardStep;
  long current = 0;
  long target = 0;
  uint32_t nextStepAt = 0;
  float maxSpeed = 0;
  float acceleration = 0;
};

inline AccelStepper* AccelStepper::instances[4] = {};
inline size_t AccelStepper::instanceCount = 0;

#endif
