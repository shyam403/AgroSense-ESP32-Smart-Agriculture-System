#pragma once
#include <Arduino.h>

// Converts raw ADC counts from the capacitive soil probe and the LDR divider
// into calibrated percentages. Pure functions (no hardware access) so the
// logic can be unit-tested on a host machine.
namespace Calibration {

// Maps a raw ADC count between dry/wet endpoints to 0..100 %.
int32_t soilMoisturePercent(int32_t rawAdc, int32_t adcDry, int32_t adcWet);

// Maps a raw LDR ADC count (inverted: bright light -> low voltage on the
// typical divider) to 0..100 % where 100 means maximum brightness.
int32_t lightPercent(int32_t rawAdc, int32_t adcDark, int32_t adcBright);

// Clamps a value into [lo, hi].
int32_t clampPercent(int32_t v);

}  // namespace Calibration
