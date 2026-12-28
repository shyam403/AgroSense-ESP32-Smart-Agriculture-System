#include "wifi_net.h"
#include "config.h"
#include "logger.h"
#include <WiFi.h>
#include <string.h>
#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"

namespace {
const char* TAG = "NETWORK";
SemaphoreHandle_t mutex = nullptr;
NetworkState state = {false, false, 0, "", 0, 0};
uint32_t lastAttemptMs = 0;
bool attempting = false;

void saveIp() {
  IPAddress ip = WiFi.localIP();
  snprintf(state.ipAddress, sizeof(state.ipAddress), "%u.%u.%u.%u",
           ip[0], ip[1], ip[2], ip[3]);
}
}  // namespace

namespace WifiNet {

void init() {
  mutex = xSemaphoreCreateMutex();
  WiFi.mode(WIFI_STA);
  WiFi.disconnect(true);
  WiFi.setAutoReconnect(false);  // we manage reconnects for autonomy
  attempting = true;
  lastAttemptMs = millis();
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  Logger::info(TAG, "STA connect requested for SSID '%s'", WIFI_SSID);
}

void update() {
  const bool connected = (WiFi.status() == WL_CONNECTED);
  if (xSemaphoreTake(mutex, pdMS_TO_TICKS(20)) == pdTRUE) {
    if (connected && !state.wifiConnected) {
      state.wifiConnected = true;
      state.rssiDbm = WiFi.RSSI();
      saveIp();
      Logger::info(TAG, "WiFi connected %s (%ld dBm)", state.ipAddress,
                   (long)state.rssiDbm);
    } else if (!connected && state.wifiConnected) {
      state.wifiConnected = false;
      state.ipAddress[0] = '\0';
      Logger::warn(TAG, "WiFi lost - local irrigation continues");
    } else if (connected) {
      state.rssiDbm = WiFi.RSSI();
    }
    xSemaphoreGive(mutex);
  }

  // Non-blocking retry: one attempt every WIFI_RECONNECT_MS while down.
  if (!connected && (millis() - lastAttemptMs) >= Config::WIFI_RECONNECT_MS) {
    lastAttemptMs = millis();
    attempting = true;
    WiFi.disconnect(false);
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
    if (xSemaphoreTake(mutex, pdMS_TO_TICKS(20)) == pdTRUE) {
      state.wifiReconnects++;
      xSemaphoreGive(mutex);
    }
    Logger::info(TAG, "WiFi reconnect attempt #%lu", (unsigned long)state.wifiReconnects);
  }
  (void)attempting;
}

bool isWifiConnected() { return WiFi.status() == WL_CONNECTED; }

bool getState(NetworkState& out) {
  if (!mutex) return false;
  bool ok = false;
  if (xSemaphoreTake(mutex, pdMS_TO_TICKS(50)) == pdTRUE) {
    out = state;
    ok = true;
    xSemaphoreGive(mutex);
  }
  return ok;
}

void setMqttConnected(bool connected) {
  if (mutex && xSemaphoreTake(mutex, pdMS_TO_TICKS(20)) == pdTRUE) {
    state.mqttConnected = connected;
    xSemaphoreGive(mutex);
  }
}

void onMqttReconnectCounted() {
  if (mutex && xSemaphoreTake(mutex, pdMS_TO_TICKS(20)) == pdTRUE) {
    state.mqttReconnects++;
    xSemaphoreGive(mutex);
  }
}

}  // namespace WifiNet
