#ifndef TEST_WIRE_H
#define TEST_WIRE_H

#include <stdint.h>

class FakeWireClass {
 public:
  void setWireTimeout(uint32_t, bool) {}
  bool getWireTimeoutFlag() const { return timeoutFlag; }
  void clearWireTimeoutFlag() { timeoutFlag = false; }
  void raiseTimeout() { timeoutFlag = true; }
  void reset() { timeoutFlag = false; }

 private:
  bool timeoutFlag = false;
};

inline FakeWireClass Wire;

#endif
