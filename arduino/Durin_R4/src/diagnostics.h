#pragma once
#include "console.h"

namespace console {
// Optional companion to one v1 status. Levels are electrical, never motion inputs.
// Bits 0..3: left closed, left open, right closed, right open.
struct Diagnostics {
  uint8_t valid=0, raw=0, stable=0;
  uint16_t left=unavailable, right=unavailable; // uncalibrated 12-bit samples
  bool operator==(const Diagnostics& d) const {
    return valid==d.valid && raw==d.raw && stable==d.stable &&
           left==d.left && right==d.right;
  }
};

inline Frame diagnosticFrame(uint16_t seq, Diagnostics d) {
  Frame f{{0x44,0x52,2,5}};
  auto p=f.bytes;
  put(p+4,seq);
  p[6]=d.valid;
  p[7]=d.raw;
  p[8]=d.stable;
  put(p+9,d.left);
  put(p+11,d.right);
  put(p+14,checksum(p,14));
  return f;
}

inline bool decodeDiagnostics(const Frame& f, uint16_t seq, Diagnostics& out) {
  auto p=f.bytes;
  if (p[0]!=0x44 || p[1]!=0x52 || p[2]!=2 || p[3]!=5 || get(p+4)!=seq ||
      p[6]>15 || ((p[7]|p[8]) & ~p[6]) || p[13] || get(p+14)!=checksum(p,14))
    return false;
  auto l=get(p+9), r=get(p+11);
  if ((l>4095 && l!=unavailable) || (r>4095 && r!=unavailable)) return false;
  out={p[6],p[7],p[8],l,r};
  return true;
}
}
