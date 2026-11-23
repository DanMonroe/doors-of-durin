#ifndef DOD_MOTOR_CONTROL_CONFIG_H
#define DOD_MOTOR_CONTROL_CONFIG_H

// TEST-ONLY SYNTHETIC calibration for host simulation; never use on hardware.

#include <Arduino.h>

// Set to 1 to enable the optional, compatible I2C LCD.
#ifndef DOD_LCD_ENABLED
#define DOD_LCD_ENABLED 0
#endif

// Set to 1 only after wiring the left normally closed open-limit switch.
#ifndef DOD_LEFT_OPEN_LIMIT_ENABLED
#define DOD_LEFT_OPEN_LIMIT_ENABLED 0
#endif

// Set to 1 only after wiring the right normally closed open-limit switch.
#ifndef DOD_RIGHT_OPEN_LIMIT_ENABLED
#define DOD_RIGHT_OPEN_LIMIT_ENABLED 0
#endif

namespace DODMotorConfig {

// All two-element arrays are ordered {left door, right door}.
// Zero values and false commissioning flags keep motion disabled until calibrated.

// Set each flag only after verifying that door's closing direction.
constexpr bool closeDirectionCommissioned[2] = {true, true};
// Motor step direction when closing: -1 or 1; the initial values are unverified.
constexpr int8_t closeDirection[2] = {-1, 1};
// Set each flag only after verifying that door's opening direction.
constexpr bool openDirectionCommissioned[2] = {true, true};
// Motor step direction when opening: -1 or 1, opposite the closing direction.
constexpr int8_t openDirection[2] = {1, -1};
// Wire NC contacts from left D3/right D4 to GND; HIGH means tripped or disconnected.
constexpr bool openLimitSwitchEnabled[2] = {
    DOD_LEFT_OPEN_LIMIT_ENABLED != 0, DOD_RIGHT_OPEN_LIMIT_ENABLED != 0};
// Set each flag after verifying that knob's turning direction and jog settings.
constexpr bool jogDirectionCommissioned[2] = {true, true};
// 1 means increasing knob readings open the door; -1 means decreasing readings open it.
constexpr int8_t jogKnobOpenPolarity[2] = {1, 1};

// Maximum closing/homing speed, in motor steps per second.
constexpr long homeSpeedStepsPerSecond[2] = {100, 100};
// Closing/homing acceleration, in motor steps per second squared.
constexpr long homeAccelerationStepsPerSecondSquared[2] = {100, 100};
// Maximum motor steps allowed while seeking the closed limit.
constexpr long homeMaxSteps[2] = {100, 100};
// Maximum milliseconds allowed to reach and confirm the closed limit.
constexpr uint32_t homeTimeoutMs[2] = {10000, 10000};
// Milliseconds the closed-limit input must remain asserted to confirm home.
constexpr uint32_t limitStableMs = 10;

// Automatic opening angle in tenths of a door degree: 450 means 45.0 degrees.
constexpr long automaticOpenTenths[2] = {200, 250};
// Measured motor steps per door degree multiplied by 1,000.
constexpr long stepsPerDegreeMilli[2] = {1000, 1000};
// Maximum permitted opening position from closed, in motor steps; also bounds jogs.
constexpr long mechanicalMaxOpenSteps[2] = {100, 100};
// Maximum automatic opening target and movement budget, in motor steps.
constexpr long automaticOpenMaxSteps[2] = {100, 100};
// Maximum milliseconds allowed for an automatic opening move.
constexpr uint32_t automaticOpenTimeoutMs[2] = {10000, 10000};
// Maximum automatic opening speed, in motor steps per second.
constexpr long automaticOpenSpeedStepsPerSecond[2] = {100, 100};
// Automatic opening acceleration, in motor steps per second squared.
constexpr long automaticOpenAccelerationStepsPerSecondSquared[2] = {100, 100};

// Maximum milliseconds the closed limit may remain asserted while opening away from it.
constexpr uint32_t limitReleaseTimeoutMs[2] = {1000, 1000};
// Maximum motor steps allowed while waiting for the closed limit to release.
constexpr long limitReleaseMaxSteps[2] = {20, 20};

// Minimum accumulated change in knob ADC counts before requesting a jog.
constexpr long jogAdcDeadband = 5;
// Motor steps per knob ADC count multiplied by 1,000.
constexpr long jogStepsPerAdcMilli[2] = {1000, 1000};
// Maximum motor steps for one finite knob-requested jog.
constexpr long jogMaxStepsPerEvent[2] = {7, 7};
// Maximum milliseconds allowed for one jog.
constexpr uint32_t jogTimeoutMs[2] = {10000, 10000};
// Maximum jog speed, in motor steps per second.
constexpr long jogSpeedStepsPerSecond[2] = {100, 100};
// Jog acceleration, in motor steps per second squared.
constexpr long jogAccelerationStepsPerSecondSquared[2] = {100, 100};

// Milliseconds a button reading must remain stable before it is accepted.
constexpr uint16_t buttonDebounceMs = 40;
// Milliseconds between knob samples.
constexpr uint16_t knobSampleIntervalMs = 25;
// Minimum milliseconds between LCD character updates when the LCD is enabled.
constexpr uint16_t displayServiceIntervalMs = 20;
// Milliseconds between LCD communication checks when the LCD is enabled.
constexpr uint16_t displayProbeIntervalMs = 1000;
// Milliseconds between red LED toggles while a fault is latched.
constexpr uint16_t faultBlinkIntervalMs = 250;

// Inclusive ADC range for both OPEN and CLOSE buttons pressed.
constexpr int buttonBothMinAdc = 160;
constexpr int buttonBothMaxAdc = 280;
// Inclusive ADC range for CLOSE pressed alone.
constexpr int buttonCloseMinAdc = 290;
constexpr int buttonCloseMaxAdc = 390;
// Inclusive ADC range for OPEN pressed alone.
constexpr int buttonOpenMinAdc = 430;
constexpr int buttonOpenMaxAdc = 620;
// Minimum ADC reading treated as neither button pressed.
constexpr int buttonNeutralMinAdc = 850;

// Proposed policy: don't close a door already past its automatic opening target.
constexpr bool recommendedUnconfirmedLeaveDoorBeyondAutomaticTargetReleased = true;

// Proposed policy: discard simultaneous significant changes on both jog knobs.
constexpr bool recommendedUnconfirmedDiscardSimultaneousJogChanges = true;

// I2C bus timeout in microseconds; it cannot guarantee a physical motor-power cutoff.
constexpr uint32_t i2cTimeoutUs = 25000UL;

}

#endif
