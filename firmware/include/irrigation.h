#pragma once
#include "models.h"

// Irrigation control layer. Owns the relay output and all safety rules:
// hysteresis, maximum runtime, cooldown, sensor-failure lockout and
// manual override. IrrigationTask calls update() on a fixed cadence.
namespace Irrigation {

void init();
void update(const SensorData& sensors);          // core decision step
void handleCommand(const CommandMsg& cmd);       // MQTT / local commands
void setPump(bool on, const char* reason);       // single relay exit point
void emergencyStop(const char* reason);          // immediate, unconditional
bool getState(IrrigationState& out);             // thread-safe snapshot
bool isPumpOn();

}  // namespace Irrigation
