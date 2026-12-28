#pragma once
#include <Arduino.h>

// Minimal structured serial logger. All modules log through these helpers so
// output format stays consistent and easy to grep in the serial monitor.
namespace Logger {
void init(uint32_t baud = 115200);
void info(const char* tag, const char* fmt, ...);
void warn(const char* tag, const char* fmt, ...);
void error(const char* tag, const char* fmt, ...);
}
