#pragma once
#include "models.h"

// Sensor layer. SensorTask (see task_manager) calls readAll() periodically;
// other tasks fetch a consistent snapshot through getData().
namespace Sensors {

void init();
// Performs one measurement cycle: averaged ADC reads, calibration,
// validation, moving-average filtering. Returns true if soil reading valid.
bool readAll();
// Thread-safe snapshot copy. Returns false if no sample yet.
bool getData(SensorData& out);
// True when the DHT22 has failed repeatedly or no sample exists yet.
bool hasFault();

}  // namespace Sensors
