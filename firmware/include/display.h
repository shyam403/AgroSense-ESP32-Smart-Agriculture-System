#pragma once
#include "models.h"

// SSD1306 OLED (128x64, I2C). DisplayTask rotates through pages so every
// required field is visible despite the small screen.
namespace Display {

void init();
bool isReady();
// Renders one page per call; call repeatedly to rotate pages.
void showPage(const SensorData& sensors, const IrrigationState& irrigation,
              const NetworkState& network);
void off();  // blank + sleep the panel (used before deep sleep)

}  // namespace Display
