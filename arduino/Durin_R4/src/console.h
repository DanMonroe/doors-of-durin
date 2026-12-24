#pragma once
#include <stdint.h>
#include <string.h>

namespace console {
enum State : uint8_t { unknown, idle, opening, closing, jogging, delayClose, stopped, fault };
enum Kind : uint8_t { status = 1, request, accepted, denied };
enum Reason : uint8_t { none, controller, reference, calibration, disconnected, stale,
                        strong, weak, missing, invalid, range, tracking, home };
constexpr uint16_t unavailable = 0xffff;
constexpr uint32_t timeoutMs = 500;
struct Snapshot {
  State state = unknown;
  uint16_t left = unavailable, right = unavailable; // tenths of degrees
  Reason reason = none;
  uint8_t door = 0; // 0 unspecified, 1 left, 2 right
};
struct Message {
  Kind kind = status;
  uint16_t sequence = 0;
  Snapshot data;
  uint8_t command = 0;
};
struct Frame { uint8_t bytes[16]; };
inline void put(uint8_t* p, uint16_t v) { p[0] = v >> 8; p[1] = v & 255; }
inline uint16_t get(const uint8_t* p) { return (uint16_t(p[0]) << 8) | p[1]; }
inline uint16_t checksum(const uint8_t* p, int n) {
  uint16_t crc = 0xffff;
  while (n--) {
    crc ^= uint16_t(*p++) << 8;
    for (int i = 0; i < 8; ++i)
      crc = (crc & 0x8000) ? (crc << 1) ^ 0x1021 : crc << 1;
  }
  return crc;
}
inline Frame encode(const Message& m) {
  Frame f{};
  auto p = f.bytes;
  p[0] = 0x44; p[1] = 0x52; p[2] = 1; p[3] = m.kind;
  put(p + 4, m.sequence);
  p[6] = m.data.state;
  put(p + 7, m.data.left); put(p + 9, m.data.right);
  p[11] = m.data.reason; p[12] = m.data.door; p[13] = m.command;
  put(p + 14, checksum(p, 14));
  return f;
}
inline bool angleValid(uint16_t a) { return a == unavailable || a <= 1800; }
inline bool decode(const Frame& f, Message& m) {
  const auto p = f.bytes;
  if (p[0] != 0x44 || p[1] != 0x52 || p[2] != 1 ||
      get(p + 14) != checksum(p, 14) || p[3] < status || p[3] > denied ||
      p[6] > fault || p[11] > home || p[12] > 2) return false;
  const auto l = get(p + 7), r = get(p + 9);
  if (!angleValid(l) || !angleValid(r)) return false;
  if (p[3] == status) {
    if (p[13] || (p[6] == fault) != (p[11] != none) || (p[12] && !p[11])) return false;
    if ((p[6] == fault || p[6] == stopped || p[6] == unknown) &&
        (l != unavailable || r != unavailable)) return false;
  } else if (p[6] || p[11] || p[12] || l != unavailable || r != unavailable) return false;
  m = {Kind(p[3]), get(p + 4), {State(p[6]), l, r, Reason(p[11]), p[12]}, p[13]};
  return true;
}
class Parser {
  Frame f{};
  uint8_t used = 0;
 public:
  bool feed(uint8_t b, Message& out) {
    f.bytes[used++] = b;
    if (used < sizeof f.bytes) return false;
    if (decode(f, out)) { used = 0; return true; }
    memmove(f.bytes, f.bytes + 1, sizeof f.bytes - 1);
    --used;
    return false;
  }
};
// Optional return channel. Only a read-only status request is supported.
inline bool reply(const Message& in, Message& out) {
  if (in.kind != request) return false;
  out = {in.command == 1 ? accepted : denied, in.sequence, {}, in.command};
  return true;
}
class Publisher {
  uint16_t next = 0;
  uint32_t last = 0;
  bool sent = false;
  State previous = unknown;
 public:
  bool poll(Snapshot s, uint32_t now, Frame& out, bool requested = false) {
    if (!requested && sent && previous == s.state && now - last < 100) return false;
    out = encode({status, next++, s, 0});
    previous = s.state;
    last = now;
    sent = true;
    return true;
  }
};
class Display {
  bool seen = false;
  uint16_t sequence = 0;
  uint32_t received = 0;
  Snapshot current{};
 public:
  bool online(uint32_t now) const { return seen && now - received < timeoutMs; }
  bool receive(const Message& m, uint32_t now) {
    if (m.kind != status) return false;
    uint16_t delta = m.sequence - sequence;
    if (seen && (!delta || (online(now) && delta >= 0x8000))) return false;
    seen = true;
    sequence = m.sequence;
    received = now;
    current = m.data;
    return true;
  }
  Snapshot view(uint32_t now) const { return online(now) ? current : Snapshot{}; }
};
}

console::Snapshot consoleSnapshot();
