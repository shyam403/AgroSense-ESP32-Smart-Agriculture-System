#include "irrigation.h"
#include "config.h"
#include "calibration.h"
#include "logger.h"
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"

namespace {
const char* TAG = "IRRIGATION";
SemaphoreHandle_t mutex = nullptr;
IrrigationState state = {false, IrrigationMode::AUTO,
                         Config::IRRIGATION_THRESHOLD_DEFAULT,
                         0, 0, 0, 0, false, "boot"};

void driveRelay(bool on) {
  // RELAY_ACTIVE_LOW: many modules energise on LOW. Wokwi LED is active-high.
  const bool level = Config::RELAY_ACTIVE_LOW ? !on : on;
  digitalWrite(Config::PIN_RELAY, level ? HIGH : LOW);
}

void recordStop(IrrigationState& s, const char* reason) {
  s.pumpOn = false;
  s.lastPumpOffMs = millis();
  strncpy(s.lastStopReason, reason, sizeof(s.lastStopReason) - 1);
  s.lastStopReason[sizeof(s.lastStopReason) - 1] = '\0';
  driveRelay(false);
}
}  // namespace

namespace Irrigation {

void init() {
  mutex = xSemaphoreCreateMutex();
  pinMode(Config::PIN_RELAY, OUTPUT);
  driveRelay(false);  // pump OFF at boot - always safe
  Logger::info(TAG, "initialised, threshold=%d%% hysteresis=%d%% maxRun=%lus",
               state.thresholdPct, Config::IRRIGATION_HYSTERESIS,
               (unsigned long)(Config::PUMP_MAX_RUNTIME_MS / 1000));
}

void setPump(bool on, const char* reason) {
  if (xSemaphoreTake(mutex, pdMS_TO_TICKS(50)) != pdTRUE) return;
  if (on && !state.pumpOn) {
    state.pumpOn = true;
    state.pumpOnSinceMs = millis();
    driveRelay(true);
    Logger::info(TAG, "pump ON (%s)", reason);
  } else if (!on && state.pumpOn) {
    state.totalPumpOnMs += (millis() - state.pumpOnSinceMs);
    state.pumpCycles++;
    recordStop(state, reason);
    Logger::info(TAG, "pump OFF (%s) cycles=%lu totalOn=%lus",
                 reason, (unsigned long)state.pumpCycles,
                 (unsigned long)(state.totalPumpOnMs / 1000));
  }
  xSemaphoreGive(mutex);
}

void emergencyStop(const char* reason) { setPump(false, reason); }

void update(const SensorData& s) {
  if (xSemaphoreTake(mutex, pdMS_TO_TICKS(50)) != pdTRUE) return;
  const uint32_t now = millis();

  // Safety 1: sensor failure must never leave the pump running unattended.
  const bool sensorsBad = !s.soilValid || s.soilMoisture < 0;
  state.sensorFault = sensorsBad;
  if (sensorsBad && state.pumpOn) {
    state.totalPumpOnMs += (now - state.pumpOnSinceMs);
    state.pumpCycles++;
    recordStop(state, "sensor-failure");
    Logger::error(TAG, "pump stopped: sensor failure");
  }

  // Safety 2: hard runtime timeout applies in BOTH modes.
  if (state.pumpOn && (now - state.pumpOnSinceMs) >= Config::PUMP_MAX_RUNTIME_MS) {
    state.totalPumpOnMs += (now - state.pumpOnSinceMs);
    state.pumpCycles++;
    recordStop(state, "max-runtime-timeout");
    Logger::warn(TAG, "pump stopped: maximum runtime reached");
  }

  if (state.pumpOn || sensorsBad) {
    xSemaphoreGive(mutex);
    return;  // manual/auto decisions below only start the pump
  }

  // Cooldown: keep relay off for a minimum rest between cycles.
  if (state.lastPumpOffMs != 0 &&
      (now - state.lastPumpOffMs) < Config::PUMP_COOLDOWN_MS) {
    xSemaphoreGive(mutex);
    return;
  }

  if (state.mode == IrrigationMode::AUTO) {
    // Hysteresis: start below threshold, stop at threshold + band.
    if (s.soilMoisture < state.thresholdPct) {
      state.pumpOn = true;
      state.pumpOnSinceMs = now;
      driveRelay(true);
      Logger::info(TAG, "AUTO water: soil=%ld%% < threshold=%ld%%",
                   (long)s.soilMoisture, (long)state.thresholdPct);
    }
  }
  // MANUAL mode: pump only changes via handleCommand().
  xSemaphoreGive(mutex);

  // AUTO stop condition evaluated outside the start gate above.
  if (xSemaphoreTake(mutex, pdMS_TO_TICKS(50)) == pdTRUE) {
    if (state.pumpOn && state.mode == IrrigationMode::AUTO &&
        s.soilMoisture >= state.thresholdPct + Config::IRRIGATION_HYSTERESIS) {
      state.totalPumpOnMs += (now - state.pumpOnSinceMs);
      state.pumpCycles++;
      recordStop(state, "target-moisture-reached");
      Logger::info(TAG, "AUTO stop: soil=%ld%% >= %ld%%",
                   (long)s.soilMoisture,
                   (long)(state.thresholdPct + Config::IRRIGATION_HYSTERESIS));
    }
    xSemaphoreGive(mutex);
  }
}

void handleCommand(const CommandMsg& cmd) {
  switch (cmd.type) {
    case CommandType::PUMP_ON_MANUAL: {
      if (xSemaphoreTake(mutex, pdMS_TO_TICKS(50)) == pdTRUE) {
        const bool bad = state.sensorFault;
        xSemaphoreGive(mutex);
        if (bad) Logger::warn(TAG, "manual ON rejected: sensor fault");
        else setPump(true, "manual-command");
      }
      break;
    }
    case CommandType::PUMP_OFF_MANUAL:
      setPump(false, "manual-command");
      break;
    case CommandType::SET_MODE_AUTO:
      if (xSemaphoreTake(mutex, pdMS_TO_TICKS(50)) == pdTRUE) {
        state.mode = IrrigationMode::AUTO;
        xSemaphoreGive(mutex);
        Logger::info(TAG, "mode -> AUTO");
      }
      break;
    case CommandType::SET_MODE_MANUAL:
      if (xSemaphoreTake(mutex, pdMS_TO_TICKS(50)) == pdTRUE) {
        state.mode = IrrigationMode::MANUAL;
        xSemaphoreGive(mutex);
        Logger::info(TAG, "mode -> MANUAL");
      }
      break;
    case CommandType::SET_THRESHOLD: {
      const int32_t v = Calibration::clampPercent(cmd.value);
      if (xSemaphoreTake(mutex, pdMS_TO_TICKS(50)) == pdTRUE) {
        state.thresholdPct = v;
        xSemaphoreGive(mutex);
        Logger::info(TAG, "threshold -> %ld%%", (long)v);
      }
      break;
    }
    default:
      break;  // telemetry / sleep handled by their owners
  }
}

bool getState(IrrigationState& out) {
  if (!mutex) return false;
  bool ok = false;
  if (xSemaphoreTake(mutex, pdMS_TO_TICKS(50)) == pdTRUE) {
    out = state;
    ok = true;
    xSemaphoreGive(mutex);
  }
  return ok;
}

bool isPumpOn() {
  IrrigationState s;
  return getState(s) && s.pumpOn;
}

}  // namespace Irrigation
