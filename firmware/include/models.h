#pragma once
#include <Arduino.h>

// Shared data model for AgroSense. All FreeRTOS tasks exchange data through
// these structures; access is serialised by mutexes owned by each module.

enum class IrrigationMode : uint8_t { AUTO = 0, MANUAL = 1 };

enum class CommandType : uint8_t {
  NONE = 0,
  PUMP_ON_MANUAL,
  PUMP_OFF_MANUAL,
  SET_MODE_AUTO,
  SET_MODE_MANUAL,
  SET_THRESHOLD,
  REQUEST_TELEMETRY,
  ENTER_SLEEP
};

// A command received over MQTT (or locally) for the irrigation task.
struct CommandMsg {
  CommandType type;
  int32_t value;  // e.g. threshold percentage for SET_THRESHOLD
};

// Snapshot of all sensor readings published by SensorTask.
struct SensorData {
  float temperatureC;    // DHT22, degrees Celsius (NAN on error)
  float humidityPct;     // DHT22, %RH (NAN on error)
  int32_t soilMoisture;  // calibrated 0..100 %
  int32_t lightPct;      // calibrated 0..100 % (100 = bright)
  bool dhtValid;
  bool soilValid;
  bool lightValid;
  uint32_t sampleCount;  // monotonically increasing sample counter
  uint32_t lastUpdateMs; // millis() of last successful full sample
};

// Irrigation controller state (owned by IrrigationTask).
struct IrrigationState {
  bool pumpOn;
  IrrigationMode mode;
  int32_t thresholdPct;     // start watering below this moisture
  uint32_t pumpOnSinceMs;   // millis() when pump last started (0 = off)
  uint32_t lastPumpOffMs;   // millis() when pump last stopped
  uint32_t pumpCycles;      // completed watering cycles
  uint32_t totalPumpOnMs;   // accumulated pump-on time
  bool sensorFault;         // true when readings are invalid -> pump locked off
  char lastStopReason[40];  // human-readable reason for last stop
};

// Connection state shared with DisplayTask / MQTTTask.
struct NetworkState {
  bool wifiConnected;
  bool mqttConnected;
  int32_t rssiDbm;
  char ipAddress[16];
  uint32_t wifiReconnects;
  uint32_t mqttReconnects;
};

inline const char* modeToString(IrrigationMode m) {
  return (m == IrrigationMode::AUTO) ? "AUTO" : "MANUAL";
}
inline const char* boolToOnOff(bool v) { return v ? "ON" : "OFF"; }
