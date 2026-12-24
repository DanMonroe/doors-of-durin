// Isolated bench target. Share the Arduino IDE diagnostic without copying it.
#include <Arduino.h>
#if !defined(ARDUINO_UNOR4_WIFI) && !defined(ARDUINO_UNOWIFIR4)
#error Select Arduino UNO R4 WiFi
#endif
#include <Wire.h>
#include "../../../bench/DurinEncoders/DurinEncoders.ino"
