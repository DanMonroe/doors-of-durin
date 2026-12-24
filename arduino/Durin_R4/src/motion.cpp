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

void setup() {
#ifndef DURIN_HOST
  Serial.begin(115200);
  analogReadResolution(10);
#endif
  motionSetup();
}

void loop() {
  motionLoop();
#ifndef DURIN_HOST
  static uint32_t lastReport = 0;
  const uint32_t now = millis();
  if (now - lastReport >= 500 && Serial && Serial.availableForWrite() >= 48) {
    lastReport = now;
    Serial.print("SIM L=");
    Serial.print(shieldMotors[LEFT]->signedSteps);
    Serial.print(" R=");
    Serial.print(shieldMotors[RIGHT]->signedSteps);
    Serial.print(" STOP=");
    Serial.print(stopWasHeld);
    Serial.print(" FAULT=");
    Serial.println(controllerFault);
  }
#endif
}
