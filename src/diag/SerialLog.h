#pragma once

// SerialLog — Serial (115200 baud) へのログ出力ラッパー。

namespace diag {

void logLine(const char* text);
void logf(const char* fmt, ...);

}  // namespace diag
