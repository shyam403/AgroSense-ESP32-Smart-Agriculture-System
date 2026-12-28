#pragma once
#include "models.h"

// WiFi layer. NetworkTask calls update() every second; the function never
// blocks the irrigation loop - reconnects are attempted on a timer so the
// device keeps watering locally while the network is down.
// Named WifiNet (not Network) to avoid clashing with the global
// Arduino-ESP32 v3 `Network` manager object.
namespace WifiNet {

void init();
void update();                       // non-blocking state machine tick
bool isWifiConnected();
bool getState(NetworkState& out);    // wifi fields (mqtt filled by MqttSvc)
void setMqttConnected(bool connected);
void onMqttReconnectCounted();       // called by MQTT service

}  // namespace WifiNet
