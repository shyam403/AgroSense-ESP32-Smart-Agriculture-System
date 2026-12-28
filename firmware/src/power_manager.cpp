#include "power_manager.h"
#include "config.h"
#include "irrigation.h"
#include "display.h"
#include "logger.h"
#include "esp_sleep.h"
#include "esp_bt.h"
#include <WiFi.h>

namespace {
const char* TAG = "POWER";
uint32_t pressedSinceMs = 0;
bool wasPressed = false;
}

namespace PowerMgr {

void init() {
  pinMode(Config::PIN_WAKE_BUTTON, INPUT_PULLUP);
}

void reportWakeCause() {
  const esp_sleep_wakeup_cause_t cause = esp_sleep_get_wakeup_cause();
  switch (cause) {
    case ESP_SLEEP_WAKEUP_EXT0:
      Logger::info(TAG, "woke by GPIO%d button (ext0)", Config::PIN_WAKE_BUTTON);
      break;
    case ESP_SLEEP_WAKEUP_TIMER:
      Logger::info(TAG, "woke by RTC timer");
      break;
    case ESP_SLEEP_WAKEUP_UNDEFINED:
      Logger::info(TAG, "cold boot / power-on reset");
      break;
    default:
      Logger::info(TAG, "wake cause=%d", (int)cause);
      break;
  }
}

bool sleepRequestedByButton() {
  const bool pressed = (digitalRead(Config::PIN_WAKE_BUTTON) == LOW);
  if (pressed && !wasPressed) pressedSinceMs = millis();
  wasPressed = pressed;
  return pressed && (millis() - pressedSinceMs) >= Config::BUTTON_SLEEP_HOLD_MS;
}

void enterDeepSleep(uint64_t timerUs) {
  Logger::warn(TAG, "entering deep sleep (timer=%llus)", timerUs / 1000000ULL);
  Irrigation::emergencyStop("entering-deep-sleep");  // pump OFF first
  Display::off();                                    // panel fully off
  WiFi.disconnect(true);
  WiFi.mode(WIFI_OFF);
  btStop();

  esp_sleep_enable_ext0_wakeup(GPIO_NUM_33, 0);      // button press -> wake
  if (timerUs > 0) esp_sleep_enable_timer_wakeup(timerUs);
  Serial.flush();
  esp_deep_sleep_start();
  // Unreachable unless deep sleep is unavailable in this environment.
  while (true) { delay(1000); }
}

}  // namespace PowerMgr
