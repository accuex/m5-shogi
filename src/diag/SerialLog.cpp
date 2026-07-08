#include "SerialLog.h"

#include <Arduino.h>
#include <cstdarg>
#include <cstdio>
#include <cstring>

namespace diag {

namespace {

void writeSerial(const char* text) {
  if (text == nullptr) {
    return;
  }
  const size_t length = strlen(text);
  if (length == 0) {
    return;
  }
  Serial.write(reinterpret_cast<const uint8_t*>(text), length);
}

}  // namespace

void logLine(const char* text) { writeSerial(text); }

void logf(const char* fmt, ...) {
  char buffer[128];
  va_list args;
  va_start(args, fmt);
  vsnprintf(buffer, sizeof(buffer), fmt, args);
  va_end(args);
  writeSerial(buffer);
}

}  // namespace diag
