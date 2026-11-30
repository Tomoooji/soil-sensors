#pragma once

#include <math.h>

namespace SoilMoisture {
struct Calibration {
  int dry;
  int wet;
};

inline int percent(int rawValue, Calibration calibration) {
  if (calibration.dry == calibration.wet) {
    return -1;
  }

  const float scaled =
      (rawValue - calibration.dry) * 100.0f /
      (calibration.wet - calibration.dry);
  if (!isfinite(scaled)) {
    return -1;
  }
  if (scaled <= 0.0f) {
    return 0;
  }
  if (scaled >= 100.0f) {
    return 100;
  }
  return static_cast<int>(scaled + 0.5f);
}
}
