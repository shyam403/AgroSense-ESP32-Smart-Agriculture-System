#include "calibration.h"
#include "config.h"

namespace Calibration {

int32_t clampPercent(int32_t v) {
  if (v < 0) return 0;
  if (v > 100) return 100;
  return v;
}

int32_t soilMoisturePercent(int32_t rawAdc, int32_t adcDry, int32_t adcWet) {
  if (adcDry == adcWet) return -1;  // degenerate calibration
  // Linear interpolation: dry -> 0 %, wet -> 100 %. Works for both inverted
  // (wet < dry, capacitive probes) and non-inverted sensors.
  float pct = 100.0f * (float)(rawAdc - adcDry) / (float)(adcWet - adcDry);
  return clampPercent((int32_t)(pct + 0.5f));
}

int32_t lightPercent(int32_t rawAdc, int32_t adcDark, int32_t adcBright) {
  if (adcDark == adcBright) return -1;
  float pct = 100.0f * (float)(rawAdc - adcDark) / (float)(adcBright - adcDark);
  return clampPercent((int32_t)(pct + 0.5f));
}

}  // namespace Calibration
