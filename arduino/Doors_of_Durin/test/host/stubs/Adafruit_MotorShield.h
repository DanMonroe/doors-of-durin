#ifndef TEST_ADAFRUIT_MOTOR_SHIELD_H
#define TEST_ADAFRUIT_MOTOR_SHIELD_H

#include <stdint.h>

constexpr uint8_t FORWARD = 1;
constexpr uint8_t BACKWARD = 2;
constexpr uint8_t DOUBLE = 3;

class Adafruit_StepperMotor {
 public:
  explicit Adafruit_StepperMotor(uint8_t motorIndex) : index(motorIndex) {}
  void onestep(uint8_t direction, uint8_t) {
    ++stepCount;
    signedSteps += direction == FORWARD ? 1 : -1;
    lastDirection = direction;
  }
  void release() { ++releaseCount; }
  void reset() { stepCount = 0; signedSteps = 0; releaseCount = 0; lastDirection = 0; }

  uint8_t index;
  long stepCount = 0;
  long signedSteps = 0;
  long releaseCount = 0;
  uint8_t lastDirection = 0;
};

class Adafruit_MotorShield {
 public:
  Adafruit_MotorShield() : motors{Adafruit_StepperMotor(0), Adafruit_StepperMotor(1)} {
    instance = this;
  }
  bool begin() { return beginResult; }
  Adafruit_StepperMotor* getStepper(uint16_t, uint8_t port) {
    return port == 2 ? &motors[0] : &motors[1];
  }
  void reset() {
    beginResult = true;
    for (auto& motor : motors) motor.reset();
  }
  static Adafruit_MotorShield* instance;

  static bool beginResult;
  Adafruit_StepperMotor motors[2];
};

inline bool Adafruit_MotorShield::beginResult = true;
inline Adafruit_MotorShield* Adafruit_MotorShield::instance = nullptr;

#endif
