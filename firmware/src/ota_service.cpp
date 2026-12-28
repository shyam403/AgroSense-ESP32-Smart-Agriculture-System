#include "ota_service.h"
#include "config.h"
#include "logger.h"
#include <ArduinoOTA.h>

namespace {
const char* TAG = "OTA";
bool started = false;
}

namespace OtaSvc {

void init() {
  ArduinoOTA.setHostname(OTA_HOSTNAME);
  ArduinoOTA.setPassword(OTA_PASSWORD);
  ArduinoOTA.onStart([]() {
    Logger::info(TAG, "update started (%s)", ArduinoOTA.getCommand() == U_FLASH
                                              ? "firmware" : "filesystem");
  });
  ArduinoOTA.onEnd([]() { Logger::info(TAG, "update complete - rebooting"); });
  ArduinoOTA.onProgress([](unsigned int done, unsigned int total) {
    Logger::info(TAG, "progress %u/%u (%u%%)", done, total,
                 total ? (done * 100 / total) : 0);
  });
  ArduinoOTA.onError([](ota_error_t error) {
    Logger::error(TAG, "error %u", (unsigned)error);
  });
  ArduinoOTA.begin();
  started = true;
  Logger::info(TAG, "ready hostname=%s (use IDE/PlatformIO OTA upload)", OTA_HOSTNAME);
}

void handle() {
  if (started) ArduinoOTA.handle();
}

}  // namespace OtaSvc
