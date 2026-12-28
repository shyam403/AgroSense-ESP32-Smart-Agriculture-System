#pragma once
#include <Arduino.h>

// Power management: long-press button (or MQTT "sleep") enters deep sleep
// after shutting the pump, display and network down safely. Wake sources:
// ext0 GPIO button (GPIO33) and a 5-minute RTC timer. On boot the wake
// cause is reported on Serial so behaviour is verifiable in Wokwi/logs.
namespace PowerMgr {
constexpr uint64_t DEEP_SLEEP_TIMER_DEFAULT = 300ULL * 1000000ULL;
void init();
void reportWakeCause();
bool sleepRequestedByButton();  // debounced long-press detection
[[noreturn]] void enterDeepSleep(uint64_t timerUs = DEEP_SLEEP_TIMER_DEFAULT);
}
