#pragma once
#include <stdint.h>

namespace feedback {
enum class Error { ok, calibration, disconnected, stale, strong, weak, missing,
                   invalid, range, tracking, home };
struct Calibration {
  int closedRaw, polarity, travel, countsPerStep, tolerance;
  uint32_t maxAgeMs;
};
struct Sample {
  bool connected;
  int status, raw;
  uint32_t timeMs;
};
struct Reading {
  Error error;
  int counts;
  // Consumers must check error before displaying an angle.
  float degrees() const { return counts * (360.0f / 4096); }
};

class Monitor {
  bool anchored = false;
  int origin = 0;
  long firstCommand = 0;
 public:
  Reading check(const Calibration& c, Sample s, uint32_t now, long commanded,
                bool confirmedClosed) {
    if (c.closedRaw < 0 || c.closedRaw > 4095 ||
        (c.polarity != 1 && c.polarity != -1) || c.countsPerStep <= 0 ||
        c.tolerance < 0 || c.travel <= c.tolerance || c.travel >= 2048 - c.tolerance ||
        !c.maxAgeMs || c.maxAgeMs > 0x7fffffffU) return {Error::calibration, 0};
    if (!s.connected || s.status < 0) return {Error::disconnected, 0};
    if (now - s.timeMs > c.maxAgeMs) return {Error::stale, 0};
    if (s.status & 0x08) return {Error::strong, 0};
    if (s.status & 0x10) return {Error::weak, 0};
    if (!(s.status & 0x20)) return {Error::missing, 0};
    if (s.raw < 0 || s.raw > 4095) return {Error::invalid, 0};
    // Shortest signed arc, valid for a calibrated door sweep below 180 degrees.
    int angle = ((c.polarity * (s.raw - c.closedRaw) + 6144) % 4096) - 2048;
    if (angle < -c.tolerance || angle > c.travel + c.tolerance) return {Error::range, 0};
    if (confirmedClosed && angle > c.tolerance) return {Error::home, 0};
    if (!anchored) {
      origin = angle;
      firstCommand = commanded;
      anchored = true;
    }
    const int64_t expected = origin + (int64_t(commanded) - firstCommand) * c.countsPerStep;
    if (expected < angle - c.tolerance || expected > angle + c.tolerance)
      return {Error::tracking, 0};
    return {Error::ok, angle};
  }
};
}
