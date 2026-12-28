#include "mqtt_service.h"
#include "config.h"
#include "wifi_net.h"
#include "logger.h"
#include <PubSubClient.h>
#include <WiFi.h>
#include <ArduinoJson.h>
#include <math.h>
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"

namespace {
const char* TAG = "MQTT";
WiFiClient wifiClient;
PubSubClient client(wifiClient);
QueueHandle_t commandQueue = nullptr;
uint32_t lastConnectAttemptMs = 0;
uint32_t lastPublishMs = 0;
bool telemetryPending = true;

float round1(float v) { return isnan(v) ? 0.0f : roundf(v * 10.0f) / 10.0f; }

void enqueueCommand(CommandType type, int32_t value = 0) {
  CommandMsg cmd = {type, value};
  if (commandQueue &&
      xQueueSend(commandQueue, &cmd, pdMS_TO_TICKS(10)) != pdTRUE) {
    Logger::warn(TAG, "command queue full - dropped type=%d", (int)type);
  }
}

// Parses and VALIDATES a JSON command such as {"cmd":"pump_on"} or
// {"cmd":"set_threshold","value":40}. Unknown/malformed input is ignored.
void onMessage(char* topic, byte* payload, unsigned int length) {
  char text[160] = {0};
  const unsigned int n = length < sizeof(text) - 1 ? length : sizeof(text) - 1;
  memcpy(text, payload, n);
  text[n] = '\0';

  JsonDocument doc;
  if (deserializeJson(doc, text)) {
    Logger::warn(TAG, "invalid JSON on %s: %.80s", topic, text);
    return;
  }
  const char* cmd = doc["cmd"] | "";
  if (strcmp(cmd, "pump_on") == 0) enqueueCommand(CommandType::PUMP_ON_MANUAL);
  else if (strcmp(cmd, "pump_off") == 0) enqueueCommand(CommandType::PUMP_OFF_MANUAL);
  else if (strcmp(cmd, "auto") == 0) enqueueCommand(CommandType::SET_MODE_AUTO);
  else if (strcmp(cmd, "manual") == 0) enqueueCommand(CommandType::SET_MODE_MANUAL);
  else if (strcmp(cmd, "telemetry") == 0) enqueueCommand(CommandType::REQUEST_TELEMETRY);
  else if (strcmp(cmd, "sleep") == 0) enqueueCommand(CommandType::ENTER_SLEEP);
  else if (strcmp(cmd, "set_threshold") == 0) {
    if (!doc["value"].is<int>()) {
      Logger::warn(TAG, "set_threshold without integer value - ignored");
      return;
    }
    const int32_t v = doc["value"].as<int32_t>();
    if (v < 0 || v > 100) {
      Logger::warn(TAG, "set_threshold out of range (%ld) - ignored", (long)v);
      return;
    }
    enqueueCommand(CommandType::SET_THRESHOLD, v);
  } else {
    Logger::warn(TAG, "unknown command '%s' - ignored", cmd);
  }
}

void publishStatus() {
  if (!client.connected()) return;
  client.publish(Config::TOPIC_STATUS,
                 "{\"device\":\"agrosense-esp32\",\"online\":true,\"fw\":\"1.0.0\"}",
                 true);  // retained Last-Will style status
}

bool ensureConnected() {
  if (client.connected()) return true;
  const uint32_t now = millis();
  if ((now - lastConnectAttemptMs) < 3000UL) return false;  // rate-limit retries
  lastConnectAttemptMs = now;
  client.setServer(MQTT_BROKER_HOST, MQTT_BROKER_PORT);
  client.setCallback(onMessage);
  client.setBufferSize(512);
  char clientId[40];
  snprintf(clientId, sizeof(clientId), "%s-%08lX", Config::DEVICE_ID,
           (unsigned long)(ESP.getEfuseMac() >> 32));  // unique per-device suffix
  const bool ok = client.connect(clientId, MQTT_USERNAME, MQTT_PASSWORD,
                                 Config::TOPIC_STATUS, 0, true,
                                 "{\"device\":\"agrosense-esp32\",\"online\":false}");
  if (ok) {
    client.subscribe(Config::TOPIC_COMMAND);
    publishStatus();
    WifiNet::setMqttConnected(true);
    WifiNet::onMqttReconnectCounted();
    Logger::info(TAG, "connected to %s:%d, subscribed %s", MQTT_BROKER_HOST,
                 (int)MQTT_BROKER_PORT, Config::TOPIC_COMMAND);
  } else {
    WifiNet::setMqttConnected(false);
    Logger::warn(TAG, "connect failed rc=%d - retry in 3s", client.state());
  }
  return ok;
}

void publishTelemetry(const SensorData& s, const IrrigationState& irr) {
  JsonDocument doc;
  doc["device"] = Config::DEVICE_ID;
  doc["temperature"] = round1(s.temperatureC);
  doc["humidity"] = round1(s.humidityPct);
  doc["soilMoisture"] = s.soilMoisture;
  doc["light"] = s.lightPct;
  doc["pump"] = boolToOnOff(irr.pumpOn);
  doc["mode"] = modeToString(irr.mode);
  doc["threshold"] = irr.thresholdPct;
  doc["uptime"] = (uint32_t)(millis() / 1000);
  doc["dhtValid"] = s.dhtValid;
  doc["soilValid"] = s.soilValid;
  char out[384];
  const size_t len = serializeJson(doc, out, sizeof(out));
  if (client.publish(Config::TOPIC_TELEMETRY, out, len)) {
    lastPublishMs = millis();
    telemetryPending = false;
  }
}
}  // namespace

namespace MqttSvc {

void init() {
  commandQueue = xQueueCreate(16, sizeof(CommandMsg));
  client.setServer(MQTT_BROKER_HOST, MQTT_BROKER_PORT);
  client.setKeepAlive(30);
  Logger::info(TAG, "initialised broker=%s:%d topics telemetry=%s command=%s",
               MQTT_BROKER_HOST, (int)MQTT_BROKER_PORT,
               Config::TOPIC_TELEMETRY, Config::TOPIC_COMMAND);
}

void update(const SensorData& s, const IrrigationState& irr) {
  if (!WifiNet::isWifiConnected()) {
    if (client.connected()) client.disconnect();
    WifiNet::setMqttConnected(false);
    return;
  }
  if (!ensureConnected()) return;
  client.loop();
  if (telemetryPending ||
      (millis() - lastPublishMs) >= Config::MQTT_PUBLISH_PERIOD_MS) {
    publishTelemetry(s, irr);
  }
}

bool isConnected() { return client.connected(); }

bool pollCommand(CommandMsg& out) {
  return commandQueue &&
         xQueueReceive(commandQueue, &out, pdMS_TO_TICKS(0)) == pdTRUE;
}

void publishEvent(const char* event, const char* detail) {
  if (!client.connected()) return;
  JsonDocument doc;
  doc["device"] = Config::DEVICE_ID;
  doc["event"] = event;
  doc["detail"] = detail;
  doc["uptime"] = (uint32_t)(millis() / 1000);
  char out[256];
  client.publish(Config::TOPIC_EVENT, out, serializeJson(doc, out, sizeof(out)));
}

bool telemetryDue() { return telemetryPending; }
void markTelemetrySent() {
  telemetryPending = true;  // request an immediate publish next update()
  lastPublishMs = 0;
}

}  // namespace MqttSvc
