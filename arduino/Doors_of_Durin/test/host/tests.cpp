#include <cstdlib>
#include <iostream>
#include <string>

#include "Arduino.h"
#include "Wire.h"
#include "Adafruit_MotorShield.h"
#include "AccelStepper.h"

void setup();
void loop();

namespace {

constexpr int stopPin = 2;
constexpr int leftLimitPin = 12;
constexpr int rightLimitPin = 11;
constexpr int leftOpenLimitPin = 3;
constexpr int rightOpenLimitPin = 4;
constexpr int buttonPin = A0;
constexpr int leftKnobPin = A1;
constexpr int rightKnobPin = A2;
constexpr int neutralAdc = 1023;
constexpr int closeAdc = 340;
constexpr int openAdc = 520;

void require(bool condition, const std::string& message) {
  if (!condition) {
    std::cerr << "FAIL: " << message << "\n";
    std::exit(1);
  }
}

long steps(size_t motor) {
  return Adafruit_MotorShield::instance->motors[motor].stepCount;
}

long signedSteps(size_t motor) {
  return Adafruit_MotorShield::instance->motors[motor].signedSteps;
}

long releases(size_t motor) {
  return Adafruit_MotorShield::instance->motors[motor].releaseCount;
}

long position(size_t motor) {
  return AccelStepper::at(motor)->currentPosition();
}

void tick(uint32_t milliseconds = 1) {
  for (uint32_t elapsed = 0; elapsed < milliseconds; ++elapsed) {
    FakeArduino::advance();
    loop();
  }
}

void initialize(bool leftClosed = false, bool rightClosed = false,
                bool stopHeld = false, int button = neutralAdc) {
  FakeArduino::reset();
  AccelStepper::resetAll();
  Adafruit_MotorShield::instance->reset();
  Wire.reset();
  FakeArduino::setDigital(stopPin, stopHeld ? HIGH : LOW);
  FakeArduino::setDigital(leftLimitPin, leftClosed ? LOW : HIGH);
  FakeArduino::setDigital(rightLimitPin, rightClosed ? LOW : HIGH);
  FakeArduino::setDigital(leftOpenLimitPin, LOW);
  FakeArduino::setDigital(rightOpenLimitPin, LOW);
  FakeArduino::setAnalog(buttonPin, button);
  FakeArduino::setAnalog(leftKnobPin, 300);
  FakeArduino::setAnalog(rightKnobPin, 300);
  setup();
}

void neutralizeButtons() {
  FakeArduino::setAnalog(buttonPin, neutralAdc);
  tick(50);
}

void pressButton(int value) {
  FakeArduino::setAnalog(buttonPin, value);
  tick(41);
}

void sendButton(int value) {
  neutralizeButtons();
  pressButton(value);
}

void homeAtClosedLimits() {
  initialize(true, true);
  sendButton(closeAdc);
  tick(20);
  require(position(0) == 0 && position(1) == 0, "closed switches establish zero independently");
  require(releases(0) > 0 && releases(1) > 0, "homed motors are released");
  FakeArduino::setDigital(leftLimitPin, HIGH);
  FakeArduino::setDigital(rightLimitPin, HIGH);
  neutralizeButtons();
}

void caseBootInputs() {
  initialize(false, false, false, closeAdc);
  tick(150);
  require(steps(0) == 0 && steps(1) == 0, "boot-time button state is discarded");
  require(releases(0) > 0 && releases(1) > 0, "boot releases both shield motors");
  neutralizeButtons();
  pressButton(closeAdc);
  tick(20);
  require(steps(0) > 0 && steps(1) > 0, "fresh post-neutral CLOSE is accepted");
}

void caseStopHeld() {
  initialize(false, false, true, closeAdc);
  tick(200);
  require(steps(0) == 0 && steps(1) == 0, "held STOP inhibits stale CLOSE");
  FakeArduino::setDigital(stopPin, LOW);
  tick(150);
  require(steps(0) == 0 && steps(1) == 0, "releasing STOP alone does not move");
  neutralizeButtons();
  pressButton(closeAdc);
  tick(20);
  require(steps(0) > 0 && steps(1) > 0, "new CLOSE after neutral re-arms motion");
}

void caseOpenRequiresHome() {
  initialize();
  sendButton(openAdc);
  require(steps(0) == 0 && steps(1) == 0, "OPEN before homing causes no steps");
  sendButton(closeAdc);
  tick(20);
  require(steps(0) > 0 && steps(1) > 0, "CLOSE starts homing after rejected OPEN");
}

void caseIndependentHomingAndBounce() {
  initialize();
  sendButton(closeAdc);
  tick(40);
  require(signedSteps(0) < 0 && signedSteps(1) > 0, "each motor homes in its configured direction");

  FakeArduino::setDigital(rightLimitPin, LOW);
  tick(1);
  long rightAtBounce = steps(1);
  tick(5);
  require(steps(1) == rightAtBounce, "raw closed-limit assertion inhibits closing immediately");

  FakeArduino::setDigital(rightLimitPin, HIGH);
  tick(20);
  require(steps(1) > rightAtBounce, "bounced switch resumes within the original homing move");
  FakeArduino::setDigital(rightLimitPin, LOW);
  tick(12);
  require(position(1) == 0, "stable right closed switch resets right estimate only");
  long leftBeforeRightIsolated = steps(0);
  tick(30);
  require(steps(0) > leftBeforeRightIsolated, "left continues homing after right completes");
  FakeArduino::setDigital(leftLimitPin, LOW);
  tick(12);
  require(position(0) == 0, "left independently establishes closed zero");
  require(releases(0) > 0 && releases(1) > 0, "each homed motor is released");
}

void caseAutomaticTargets() {
  homeAtClosedLimits();
  sendButton(openAdc);
  tick(1000);
  require(position(0) == 20, "left uses its synthetic absolute opening target");
  require(position(1) == -25, "right uses its independent synthetic absolute target");
  long leftCount = steps(0);
  long rightCount = steps(1);
  sendButton(openAdc);
  tick(100);
  require(steps(0) == leftCount && steps(1) == rightCount, "repeated OPEN does not accumulate travel");
  require(releases(0) > 0 && releases(1) > 0, "completed automatic moves release independently");
}

void caseCloseDuringOpenDelay() {
  homeAtClosedLimits();
  sendButton(openAdc);
  tick(40);
  require(steps(0) > 0 && steps(1) > 0, "OPEN begins both movements");
  sendButton(closeAdc);
  long stoppedLeft = steps(0);
  long stoppedRight = steps(1);
  require(releases(0) > 0 && releases(1) > 0, "CLOSE during OPEN immediately releases both motors");
  require(FakeArduino::outputValues[9] == HIGH && FakeArduino::outputValues[8] == LOW,
          "red busy LED remains on during close delay");
  tick(2998);
  require(steps(0) == stoppedLeft && steps(1) == stoppedRight, "no stepping before the 3-second deadline");
  require(FakeArduino::outputValues[9] == HIGH, "busy remains asserted through close delay");
  tick(1);
  require(steps(0) == stoppedLeft && steps(1) == stoppedRight, "deadline schedules but does not block or step immediately");
  tick(20);
  require(steps(0) > stoppedLeft && steps(1) > stoppedRight, "delayed CLOSE starts homing after 3 seconds");
}

void caseOpenDuringClosingStopsOnly() {
  initialize();
  sendButton(closeAdc);
  tick(20);
  require(steps(0) > 0 && steps(1) > 0, "CLOSE begins homing");
  sendButton(openAdc);
  long stoppedLeft = steps(0);
  long stoppedRight = steps(1);
  tick(3500);
  require(steps(0) == stoppedLeft && steps(1) == stoppedRight,
          "OPEN during closing stops without scheduling a later OPEN or CLOSE");
  require(releases(0) > 0 && releases(1) > 0, "OPEN during closing releases both motors");
}

void startDelayedClose() {
  homeAtClosedLimits();
  sendButton(openAdc);
  tick(40);
  sendButton(closeAdc);
}

void caseStopCancelsDelayedClose() {
  startDelayedClose();
  tick(100);
  FakeArduino::setDigital(stopPin, HIGH);
  require(FakeArduino::interruptHandler != nullptr, "physical STOP interrupt is attached");
  FakeArduino::interruptHandler();
  tick(1);
  long leftAtStop = steps(0);
  long rightAtStop = steps(1);
  tick(3500);
  FakeArduino::setDigital(stopPin, LOW);
  tick(100);
  require(steps(0) == leftAtStop && steps(1) == rightAtStop,
          "physical STOP during delay cancels pending CLOSE and release does not resume");
  require(releases(0) > 0 && releases(1) > 0, "STOP during delay releases both motors");
}

void caseStopWinsAtDelayDeadline() {
  startDelayedClose();
  tick(2998);
  long leftBeforeDeadline = steps(0);
  long rightBeforeDeadline = steps(1);
  FakeArduino::setDigital(stopPin, HIGH);
  FakeArduino::interruptHandler();
  tick(1);
  FakeArduino::setDigital(stopPin, LOW);
  tick(100);
  require(steps(0) == leftBeforeDeadline && steps(1) == rightBeforeDeadline,
          "physical STOP at delay expiry wins over delayed homing");
}

void caseBusyKnobChangesDiscarded() {
  homeAtClosedLimits();
  sendButton(openAdc);
  tick(40);
  FakeArduino::setAnalog(leftKnobPin, 500);
  tick(1000);
  long completedSteps = steps(0);
  require(position(0) == 20, "automatic opening completes despite busy-time knob turn");
  tick(100);
  require(steps(0) == completedSteps, "busy-time knob change is discarded rather than replayed");
}

void caseFiniteJogAndClosingLimit() {
  homeAtClosedLimits();
  tick(100);
  require(steps(0) == 0 && steps(1) == 0, "stationary knobs never jog");
  FakeArduino::setAnalog(leftKnobPin, 400);
  tick(150);
  require(position(0) == 7 && position(1) == 0, "left knob produces one capped finite open jog");
  long jogSteps = steps(0);
  tick(100);
  require(steps(0) == jogSteps, "stationary off-center knob does not retrigger jogs");

  FakeArduino::setAnalog(leftKnobPin, 300);
  for (int attempt = 0; attempt < 150 && position(0) > 5; ++attempt) tick();
  require(position(0) == 5, "opposite knob movement starts a finite closing jog");
  FakeArduino::setDigital(leftLimitPin, LOW);
  tick(12);
  require(position(0) == 0, "closing jog stops and zeros at its closed limit");
  require(position(1) == 0, "left jog remains independent of right door");
}

void caseOpenLimitBehavior() {
  homeAtClosedLimits();
  FakeArduino::setDigital(leftOpenLimitPin, HIGH);
  sendButton(openAdc);
  tick(1000);
#if DOD_LEFT_OPEN_LIMIT_ENABLED
  require(steps(0) == 0, "enabled left HIGH/tripped-or-disconnected open limit stops OPEN");
  require(position(1) == -25, "right automatic target completes independently of left limit");
#else
  require(position(0) == 20 && position(1) == -25,
          "disabled optional open limit is ignored and targets remain independent");
#endif
}

void caseEnabledOpenLimitJog() {
  homeAtClosedLimits();
  FakeArduino::setAnalog(leftKnobPin, 400);
  tick(150);
  require(position(0) == 7, "opening jog reaches a synthetic position before limit test");
  FakeArduino::setDigital(leftOpenLimitPin, HIGH);
  FakeArduino::setAnalog(leftKnobPin, 450);
  tick(150);
  require(position(0) == 7, "enabled open limit inhibits an opening jog");
  FakeArduino::setAnalog(leftKnobPin, 350);
  tick(100);
  require(position(0) == 0, "enabled open limit does not prevent closing away from the switch");
}

void caseHomingTimeout() {
  initialize();
  sendButton(closeAdc);
  tick(10000);
  long leftAtTimeout = steps(0);
  long rightAtTimeout = steps(1);
  tick(100);
  require(steps(0) == leftAtTimeout && steps(1) == rightAtTimeout,
          "homing timeout latches fault and prevents further steps");
  require(releases(0) > 0 && releases(1) > 0, "homing timeout attempts release on both motors");
  require(FakeArduino::outputValues[8] == LOW, "fault never indicates green ready");
}

void caseShieldInitializationFailure() {
  FakeArduino::reset();
  AccelStepper::resetAll();
  Adafruit_MotorShield::instance->reset();
  Adafruit_MotorShield::beginResult = false;
  setup();
  tick(100);
  require(steps(0) == 0 && steps(1) == 0, "shield initialization failure blocks motion");
  require(releases(0) > 0 && releases(1) > 0, "initialization failure still attempts release");
}

void caseProductionConfigDefaults() {
#if DOD_TEST_PRODUCTION_CONFIG
  initialize();
  tick(100);
  require(steps(0) == 0 && steps(1) == 0,
          "production uncalibrated defaults never step during startup");
  require(releases(0) > 0 && releases(1) > 0,
          "production uncalibrated defaults release both motors at boot");

  sendButton(closeAdc);
  require(steps(0) == 0 && steps(1) == 0,
          "CLOSE with production uncalibrated defaults never steps either motor");
  require(FakeArduino::outputValues[8] == LOW,
          "CLOSE with production uncalibrated defaults disables ready LED");
  tick(260);
  require(FakeArduino::outputValues[9] == LOW,
          "CLOSE with production uncalibrated defaults enters blinking fault state");
  tick(260);
  require(FakeArduino::outputValues[9] == HIGH,
          "uncalibrated CLOSE fault remains latched and blinks red");
  require(steps(0) == 0 && steps(1) == 0,
          "latched uncalibrated CLOSE fault prevents later motor steps");
#else
  require(false, "uncalibrated-config requires the production config build");
#endif
}

void dispatchCase(const std::string& name) {
  if (name == "boot-inputs") return caseBootInputs();
  if (name == "stop-held") return caseStopHeld();
  if (name == "open-requires-home") return caseOpenRequiresHome();
  if (name == "homing-bounce") return caseIndependentHomingAndBounce();
  if (name == "automatic-targets") return caseAutomaticTargets();
  if (name == "close-open-delay") return caseCloseDuringOpenDelay();
  if (name == "open-closing-stop") return caseOpenDuringClosingStopsOnly();
  if (name == "stop-cancels-delay") return caseStopCancelsDelayedClose();
  if (name == "stop-at-deadline") return caseStopWinsAtDelayDeadline();
  if (name == "busy-knob-discard") return caseBusyKnobChangesDiscarded();
  if (name == "finite-jog-limit") return caseFiniteJogAndClosingLimit();
  if (name == "open-limit") return caseOpenLimitBehavior();
  if (name == "open-limit-jog") return caseEnabledOpenLimitJog();
  if (name == "homing-timeout") return caseHomingTimeout();
  if (name == "shield-failure") return caseShieldInitializationFailure();
  if (name == "uncalibrated-config") return caseProductionConfigDefaults();
  require(false, "unknown case: " + name);
}

}

int main(int argc, char** argv) {
  if (argc != 2) {
    std::cerr << "usage: motor-tests CASE\n";
    return 2;
  }
  dispatchCase(argv[1]);
  std::cout << "PASS " << argv[1] << "\n";
}
