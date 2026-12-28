#pragma once

// FreeRTOS task layer. Creates and pins all application tasks:
//   SensorTask    (core 1) - samples sensors every 2 s
//   IrrigationTask(core 1) - relay decisions every 500 ms, drains MQTT queue
//   DisplayTask   (core 0) - OLED page rotation every 500 ms
//   NetworkTask   (core 0) - WiFi state machine + OTA handle every 1 s
//   MQTTTask      (core 0) - PubSubClient loop + telemetry publish
// Tasks communicate only through the module snapshot APIs (mutex-protected)
// and the MQTT command queue, so no task ever blocks another's timing.
namespace TaskManager {
void startAll();
}
