#include "task_manager.h"
#include "config.h"
#include "sensors.h"
#include "irrigation.h"
#include "display.h"
#include "wifi_net.h"
#include "mqtt_service.h"
#include "ota_service.h"
#include "power_manager.h"
#include "logger.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

namespace {
const char* TAG = "TASKS";
bool ledLevel = false;

void IRAM_ATTR sensorTask(void*) {
  TickType_t last = xTaskGetTickCount();
  for (;;) {
    Sensors::readAll();
    xTaskDelayUntil(&last, pdMS_TO_TICKS(Config::SENSOR_PERIOD_MS));
  }
}

void IRAM_ATTR irrigationTask(void*) {
  TickType_t last = xTaskGetTickCount();
  for (;;) {
    // Drain pending MQTT/local commands before the next decision step.
    CommandMsg cmd;
    while (MqttSvc::pollCommand(cmd)) {
      if (cmd.type == CommandType::REQUEST_TELEMETRY) {
        MqttSvc::markTelemetrySent();
      } else if (cmd.type == CommandType::ENTER_SLEEP) {
        Logger::warn(TAG, "deep sleep requested via MQTT command");
        PowerMgr::enterDeepSleep();
      } else {
        Irrigation::handleCommand(cmd);
      }
    }
    // Long-press on the wake button also starts safe shutdown.
    if (PowerMgr::sleepRequestedByButton()) {
      Logger::warn(TAG, "deep sleep requested: button long-press");
      PowerMgr::enterDeepSleep();
    }
    SensorData s;
    if (Sensors::getData(s)) Irrigation::update(s);
    xTaskDelayUntil(&last, pdMS_TO_TICKS(Config::IRRIGATION_PERIOD_MS));
  }
}

void IRAM_ATTR displayTask(void*) {
  TickType_t last = xTaskGetTickCount();
  for (;;) {
    SensorData s;
    IrrigationState irr;
    NetworkState net;
    Sensors::getData(s);
    Irrigation::getState(irr);
    WifiNet::getState(net);
    Display::showPage(s, irr, net);
    xTaskDelayUntil(&last, pdMS_TO_TICKS(Config::DISPLAY_PERIOD_MS));
  }
}

void IRAM_ATTR networkTask(void*) {
  TickType_t last = xTaskGetTickCount();
  for (;;) {
    WifiNet::update();
    OtaSvc::handle();
    // Status LED: solid ON when WiFi up, slow blink when down.
    ledLevel = WifiNet::isWifiConnected() ? true : !ledLevel;
    digitalWrite(Config::PIN_STATUS_LED, ledLevel ? HIGH : LOW);
    xTaskDelayUntil(&last, pdMS_TO_TICKS(Config::NETWORK_PERIOD_MS));
  }
}

void IRAM_ATTR mqttTask(void*) {
  TickType_t last = xTaskGetTickCount();
  for (;;) {
    SensorData s;
    IrrigationState irr;
    Sensors::getData(s);
    Irrigation::getState(irr);
    MqttSvc::update(s, irr);
    xTaskDelayUntil(&last, pdMS_TO_TICKS(Config::MQTT_PERIOD_MS));
  }
}
}  // namespace

namespace TaskManager {

void startAll() {
  pinMode(Config::PIN_STATUS_LED, OUTPUT);
  digitalWrite(Config::PIN_STATUS_LED, LOW);

  const BaseType_t a = xTaskCreatePinnedToCore(sensorTask, "SensorTask", 4096, nullptr, 3, nullptr, 1);
  const BaseType_t b = xTaskCreatePinnedToCore(irrigationTask, "IrrigationTask", 4096, nullptr, 3, nullptr, 1);
  const BaseType_t c = xTaskCreatePinnedToCore(displayTask, "DisplayTask", 6144, nullptr, 2, nullptr, 0);
  const BaseType_t d = xTaskCreatePinnedToCore(networkTask, "NetworkTask", 6144, nullptr, 2, nullptr, 0);
  const BaseType_t e = xTaskCreatePinnedToCore(mqttTask, "MQTTTask", 8192, nullptr, 2, nullptr, 0);
  Logger::info(TAG, "tasks created Sensor=%ld Irrigation=%ld Display=%ld Network=%ld MQTT=%ld",
               (long)a, (long)b, (long)c, (long)d, (long)e);
  Logger::info(TAG, "free heap at start: %u bytes", (unsigned)ESP.getFreeHeap());
}

}  // namespace TaskManager
