#ifndef DOD_DISPLAY_H
#define DOD_DISPLAY_H

#include <Arduino.h>
#include <Wire.h>
#include <stdio.h>
#include <string.h>

#ifndef DOD_LCD_I2C_ADDRESS
#define DOD_LCD_I2C_ADDRESS 0x27
#endif

class DOD_Display {
 public:
  DOD_Display() {
    memset(desired, ' ', sizeof(desired));
    memset(shown, ' ', sizeof(shown));
  }

  void begin() {
    active = true;
    delay(50);
    writeNibble(0x30, false);
    delay(5);
    writeNibble(0x30, false);
    delayMicroseconds(150);
    writeNibble(0x30, false);
    delayMicroseconds(150);
    writeNibble(0x20, false);
    command(0x28);
    command(0x0c);
    command(0x06);
    command(0x01);
    delay(2);
    memset(shown, ' ', sizeof(shown));
  }

  void show(bool leftKnown, long leftTenths, bool rightKnown, long rightTenths) {
    formatLine(0, 'L', leftKnown, leftTenths);
    formatLine(1, 'R', rightKnown, rightTenths);
  }

  bool healthy() const {
    return active;
  }

  void probe() {
    if (!active) {
      return;
    }
    Wire.beginTransmission(DOD_LCD_I2C_ADDRESS);
    if (Wire.endTransmission() != 0) {
      active = false;
    }
  }

  void service() {
    if (!active) {
      return;
    }
    for (uint8_t index = 0; index < sizeof(desired); ++index) {
      if (desired[index] != shown[index]) {
        uint8_t address = index < 16 ? index : 0x40 + index - 16;
        command(0x80 | address);
        send(static_cast<uint8_t>(desired[index]), true);
        if (active) {
          shown[index] = desired[index];
        }
        return;
      }
    }
  }

 private:
  char desired[32];
  char shown[32];
  bool active = false;

  void formatLine(uint8_t row, char label, bool known, long tenths) {
    char line[17];
    if (known) {
      unsigned long magnitude = tenths < 0
          ? static_cast<unsigned long>(-(tenths + 1)) + 1
          : static_cast<unsigned long>(tenths);
      snprintf(line, sizeof(line), "%c: %s%lu.%lu%c", label,
               tenths < 0 ? "-" : "", magnitude / 10, magnitude % 10, 0xdf);
    } else {
      snprintf(line, sizeof(line), "%c: --", label);
    }
    size_t length = strlen(line);
    memset(desired + row * 16, ' ', 16);
    memcpy(desired + row * 16, line, length);
  }

  void command(uint8_t value) {
    send(value, false);
  }

  void send(uint8_t value, bool data) {
    writeNibble(value & 0xf0, data);
    writeNibble(value << 4, data);
    delayMicroseconds(50);
  }

  void writeNibble(uint8_t nibble, bool data) {
    uint8_t value = (nibble & 0xf0) | 0x08 | (data ? 0x01 : 0x00);
    writePort(value | 0x04);
    delayMicroseconds(1);
    writePort(value);
    delayMicroseconds(50);
  }

  void writePort(uint8_t value) {
    if (!active) {
      return;
    }
    Wire.beginTransmission(DOD_LCD_I2C_ADDRESS);
    Wire.write(value);
    if (Wire.endTransmission() != 0) {
      active = false;
    }
  }
};

#endif
