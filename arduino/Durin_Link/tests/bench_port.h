#pragma once
#include <cassert>
#include <cstring>
struct BenchPort {
  bool pending=false;
  int capacity=16;
  uint8_t bytes[16]{};
  int availableForWrite() const { return capacity; }
  void write(const uint8_t* data, size_t n) {
    assert(!pending && n==sizeof bytes);
    memcpy(bytes,data,n);
    pending=true;
  }
};
inline BenchPort Serial;
