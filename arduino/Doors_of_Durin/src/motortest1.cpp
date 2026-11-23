#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_MotorShield.h>
#include <AccelStepper.h>
#include <stdint.h>
#include <limits.h>
#include "pins.h"
#include "motor_control_config.h"

// The optional display uses the same I2C bus as the motor shield.
#if DOD_LCD_ENABLED
#include "DOD_Display.h"
#endif

namespace {

// Pin assignments match the proposed wiring in notes/doors-motor-schematic.svg.
constexpr uint8_t LEFT = 0;
constexpr uint8_t RIGHT = 1;
constexpr uint8_t MOTOR_COUNT = 2;
constexpr uint8_t leftLimitPin = 12;
constexpr uint8_t rightLimitPin = 11;
// Optional NC open switches use D3/D4 with pull-ups: LOW normal, HIGH trip/disconnect.
constexpr uint8_t openLimitPins[MOTOR_COUNT] = {3, 4};
constexpr uint8_t greenLedPin = 8;
constexpr uint8_t redLedPin = 9;
constexpr uint8_t buttonLadderPin = A0;
constexpr uint8_t leftJogPin = A1;
constexpr uint8_t rightJogPin = A2;
constexpr uint32_t maximumSafeIntervalMs = 0x7fffffffUL;

bool allowStepperCallback(uint8_t motorIndex);

// Each AccelStepper callback advances one shield-controlled motor by one step.
Adafruit_MotorShield motorShield;
Adafruit_StepperMotor* shieldMotors[MOTOR_COUNT] = {
    motorShield.getStepper(200, 2), motorShield.getStepper(200, 1)};

void leftForwardStep() {
  if (allowStepperCallback(LEFT)) {
    shieldMotors[LEFT]->onestep(FORWARD, DOUBLE);
  }
}

void leftBackwardStep() {
  if (allowStepperCallback(LEFT)) {
    shieldMotors[LEFT]->onestep(BACKWARD, DOUBLE);
  }
}

void rightForwardStep() {
  if (allowStepperCallback(RIGHT)) {
    shieldMotors[RIGHT]->onestep(FORWARD, DOUBLE);
  }
}

void rightBackwardStep() {
  if (allowStepperCallback(RIGHT)) {
    shieldMotors[RIGHT]->onestep(BACKWARD, DOUBLE);
  }
}

AccelStepper leftStepper(leftForwardStep, leftBackwardStep);
AccelStepper rightStepper(rightForwardStep, rightBackwardStep);
AccelStepper* steppers[MOTOR_COUNT] = {&leftStepper, &rightStepper};

#if DOD_LCD_ENABLED
DOD_Display display;
bool displayInitialized = false;
uint32_t lastDisplayServiceAt = 0;
uint32_t lastDisplayProbeAt = 0;
#endif

// Each door advances independently; verification phases debounce its closed limit.
enum MotorPhase : uint8_t {
  MOTOR_IDLE,
  MOTOR_HOMING,
  MOTOR_OPENING,
  MOTOR_JOGGING,
  MOTOR_VERIFY_HOME,
  MOTOR_VERIFY_JOG
};

// Position is estimated from commanded steps, not measured by an encoder.
struct MotorRuntime {
  MotorPhase phase;
  MotorPhase resumePhase;
  int8_t motionDirection;
  uint32_t motionStartedAt;
  uint32_t limitLowStartedAt;
  uint32_t limitReleaseStartedAt;
  long targetPosition;
  long motionSteps;
  long limitReleaseSteps;
  bool homed;
  bool limitReleasePending;
};

MotorRuntime motors[MOTOR_COUNT] = {};
const uint8_t limitPins[MOTOR_COUNT] = {leftLimitPin, rightLimitPin};
const uint8_t knobPins[MOTOR_COUNT] = {leftJogPin, rightJogPin};

// The interrupt only records STOP; motor and I2C operations run in the main loop.
volatile bool stopInterruptPending = false;
bool stepBlockedByLimit[MOTOR_COUNT] = {false, false};
bool stepBlockedByOpenLimit[MOTOR_COUNT] = {false, false};
long callbackRestorePosition[MOTOR_COUNT] = {0, 0};
bool stopWasHeld = false;
bool controllerFault = false;
bool delayedClosePending = false;
uint32_t delayedCloseDeadline = 0;
bool automaticOpeningActive = false;

// OPEN and CLOSE share one analog input through a resistor ladder.
enum ButtonValue : int8_t {
  BUTTON_INVALID = -1,
  BUTTON_NEUTRAL = 0,
  BUTTON_CLOSE,
  BUTTON_OPEN,
  BUTTON_BOTH
};

ButtonValue buttonCandidate = BUTTON_INVALID;
ButtonValue stableButton = BUTTON_INVALID;
uint32_t buttonCandidateSince = 0;
bool buttonsArmed = false;

uint16_t knobBaseline[MOTOR_COUNT] = {0, 0};
long knobAccumulatedDelta[MOTOR_COUNT] = {0, 0};
uint32_t lastKnobSampleAt = 0;
uint32_t lastFaultBlinkAt = 0;
bool faultBlinkOn = true;
bool wasBusy = false;

AccelStepper& stepperFor(uint8_t motorIndex) {
  return *steppers[motorIndex];
}

long absoluteValue(long value) {
  return value < 0 ? -(value + 1L) + 1L : value;
}

bool validDirection(int8_t direction) {
  return direction == -1 || direction == 1;
}

bool validTimeout(uint32_t timeoutMs) {
  return timeoutMs > 0 && timeoutMs <= maximumSafeIntervalMs;
}

// Release the shield outputs; this is not a safety-rated motor-power cutoff.
void releaseMotor(uint8_t motorIndex) {
  shieldMotors[motorIndex]->release();
}

// Setting the current position to itself also clears the target and speed.
void cancelMotorTarget(uint8_t motorIndex) {
  AccelStepper& stepper = stepperFor(motorIndex);
  long currentPosition = stepper.currentPosition();
  stepper.setCurrentPosition(currentPosition);
}

bool openLimitAsserted(uint8_t motorIndex) {
  return DODMotorConfig::openLimitSwitchEnabled[motorIndex] &&
         digitalRead(openLimitPins[motorIndex]) == HIGH;
}

bool consumeWireTimeout();

// Stop one door at its open limit without changing its estimate or home reference.
void stopAtOpenLimit(uint8_t motorIndex) {
  cancelMotorTarget(motorIndex);
  motors[motorIndex].phase = MOTOR_IDLE;
  motors[motorIndex].resumePhase = MOTOR_IDLE;
  motors[motorIndex].motionDirection = 0;
  motors[motorIndex].limitReleasePending = false;
  stepBlockedByOpenLimit[motorIndex] = false;
  releaseMotor(motorIndex);
  consumeWireTimeout();
}

// Require a fresh neutral reading before accepting another button press.
void resetButtonDecoder() {
  buttonCandidate = BUTTON_INVALID;
  stableButton = BUTTON_INVALID;
  buttonCandidateSince = millis();
  buttonsArmed = false;
}

// Discard prior knob changes so they cannot trigger a later jog.
void resetKnobState(bool sampleNow) {
  for (uint8_t motorIndex = 0; motorIndex < MOTOR_COUNT; ++motorIndex) {
    if (sampleNow) {
      knobBaseline[motorIndex] = analogRead(knobPins[motorIndex]);
    }
    knobAccumulatedDelta[motorIndex] = 0;
  }
  lastKnobSampleAt = millis();
}

// Cancel active and delayed commands, clear targets, and release both motors.
void cancelAllMotion(bool invalidateHoming) {
  delayedClosePending = false;
  automaticOpeningActive = false;
  for (uint8_t motorIndex = 0; motorIndex < MOTOR_COUNT; ++motorIndex) {
    cancelMotorTarget(motorIndex);
    stepBlockedByLimit[motorIndex] = false;
    stepBlockedByOpenLimit[motorIndex] = false;
    motors[motorIndex].phase = MOTOR_IDLE;
    motors[motorIndex].resumePhase = MOTOR_IDLE;
    motors[motorIndex].motionDirection = 0;
    motors[motorIndex].limitReleasePending = false;
    if (invalidateHoming) {
      motors[motorIndex].homed = false;
    }
  }
  releaseMotor(LEFT);
  releaseMotor(RIGHT);
  resetKnobState(true);
}

// A latched fault stops both doors and requires a controller reset to clear.
void latchFault() {
  if (controllerFault) {
    return;
  }
  controllerFault = true;
  cancelAllMotion(true);
}

bool consumeWireTimeout() {
  if (!Wire.getWireTimeoutFlag()) {
    return false;
  }
  Wire.clearWireTimeoutFlag();
  latchFault();
  return true;
}

// Keep the ISR short: I2C and motor operations cannot safely run here.
void physicalStopInterrupt() {
  stopInterruptPending = true;
}

// Consume STOP events and inhibit motion for as long as the button is held.
bool processPhysicalStop() {
  bool interruptPending;
  noInterrupts();
  interruptPending = stopInterruptPending;
  stopInterruptPending = false;
  interrupts();

  bool stopHeld = digitalRead(DOD_PIN_stopButton) == HIGH;
  noInterrupts();
  if (stopInterruptPending) {
    interruptPending = true;
    stopInterruptPending = false;
  }
  interrupts();
  if (interruptPending || stopHeld) {
    if (interruptPending || !stopWasHeld) {
      cancelAllMotion(true);
    }
    stopWasHeld = stopHeld;
    resetButtonDecoder();
    resetKnobState(true);
    return true;
  }

  if (stopWasHeld) {
    stopWasHeld = false;
    resetButtonDecoder();
    resetKnobState(true);
  }
  return false;
}

bool motorIsClosing(uint8_t motorIndex) {
  const MotorRuntime& motor = motors[motorIndex];
  if (motor.phase == MOTOR_HOMING || motor.phase == MOTOR_VERIFY_HOME) {
    return true;
  }
  return (motor.phase == MOTOR_JOGGING || motor.phase == MOTOR_VERIFY_JOG) &&
         motor.motionDirection == DODMotorConfig::closeDirection[motorIndex];
}

bool motorIsOpening(uint8_t motorIndex) {
  const MotorRuntime& motor = motors[motorIndex];
  return motor.phase == MOTOR_OPENING ||
         (motor.phase == MOTOR_JOGGING &&
          motor.motionDirection == DODMotorConfig::openDirection[motorIndex]);
}

// Recheck STOP and the raw closed limit immediately before a physical step.
// AccelStepper has already advanced its estimate, so restore it if blocked.
bool allowStepperCallback(uint8_t motorIndex) {
  AccelStepper& stepper = stepperFor(motorIndex);
  if (stopInterruptPending || stopWasHeld ||
      digitalRead(DOD_PIN_stopButton) == HIGH) {
    stopInterruptPending = true;
    stepper.setCurrentPosition(callbackRestorePosition[motorIndex]);
    return false;
  }
  if (controllerFault) {
    stepper.setCurrentPosition(callbackRestorePosition[motorIndex]);
    return false;
  }
  if (motorIsClosing(motorIndex) && digitalRead(limitPins[motorIndex]) == LOW) {
    stepper.setCurrentPosition(callbackRestorePosition[motorIndex]);
    stepBlockedByLimit[motorIndex] = true;
    return false;
  }
  if (motorIsOpening(motorIndex) && openLimitAsserted(motorIndex)) {
    stepper.setCurrentPosition(callbackRestorePosition[motorIndex]);
    stepBlockedByOpenLimit[motorIndex] = true;
    return false;
  }
  return true;
}

bool anyClosingMotion() {
  return motorIsClosing(LEFT) || motorIsClosing(RIGHT);
}

bool anyOpeningJog() {
  return (motors[LEFT].phase == MOTOR_JOGGING &&
          motors[LEFT].motionDirection == DODMotorConfig::openDirection[LEFT]) ||
         (motors[RIGHT].phase == MOTOR_JOGGING &&
          motors[RIGHT].motionDirection == DODMotorConfig::openDirection[RIGHT]);
}

bool anyMotorMoving() {
  return motors[LEFT].phase != MOTOR_IDLE || motors[RIGHT].phase != MOTOR_IDLE;
}

bool controllerBusy() {
  return delayedClosePending || anyMotorMoving();
}

void configureStepper(uint8_t motorIndex, long speed, long acceleration) {
  AccelStepper& stepper = stepperFor(motorIndex);
  stepper.setMaxSpeed(static_cast<float>(speed));
  stepper.setAcceleration(static_cast<float>(acceleration));
}

// Require commissioned directions, speeds, debounce, and finite homing limits.
bool homeConfigurationValid(uint8_t motorIndex) {
  return DODMotorConfig::closeDirectionCommissioned[motorIndex] &&
         validDirection(DODMotorConfig::closeDirection[motorIndex]) &&
         DODMotorConfig::homeSpeedStepsPerSecond[motorIndex] > 0 &&
         DODMotorConfig::homeAccelerationStepsPerSecondSquared[motorIndex] > 0 &&
         DODMotorConfig::homeMaxSteps[motorIndex] > 0 &&
         validTimeout(DODMotorConfig::homeTimeoutMs[motorIndex]) &&
         DODMotorConfig::limitStableMs > 0 &&
         DODMotorConfig::limitStableMs <= maximumSafeIntervalMs;
}

// Validate the opening calibration and ensure its target fits the motion budgets.
bool openingConfigurationValid(uint8_t motorIndex) {
  int64_t convertedSteps;
  int64_t product;
  if (!DODMotorConfig::openDirectionCommissioned[motorIndex] ||
      !validDirection(DODMotorConfig::openDirection[motorIndex]) ||
      DODMotorConfig::openDirection[motorIndex] !=
          -DODMotorConfig::closeDirection[motorIndex] ||
      DODMotorConfig::automaticOpenTenths[motorIndex] <= 0 ||
      DODMotorConfig::stepsPerDegreeMilli[motorIndex] <= 0 ||
      DODMotorConfig::mechanicalMaxOpenSteps[motorIndex] <= 0 ||
      DODMotorConfig::automaticOpenMaxSteps[motorIndex] <= 0 ||
      !validTimeout(DODMotorConfig::automaticOpenTimeoutMs[motorIndex]) ||
      DODMotorConfig::automaticOpenSpeedStepsPerSecond[motorIndex] <= 0 ||
      DODMotorConfig::automaticOpenAccelerationStepsPerSecondSquared[motorIndex] <= 0 ||
      !validTimeout(DODMotorConfig::limitReleaseTimeoutMs[motorIndex]) ||
      DODMotorConfig::limitReleaseMaxSteps[motorIndex] <= 0) {
    return false;
  }

  product = static_cast<int64_t>(DODMotorConfig::automaticOpenTenths[motorIndex]) *
            static_cast<int64_t>(DODMotorConfig::stepsPerDegreeMilli[motorIndex]);
  convertedSteps = (product + 5000) / 10000;
  return convertedSteps > 0 && convertedSteps <= LONG_MAX &&
         convertedSteps <= DODMotorConfig::mechanicalMaxOpenSteps[motorIndex] &&
         convertedSteps <= DODMotorConfig::automaticOpenMaxSteps[motorIndex];
}

// Jog calibration is independent of the automatic opening angle.
bool jogConfigurationValid(uint8_t motorIndex) {
  return DODMotorConfig::jogDirectionCommissioned[motorIndex] &&
         DODMotorConfig::closeDirectionCommissioned[motorIndex] &&
         validDirection(DODMotorConfig::closeDirection[motorIndex]) &&
         DODMotorConfig::openDirectionCommissioned[motorIndex] &&
         validDirection(DODMotorConfig::openDirection[motorIndex]) &&
         DODMotorConfig::openDirection[motorIndex] ==
             -DODMotorConfig::closeDirection[motorIndex] &&
         validDirection(DODMotorConfig::jogKnobOpenPolarity[motorIndex]) &&
         DODMotorConfig::jogAdcDeadband > 0 &&
         DODMotorConfig::jogStepsPerAdcMilli[motorIndex] > 0 &&
         DODMotorConfig::jogMaxStepsPerEvent[motorIndex] > 0 &&
         validTimeout(DODMotorConfig::jogTimeoutMs[motorIndex]) &&
         DODMotorConfig::limitStableMs > 0 &&
         DODMotorConfig::limitStableMs <= maximumSafeIntervalMs &&
         DODMotorConfig::jogSpeedStepsPerSecond[motorIndex] > 0 &&
         DODMotorConfig::jogAccelerationStepsPerSecondSquared[motorIndex] > 0 &&
         DODMotorConfig::mechanicalMaxOpenSteps[motorIndex] > 0 &&
         validTimeout(DODMotorConfig::limitReleaseTimeoutMs[motorIndex]) &&
         DODMotorConfig::limitReleaseMaxSteps[motorIndex] > 0;
}

// Convert tenths of a door degree and thousandths of a step per degree to steps.
long automaticOpenTargetSteps(uint8_t motorIndex) {
  int64_t product = static_cast<int64_t>(DODMotorConfig::automaticOpenTenths[motorIndex]) *
                    static_cast<int64_t>(DODMotorConfig::stepsPerDegreeMilli[motorIndex]);
  return static_cast<long>((product + 5000) / 10000);
}

// Start a bounded closing move for each door; each limit is handled separately.
void startHoming() {
  if (!homeConfigurationValid(LEFT) || !homeConfigurationValid(RIGHT)) {
    latchFault();
    return;
  }

  long homeTargets[MOTOR_COUNT];
  for (uint8_t motorIndex = 0; motorIndex < MOTOR_COUNT; ++motorIndex) {
    int64_t target = static_cast<int64_t>(stepperFor(motorIndex).currentPosition()) +
                     static_cast<int64_t>(DODMotorConfig::closeDirection[motorIndex]) *
                         DODMotorConfig::homeMaxSteps[motorIndex];
    if (target < LONG_MIN || target > LONG_MAX) {
      latchFault();
      return;
    }
    homeTargets[motorIndex] = static_cast<long>(target);
  }

  delayedClosePending = false;
  automaticOpeningActive = false;
  uint32_t now = millis();
  for (uint8_t motorIndex = 0; motorIndex < MOTOR_COUNT; ++motorIndex) {
    AccelStepper& stepper = stepperFor(motorIndex);
    motors[motorIndex].phase = MOTOR_HOMING;
    motors[motorIndex].resumePhase = MOTOR_HOMING;
    motors[motorIndex].motionDirection = DODMotorConfig::closeDirection[motorIndex];
    motors[motorIndex].motionStartedAt = now;
    motors[motorIndex].motionSteps = 0;
    motors[motorIndex].limitReleasePending = false;
    motors[motorIndex].homed = false;
    configureStepper(motorIndex,
                     DODMotorConfig::homeSpeedStepsPerSecond[motorIndex],
                     DODMotorConfig::homeAccelerationStepsPerSecondSquared[motorIndex]);
    stepper.moveTo(homeTargets[motorIndex]);
  }
}

// Both doors must be homed before either receives an automatic opening target.
void startAutomaticOpening() {
  if (!motors[LEFT].homed || !motors[RIGHT].homed) {
    return;
  }
  if (!openingConfigurationValid(LEFT) || !openingConfigurationValid(RIGHT)) {
    latchFault();
    return;
  }

  uint32_t now = millis();
  automaticOpeningActive = true;
  for (uint8_t motorIndex = 0; motorIndex < MOTOR_COUNT; ++motorIndex) {
    AccelStepper& stepper = stepperFor(motorIndex);
    int8_t direction = DODMotorConfig::openDirection[motorIndex];
    if (openLimitAsserted(motorIndex)) {
      stopAtOpenLimit(motorIndex);
      if (controllerFault) {
        return;
      }
      continue;
    }
    long targetSteps = automaticOpenTargetSteps(motorIndex);
    int64_t estimatedOpenSteps = static_cast<int64_t>(stepper.currentPosition()) * direction;
    if (estimatedOpenSteps < 0 ||
        estimatedOpenSteps > DODMotorConfig::mechanicalMaxOpenSteps[motorIndex]) {
      latchFault();
      return;
    }
    if (estimatedOpenSteps > targetSteps) {
      if (DODMotorConfig::recommendedUnconfirmedLeaveDoorBeyondAutomaticTargetReleased) {
        motors[motorIndex].phase = MOTOR_IDLE;
        releaseMotor(motorIndex);
        continue;
      }
      latchFault();
      return;
    }

    if (estimatedOpenSteps == targetSteps) {
      motors[motorIndex].phase = MOTOR_IDLE;
      releaseMotor(motorIndex);
      continue;
    }

    motors[motorIndex].phase = MOTOR_OPENING;
    motors[motorIndex].motionDirection = direction;
    motors[motorIndex].motionStartedAt = now;
    motors[motorIndex].motionSteps = 0;
    motors[motorIndex].targetPosition = direction * targetSteps;
    motors[motorIndex].limitReleasePending = digitalRead(limitPins[motorIndex]) == LOW;
    motors[motorIndex].limitReleaseStartedAt = now;
    motors[motorIndex].limitReleaseSteps = 0;
    configureStepper(motorIndex,
                     DODMotorConfig::automaticOpenSpeedStepsPerSecond[motorIndex],
                     DODMotorConfig::automaticOpenAccelerationStepsPerSecondSquared[motorIndex]);
    stepper.moveTo(motors[motorIndex].targetPosition);
  }
}

// Start one finite manual adjustment, subject to the closed and mechanical bounds.
void startJog(uint8_t motorIndex, int8_t direction, long steps) {
  if (steps <= 0 || !motors[motorIndex].homed || !jogConfigurationValid(motorIndex)) {
    latchFault();
    return;
  }

  if (direction == DODMotorConfig::openDirection[motorIndex] &&
      openLimitAsserted(motorIndex)) {
    stopAtOpenLimit(motorIndex);
    return;
  }

  if (direction == DODMotorConfig::closeDirection[motorIndex] &&
      digitalRead(limitPins[motorIndex]) == LOW) {
    return;
  }

  AccelStepper& stepper = stepperFor(motorIndex);
  long currentPosition = stepper.currentPosition();
  int64_t currentOpenSteps = static_cast<int64_t>(currentPosition) *
                             DODMotorConfig::openDirection[motorIndex];
  int64_t targetPositionValue = static_cast<int64_t>(currentPosition) +
                                static_cast<int64_t>(direction) * steps;
  int64_t targetOpenSteps = targetPositionValue *
                            DODMotorConfig::openDirection[motorIndex];

  if (currentOpenSteps < 0 ||
      currentOpenSteps > DODMotorConfig::mechanicalMaxOpenSteps[motorIndex] ||
      targetOpenSteps < 0 ||
      targetOpenSteps > DODMotorConfig::mechanicalMaxOpenSteps[motorIndex] ||
      targetPositionValue < LONG_MIN || targetPositionValue > LONG_MAX) {
    latchFault();
    return;
  }
  long targetPosition = static_cast<long>(targetPositionValue);

  motors[motorIndex].phase = MOTOR_JOGGING;
  motors[motorIndex].motionDirection = direction;
  motors[motorIndex].motionStartedAt = millis();
  motors[motorIndex].motionSteps = 0;
  motors[motorIndex].targetPosition = targetPosition;
  motors[motorIndex].limitReleasePending = direction ==
              DODMotorConfig::openDirection[motorIndex] &&
              digitalRead(limitPins[motorIndex]) == LOW;
  motors[motorIndex].limitReleaseStartedAt = millis();
  motors[motorIndex].limitReleaseSteps = 0;
  configureStepper(motorIndex,
                   DODMotorConfig::jogSpeedStepsPerSecond[motorIndex],
                   DODMotorConfig::jogAccelerationStepsPerSecondSquared[motorIndex]);
  stepper.moveTo(targetPosition);
}

// A CLOSE during opening schedules a fresh close three seconds after cancellation.
void scheduleDelayedClose() {
  delayedClosePending = true;
  delayedCloseDeadline = millis() + 3000UL;
}

void stopForCommand() {
  cancelAllMotion(true);
}

// Ignore repeated CLOSE during closing; reverse from opening through STOP and delay.
void handleCloseCommand() {
  if (controllerFault || delayedClosePending) {
    return;
  }
  if (automaticOpeningActive || anyOpeningJog()) {
    stopForCommand();
    scheduleDelayedClose();
    return;
  }
  if (anyClosingMotion()) {
    return;
  }
  if (motors[LEFT].phase != MOTOR_IDLE || motors[RIGHT].phase != MOTOR_IDLE) {
    return;
  }
  startHoming();
}

// OPEN during closing performs STOP only; it does not queue a later opening.
void handleOpenCommand() {
  if (controllerFault || delayedClosePending) {
    return;
  }
  if (anyClosingMotion()) {
    stopForCommand();
    return;
  }
  if (automaticOpeningActive || motors[LEFT].phase != MOTOR_IDLE ||
      motors[RIGHT].phase != MOTOR_IDLE) {
    return;
  }
  startAutomaticOpening();
}

// Decode the measured ladder voltage; unrecognized and simultaneous values are ignored.
ButtonValue classifyButton(int adcValue) {
  if (adcValue >= DODMotorConfig::buttonNeutralMinAdc) {
    return BUTTON_NEUTRAL;
  }
  if (adcValue >= DODMotorConfig::buttonBothMinAdc &&
      adcValue <= DODMotorConfig::buttonBothMaxAdc) {
    return BUTTON_BOTH;
  }
  if (adcValue >= DODMotorConfig::buttonCloseMinAdc &&
      adcValue <= DODMotorConfig::buttonCloseMaxAdc) {
    return BUTTON_CLOSE;
  }
  if (adcValue >= DODMotorConfig::buttonOpenMinAdc &&
      adcValue <= DODMotorConfig::buttonOpenMaxAdc) {
    return BUTTON_OPEN;
  }
  return BUTTON_INVALID;
}

void dispatchButton(ButtonValue button) {
  if (processPhysicalStop() || controllerFault || delayedClosePending) {
    return;
  }
  if (button == BUTTON_CLOSE) {
    handleCloseCommand();
  } else if (button == BUTTON_OPEN) {
    handleOpenCommand();
  }
}

// Debounce the ladder and dispatch at most one command per press and release.
void pollButton() {
  uint32_t now = millis();
  ButtonValue sample = classifyButton(analogRead(buttonLadderPin));
  if (sample != buttonCandidate) {
    buttonCandidate = sample;
    buttonCandidateSince = now;
  }
  if (static_cast<uint32_t>(now - buttonCandidateSince) <
      DODMotorConfig::buttonDebounceMs || sample == stableButton) {
    return;
  }

  stableButton = sample;
  if (stableButton == BUTTON_NEUTRAL) {
    buttonsArmed = true;
    return;
  }
  if (!buttonsArmed) {
    return;
  }
  buttonsArmed = false;
  if (stableButton == BUTTON_CLOSE || stableButton == BUTTON_OPEN) {
    dispatchButton(stableButton);
  }
}

void cancelSingleMotorTarget(uint8_t motorIndex) {
  cancelMotorTarget(motorIndex);
  releaseMotor(motorIndex);
}

#if DOD_LCD_ENABLED
bool stopInterruptIsPending() {
  noInterrupts();
  bool pending = stopInterruptPending;
  interrupts();
  return pending;
}
#endif

// A raw limit assertion stops this motor immediately, before debounce completes.
bool beginLimitVerification(uint8_t motorIndex, uint32_t now) {
  MotorRuntime& motor = motors[motorIndex];
  if (motor.phase == MOTOR_VERIFY_HOME || motor.phase == MOTOR_VERIFY_JOG) {
    return false;
  }
  motor.resumePhase = motor.phase;
  motor.phase = motor.resumePhase == MOTOR_HOMING ? MOTOR_VERIFY_HOME : MOTOR_VERIFY_JOG;
  motor.limitLowStartedAt = now;
  cancelSingleMotorTarget(motorIndex);
  return true;
}

// If the switch opens during verification, resume within the original move budget.
void resumeAfterLimitBounce(uint8_t motorIndex) {
  MotorRuntime& motor = motors[motorIndex];
  AccelStepper& stepper = stepperFor(motorIndex);
  motor.phase = motor.resumePhase;
  if (motor.phase == MOTOR_HOMING) {
    long remainingSteps = DODMotorConfig::homeMaxSteps[motorIndex] - motor.motionSteps;
    if (remainingSteps <= 0) {
      latchFault();
      return;
    }
    configureStepper(motorIndex,
                     DODMotorConfig::homeSpeedStepsPerSecond[motorIndex],
                     DODMotorConfig::homeAccelerationStepsPerSecondSquared[motorIndex]);
    int64_t target = static_cast<int64_t>(stepper.currentPosition()) +
                     static_cast<int64_t>(DODMotorConfig::closeDirection[motorIndex]) *
                         remainingSteps;
    if (target < LONG_MIN || target > LONG_MAX) {
      latchFault();
      return;
    }
    stepper.moveTo(static_cast<long>(target));
  } else {
    configureStepper(motorIndex,
                     DODMotorConfig::jogSpeedStepsPerSecond[motorIndex],
                     DODMotorConfig::jogAccelerationStepsPerSecondSquared[motorIndex]);
    stepper.moveTo(motor.targetPosition);
  }
}

// A stable closed switch establishes this door's zero and releases its motor.
void confirmClosedLimit(uint8_t motorIndex) {
  AccelStepper& stepper = stepperFor(motorIndex);
  stepper.setCurrentPosition(0);
  motors[motorIndex].homed = true;
  motors[motorIndex].phase = MOTOR_IDLE;
  motors[motorIndex].resumePhase = MOTOR_IDLE;
  motors[motorIndex].motionSteps = 0;
  motors[motorIndex].limitReleasePending = false;
  releaseMotor(motorIndex);
}

// Verify closing limits without allowing switch bounce to bypass the timeout.
bool serviceClosingLimit(uint8_t motorIndex, bool rawClosed, uint32_t now) {
  MotorRuntime& motor = motors[motorIndex];
  bool closing = motor.phase == MOTOR_HOMING || motor.phase == MOTOR_VERIFY_HOME ||
                 ((motor.phase == MOTOR_JOGGING || motor.phase == MOTOR_VERIFY_JOG) &&
                  motor.motionDirection == DODMotorConfig::closeDirection[motorIndex]);
  if (!closing) {
    return false;
  }

  bool verifying = motor.phase == MOTOR_VERIFY_HOME || motor.phase == MOTOR_VERIFY_JOG;
  MotorPhase activePhase = verifying ? motor.resumePhase : motor.phase;
  uint32_t timeout = activePhase == MOTOR_HOMING
                         ? DODMotorConfig::homeTimeoutMs[motorIndex]
                         : DODMotorConfig::jogTimeoutMs[motorIndex];
  if (static_cast<uint32_t>(now - motor.motionStartedAt) >= timeout) {
    latchFault();
    return true;
  }
  if (!verifying && rawClosed) {
    beginLimitVerification(motorIndex, now);
    return true;
  }
  if (!verifying) {
    return false;
  }

  if (rawClosed) {
    if (static_cast<uint32_t>(now - motor.limitLowStartedAt) >=
        DODMotorConfig::limitStableMs) {
      confirmClosedLimit(motorIndex);
      return true;
    }
  } else {
    resumeAfterLimitBounce(motorIndex);
    return true;
  }

  return true;
}

// Fault if an opening door does not move away from its closed switch in time.
void serviceLimitReleaseGuard(uint8_t motorIndex, bool rawClosed, uint32_t now) {
  MotorRuntime& motor = motors[motorIndex];
  if (motor.phase != MOTOR_OPENING && motor.phase != MOTOR_JOGGING) {
    return;
  }
  if (motor.phase == MOTOR_JOGGING &&
      motor.motionDirection != DODMotorConfig::openDirection[motorIndex]) {
    return;
  }

  if (!rawClosed) {
    motor.limitReleasePending = false;
    return;
  }
  if (!motor.limitReleasePending) {
    motor.limitReleasePending = true;
    motor.limitReleaseStartedAt = now;
    motor.limitReleaseSteps = 0;
  }
  if (static_cast<uint32_t>(now - motor.limitReleaseStartedAt) >=
          DODMotorConfig::limitReleaseTimeoutMs[motorIndex] ||
      motor.limitReleaseSteps >= DODMotorConfig::limitReleaseMaxSteps[motorIndex]) {
    latchFault();
  }
}

// Completion releases only this door's motor; the other door can keep moving.
void finishMotor(uint8_t motorIndex) {
  motors[motorIndex].phase = MOTOR_IDLE;
  motors[motorIndex].resumePhase = MOTOR_IDLE;
  motors[motorIndex].motionDirection = 0;
  motors[motorIndex].limitReleasePending = false;
  releaseMotor(motorIndex);
}

// Run at most one step after checking STOP, limits, timeouts, and step budgets.
void serviceMotor(uint8_t motorIndex, uint32_t now) {
  MotorRuntime& motor = motors[motorIndex];
  if (motor.phase == MOTOR_IDLE || controllerFault) {
    return;
  }
  if (processPhysicalStop()) {
    return;
  }

  bool rawClosed = digitalRead(limitPins[motorIndex]) == LOW;
  if (serviceClosingLimit(motorIndex, rawClosed, now) || controllerFault) {
    return;
  }
  if (motorIsOpening(motorIndex) && openLimitAsserted(motorIndex)) {
    stopAtOpenLimit(motorIndex);
    return;
  }
  serviceLimitReleaseGuard(motorIndex, rawClosed, now);
  if (controllerFault) {
    return;
  }

  AccelStepper& stepper = stepperFor(motorIndex);
  if (stepper.distanceToGo() == 0) {
    if (motor.phase == MOTOR_HOMING) {
      latchFault();
    } else if (!motor.limitReleasePending) {
      finishMotor(motorIndex);
    }
    return;
  }

  uint32_t timeout = 0;
  long maximumSteps = 0;
  if (motor.phase == MOTOR_HOMING) {
    timeout = DODMotorConfig::homeTimeoutMs[motorIndex];
    maximumSteps = DODMotorConfig::homeMaxSteps[motorIndex];
  } else if (motor.phase == MOTOR_OPENING) {
    timeout = DODMotorConfig::automaticOpenTimeoutMs[motorIndex];
    maximumSteps = DODMotorConfig::automaticOpenMaxSteps[motorIndex];
  } else if (motor.phase == MOTOR_JOGGING) {
    timeout = DODMotorConfig::jogTimeoutMs[motorIndex];
    maximumSteps = DODMotorConfig::jogMaxStepsPerEvent[motorIndex];
  }

  if (static_cast<uint32_t>(now - motor.motionStartedAt) >= timeout ||
      motor.motionSteps >= maximumSteps) {
    latchFault();
    return;
  }

  if (processPhysicalStop()) {
    return;
  }
  if (motorIsOpening(motorIndex) && openLimitAsserted(motorIndex)) {
    stopAtOpenLimit(motorIndex);
    return;
  }
  long previousPosition = stepper.currentPosition();
  callbackRestorePosition[motorIndex] = previousPosition;
  stepper.run();
  if (processPhysicalStop()) {
    return;
  }
  if (stepBlockedByLimit[motorIndex]) {
    stepBlockedByLimit[motorIndex] = false;
    motor.resumePhase = motor.phase;
    motor.phase = motor.phase == MOTOR_HOMING ? MOTOR_VERIFY_HOME : MOTOR_VERIFY_JOG;
    motor.limitLowStartedAt = millis();
    cancelSingleMotorTarget(motorIndex);
    return;
  }
  if (stepBlockedByOpenLimit[motorIndex]) {
    stopAtOpenLimit(motorIndex);
    return;
  }
  long currentPosition = stepper.currentPosition();
  if (currentPosition != previousPosition) {
    ++motor.motionSteps;
    if (motor.limitReleasePending) {
      ++motor.limitReleaseSteps;
    }
  }
  if (consumeWireTimeout()) {
    return;
  }
  if (controllerFault) {
    return;
  }

  if (stepper.distanceToGo() == 0 && !motor.limitReleasePending &&
      motor.phase != MOTOR_HOMING) {
    finishMotor(motorIndex);
  }
}

// Use a rollover-safe deadline; physical STOP cancels the pending close.
void serviceDelayedClose(uint32_t now) {
  if (!delayedClosePending ||
      static_cast<int32_t>(now - delayedCloseDeadline) < 0) {
    return;
  }
  if (processPhysicalStop() || controllerFault) {
    return;
  }
  delayedClosePending = false;
  resetButtonDecoder();
  startHoming();
}

void updateAutomaticOpeningState() {
  if (!automaticOpeningActive) {
    return;
  }
  if (motors[LEFT].phase != MOTOR_OPENING && motors[RIGHT].phase != MOTOR_OPENING) {
    automaticOpeningActive = false;
  }
}

// Changes made while motion is inhibited are sampled and discarded.
void updateKnobsWhenInhibited() {
  if (static_cast<uint32_t>(millis() - lastKnobSampleAt) <
      DODMotorConfig::knobSampleIntervalMs) {
    return;
  }
  for (uint8_t motorIndex = 0; motorIndex < MOTOR_COUNT; ++motorIndex) {
    knobBaseline[motorIndex] = analogRead(knobPins[motorIndex]);
    knobAccumulatedDelta[motorIndex] = 0;
  }
  lastKnobSampleAt = millis();
}

// Convert a knob change, not its absolute position, into a capped finite move.
bool calculateJogRequest(uint8_t motorIndex, int sample, long* steps, int8_t* direction) {
  long delta = static_cast<long>(sample) - knobBaseline[motorIndex];
  knobBaseline[motorIndex] = static_cast<uint16_t>(sample);
  if (delta == 0) {
    return false;
  }

  if (knobAccumulatedDelta[motorIndex] != 0 &&
      ((knobAccumulatedDelta[motorIndex] < 0) != (delta < 0))) {
    knobAccumulatedDelta[motorIndex] = delta;
  } else {
    knobAccumulatedDelta[motorIndex] += delta;
  }
  if (absoluteValue(knobAccumulatedDelta[motorIndex]) <
      DODMotorConfig::jogAdcDeadband) {
    return false;
  }

  int8_t knobDirection = knobAccumulatedDelta[motorIndex] > 0 ? 1 : -1;
  *direction = knobDirection * DODMotorConfig::jogKnobOpenPolarity[motorIndex] *
               DODMotorConfig::openDirection[motorIndex];
  int64_t scaled = static_cast<int64_t>(absoluteValue(knobAccumulatedDelta[motorIndex])) *
                   DODMotorConfig::jogStepsPerAdcMilli[motorIndex];
  int64_t calculatedSteps = scaled / 1000;
  if (calculatedSteps <= 0) {
    return false;
  }

  if (calculatedSteps > DODMotorConfig::jogMaxStepsPerEvent[motorIndex]) {
    *steps = DODMotorConfig::jogMaxStepsPerEvent[motorIndex];
  } else {
    *steps = static_cast<long>(calculatedSteps);
  }
  knobAccumulatedDelta[motorIndex] = 0;
  return true;
}

// Manual jogs can start only when both doors are idle and homed.
void serviceJogInputs() {
  uint32_t now = millis();
  if (static_cast<uint32_t>(now - lastKnobSampleAt) <
      DODMotorConfig::knobSampleIntervalMs) {
    return;
  }
  lastKnobSampleAt = now;

  int samples[MOTOR_COUNT];
  for (uint8_t motorIndex = 0; motorIndex < MOTOR_COUNT; ++motorIndex) {
    samples[motorIndex] = analogRead(knobPins[motorIndex]);
  }

  if (controllerFault || delayedClosePending || automaticOpeningActive || anyMotorMoving() ||
      !motors[LEFT].homed || !motors[RIGHT].homed) {
    for (uint8_t motorIndex = 0; motorIndex < MOTOR_COUNT; ++motorIndex) {
      knobBaseline[motorIndex] = static_cast<uint16_t>(samples[motorIndex]);
      knobAccumulatedDelta[motorIndex] = 0;
    }
    return;
  }

  long requestedSteps[MOTOR_COUNT] = {0, 0};
  int8_t requestedDirections[MOTOR_COUNT] = {0, 0};
  bool requests[MOTOR_COUNT] = {false, false};
  for (uint8_t motorIndex = 0; motorIndex < MOTOR_COUNT; ++motorIndex) {
    if (jogConfigurationValid(motorIndex)) {
      requests[motorIndex] = calculateJogRequest(motorIndex, samples[motorIndex],
                                                 &requestedSteps[motorIndex],
                                                 &requestedDirections[motorIndex]);
    } else {
      knobBaseline[motorIndex] = static_cast<uint16_t>(samples[motorIndex]);
      knobAccumulatedDelta[motorIndex] = 0;
    }
  }

  if (requests[LEFT] && requests[RIGHT] &&
      DODMotorConfig::recommendedUnconfirmedDiscardSimultaneousJogChanges) {
    return;
  }
  if (requests[LEFT]) {
    startJog(LEFT, requestedDirections[LEFT], requestedSteps[LEFT]);
  }
  if (requests[RIGHT] && !controllerFault) {
    startJog(RIGHT, requestedDirections[RIGHT], requestedSteps[RIGHT]);
  }
}

// Green means ready; red means busy or flashes when a fault is latched.
void updateIndicators(uint32_t now) {
  bool busy = controllerBusy();
  if (stopWasHeld) {
    digitalWrite(greenLedPin, LOW);
    digitalWrite(redLedPin, LOW);
  } else if (controllerFault) {
    if (static_cast<uint32_t>(now - lastFaultBlinkAt) >=
        DODMotorConfig::faultBlinkIntervalMs) {
      lastFaultBlinkAt = now;
      faultBlinkOn = !faultBlinkOn;
    }
    digitalWrite(greenLedPin, LOW);
    digitalWrite(redLedPin, faultBlinkOn ? HIGH : LOW);
  } else if (busy) {
    digitalWrite(greenLedPin, LOW);
    digitalWrite(redLedPin, HIGH);
  } else {
    digitalWrite(greenLedPin, HIGH);
    digitalWrite(redLedPin, LOW);
  }
}

void synchronizeBusyInputs() {
  bool busy = controllerBusy();
  if (busy != wasBusy) {
    resetKnobState(true);
    wasBusy = busy;
  }
}

#if DOD_LCD_ENABLED
// Convert a valid homed step estimate into tenths of a door degree.
bool estimateAngleTenths(uint8_t motorIndex, long* tenths) {
  long stepsPerDegreeMilli = DODMotorConfig::stepsPerDegreeMilli[motorIndex];
  if (!motors[motorIndex].homed ||
      !DODMotorConfig::openDirectionCommissioned[motorIndex] ||
      !validDirection(DODMotorConfig::openDirection[motorIndex]) ||
      stepsPerDegreeMilli <= 0) {
    return false;
  }
  int64_t openingSteps = static_cast<int64_t>(stepperFor(motorIndex).currentPosition()) *
                         DODMotorConfig::openDirection[motorIndex];
  if (openingSteps < 0) {
    return false;
  }
  int64_t value = openingSteps * 10000 / stepsPerDegreeMilli;
  if (value > LONG_MAX) {
    return false;
  }
  *tenths = static_cast<long>(value);
  return true;
}

// Show zero while a closed switch is asserted and unknown for unreferenced doors.
void updateDisplay() {
  bool leftRawClosed = digitalRead(limitPins[LEFT]) == LOW;
  bool rightRawClosed = digitalRead(limitPins[RIGHT]) == LOW;
  bool leftKnown = leftRawClosed;
  bool rightKnown = rightRawClosed;
  long leftTenths = 0;
  long rightTenths = 0;

  if (!leftRawClosed) {
    leftKnown = estimateAngleTenths(LEFT, &leftTenths);
  }
  if (!rightRawClosed) {
    rightKnown = estimateAngleTenths(RIGHT, &rightTenths);
  }

  display.show(leftKnown, leftTenths, rightKnown, rightTenths);
  uint32_t now = millis();
  if (static_cast<uint32_t>(now - lastDisplayProbeAt) >=
      DODMotorConfig::displayProbeIntervalMs) {
    if (stopInterruptIsPending()) {
      processPhysicalStop();
      return;
    }
    lastDisplayProbeAt = now;
    display.probe();
    if (!display.healthy()) {
      latchFault();
    }
    return;
  }

  if (static_cast<uint32_t>(now - lastDisplayServiceAt) >=
      DODMotorConfig::displayServiceIntervalMs) {
    if (stopInterruptIsPending()) {
      processPhysicalStop();
      return;
    }
    lastDisplayServiceAt = now;
    display.service();
    if (!display.healthy()) {
      latchFault();
    }
  }
}
#endif

}

// Initialize inputs and the shield, then cancel and release both motors at startup.
void setup() {
  pinMode(DOD_PIN_stopButton, INPUT);
  pinMode(leftLimitPin, INPUT_PULLUP);
  pinMode(rightLimitPin, INPUT_PULLUP);
  for (uint8_t motorIndex = 0; motorIndex < MOTOR_COUNT; ++motorIndex) {
    if (DODMotorConfig::openLimitSwitchEnabled[motorIndex]) {
      pinMode(openLimitPins[motorIndex], INPUT_PULLUP);
    }
  }
  pinMode(greenLedPin, OUTPUT);
  pinMode(redLedPin, OUTPUT);
  digitalWrite(greenLedPin, LOW);
  digitalWrite(redLedPin, LOW);

  attachInterrupt(digitalPinToInterrupt(DOD_PIN_stopButton),
                  physicalStopInterrupt, RISING);

  Wire.setWireTimeout(DODMotorConfig::i2cTimeoutUs, true);
  bool shieldStarted = motorShield.begin();
  Wire.setWireTimeout(DODMotorConfig::i2cTimeoutUs, true);

  releaseMotor(LEFT);
  releaseMotor(RIGHT);
  for (uint8_t motorIndex = 0; motorIndex < MOTOR_COUNT; ++motorIndex) {
    cancelMotorTarget(motorIndex);
    motors[motorIndex].phase = MOTOR_IDLE;
    motors[motorIndex].resumePhase = MOTOR_IDLE;
    motors[motorIndex].homed = false;
  }
  resetButtonDecoder();
  resetKnobState(true);
  wasBusy = false;

  if (!shieldStarted || Wire.getWireTimeoutFlag()) {
    Wire.clearWireTimeoutFlag();
    latchFault();
  }

#if DOD_LCD_ENABLED
  if (!controllerFault && !processPhysicalStop()) {
    display.begin();
    displayInitialized = true;
    bool stopActive = processPhysicalStop();
    if (!stopActive && !display.healthy()) {
      latchFault();
    }
  }
#endif

  processPhysicalStop();
  if (Wire.getWireTimeoutFlag()) {
    Wire.clearWireTimeoutFlag();
    latchFault();
  }
}

// Cooperatively service STOP before commands, motors, jogs, and display updates.
void loop() {
  uint32_t now = millis();
  bool stopActive = processPhysicalStop();

  if (!stopActive && !controllerFault && Wire.getWireTimeoutFlag()) {
    Wire.clearWireTimeoutFlag();
    latchFault();
  }

#if DOD_LCD_ENABLED
  if (!stopActive && !controllerFault && !displayInitialized) {
    display.begin();
    displayInitialized = true;
    stopActive = processPhysicalStop();
    if (!stopActive && !display.healthy()) {
      latchFault();
    }
  }
  if (!stopActive && !controllerFault && displayInitialized && !display.healthy()) {
    latchFault();
  }
#endif

  if (!stopActive && !controllerFault) {
    serviceDelayedClose(now);
    if (!processPhysicalStop() && !controllerFault) {
      pollButton();
    }
    if (!processPhysicalStop() && !controllerFault) {
      for (uint8_t motorIndex = 0; motorIndex < MOTOR_COUNT; ++motorIndex) {
        serviceMotor(motorIndex, millis());
        if (controllerFault || stopWasHeld) {
          break;
        }
      }
    }
    if (!processPhysicalStop() && !controllerFault) {
      updateAutomaticOpeningState();
      synchronizeBusyInputs();
      serviceJogInputs();
    }
  } else {
    updateKnobsWhenInhibited();
  }

  if (processPhysicalStop()) {
    updateKnobsWhenInhibited();
  }
  updateAutomaticOpeningState();
  synchronizeBusyInputs();
  updateIndicators(millis());

#if DOD_LCD_ENABLED
  if (displayInitialized) {
    processPhysicalStop();
    updateDisplay();
    if (!display.healthy()) {
      latchFault();
      updateIndicators(millis());
    }
  }
#endif

  if (Wire.getWireTimeoutFlag()) {
    Wire.clearWireTimeoutFlag();
    latchFault();
    updateIndicators(millis());
  }
}
