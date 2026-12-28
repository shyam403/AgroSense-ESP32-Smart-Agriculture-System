#include "logger.h"
#include <stdarg.h>

namespace Logger {

void init(uint32_t baud) { Serial.begin(baud); }

static void emit(const char* level, const char* tag, const char* fmt, va_list args) {
  Serial.printf("[%8lu][%s][%s] ", (unsigned long)millis(), level, tag);
  vprintf(fmt, args);
  Serial.println();
}

void info(const char* tag, const char* fmt, ...) {
  va_list a; va_start(a, fmt); emit("INFO ", tag, fmt, a); va_end(a);
}
void warn(const char* tag, const char* fmt, ...) {
  va_list a; va_start(a, fmt); emit("WARN ", tag, fmt, a); va_end(a);
}
void error(const char* tag, const char* fmt, ...) {
  va_list a; va_start(a, fmt); emit("ERROR", tag, fmt, a); va_end(a);
}

}  // namespace Logger
