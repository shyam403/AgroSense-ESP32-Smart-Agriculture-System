// AgroSense ESP32 - Intelligent Smart Agriculture & Automated Irrigation
// Firmware entry point. Boots every module in a safe order (pump OFF first),
// then hands control to the FreeRTOS tasks in task_manager.cpp. The Arduino
// loop() is idle on purpose: all work happens in pinned tasks so irrigation
// continues even when WiFi/MQTT are unavailable.
#include <Arduino.h>
#include "config.h"
#include "logger.h"
#include "sensors.h"
#include "irrigation.h"
#include "display.h"
#include "wifi_net.h"
#include "mqtt_service.h"
#include "ota_service.h"
#include "power_manager.h"
#include "task_manager.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

void setup() {
  Logger::init(115200);
  delay(300);  // let the USB serial / Wokwi monitor attach
  Logger::info("BOOT", "AgroSense ESP32 v%s device=%s chip=%08lX",
               Config::FIRMWARE_VERSION, Config::DEVICE_ID,
               (unsigned long)(ESP.getEfuseMac() >> 32));

  PowerMgr::init();
  PowerMgr::reportWakeCause();

  Irrigation::init();   // relay driven OFF before anything else can run
  Sensors::init();
  Sensors::readAll();   // first sample available immediately at boot
  Display::init();
  WifiNet::init();
  MqttSvc::init();
  OtaSvc::init();

  TaskManager::startAll();
  Logger::info("BOOT", "all tasks running - irrigation is autonomous");
}

void loop() {
  vTaskDelay(pdMS_TO_TICKS(1000));  // application work lives in tasks
}
