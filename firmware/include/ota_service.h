#pragma once

// ArduinoOTA service. Hostname/password come from build flags (config.h).
// Requires the OTA-compatible dual partition layout in partitions.csv.
namespace OtaSvc {
void init();
void handle();  // call frequently from a task (non-blocking)
}
