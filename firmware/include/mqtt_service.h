#pragma once
#include "models.h"

// MQTT telemetry + command service (PubSubClient over WiFiClient).
// Topics are defined in config.h. Incoming commands are validated and placed
// on a FreeRTOS queue consumed by IrrigationTask - the MQTT callback itself
// never drives the relay directly.
namespace MqttSvc {

void init();
void update(const SensorData& sensors, const IrrigationState& irrigation);
bool isConnected();
bool pollCommand(CommandMsg& out);  // non-blocking queue receive
void publishEvent(const char* event, const char* detail);
bool telemetryDue();                // used by MQTTTask publish cadence
void markTelemetrySent();

}  // namespace MqttSvc
