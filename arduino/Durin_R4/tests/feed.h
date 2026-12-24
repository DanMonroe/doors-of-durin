#pragma once
#include "../src/feedback.h"
#ifndef DURIN_HOST
#error Synthetic encoder calibration is for host tests only
#endif
namespace fixture {
using namespace feedback;
inline constexpr Calibration calibration[2] = {
  {4090, 1, 1000, 10, 15, 25}, {4, -1, 1000, 10, 15, 25}
};
inline Sample sample[2] = {};
inline Reading reading[2] = {{Error::disconnected, 0}, {Error::disconnected, 0}};
inline int failedDoor = -1;
}
