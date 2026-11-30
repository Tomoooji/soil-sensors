#include <cassert>

#include "../src/remote-sense/Moisture.h"

int main() {
  const SoilMoisture::Calibration resistive{1200, 3600};
  assert(SoilMoisture::percent(1200, resistive) == 0);
  assert(SoilMoisture::percent(2400, resistive) == 50);
  assert(SoilMoisture::percent(3600, resistive) == 100);
  assert(SoilMoisture::percent(0, resistive) == 0);
  assert(SoilMoisture::percent(4095, resistive) == 100);

  const SoilMoisture::Calibration capacitive{2080, 1040};
  assert(SoilMoisture::percent(2080, capacitive) == 0);
  assert(SoilMoisture::percent(1560, capacitive) == 50);
  assert(SoilMoisture::percent(1040, capacitive) == 100);
  assert(SoilMoisture::percent(4095, capacitive) == 0);
  assert(SoilMoisture::percent(0, capacitive) == 100);
  assert(SoilMoisture::percent(1500, {1000, 1000}) == -1);
}
