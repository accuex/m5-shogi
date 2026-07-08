#include "GlassDraw.h"

#if defined(__clang__) && !defined(__XTENSA__)
// clangd 用スタブ実装 (ESP32 実機では GlassDraw.h のインライン版が使われる)

void GlassDraw::drawLine(int32_t, int32_t, int32_t, int32_t, uint16_t) {}
void GlassDraw::drawRect(int32_t, int32_t, int32_t, int32_t, uint16_t) {}
void GlassDraw::fillRect(int32_t, int32_t, int32_t, int32_t, uint16_t) {}
void GlassDraw::drawCircle(int32_t, int32_t, int32_t, uint16_t) {}
void GlassDraw::fillScreen(uint16_t) {}
void GlassDraw::setTextSize(uint8_t) {}
void GlassDraw::setTextColor(uint16_t, uint16_t) {}
void GlassDraw::setCursor(int32_t, int32_t) {}
void GlassDraw::print(const char*) {}
void GlassDraw::print(char) {}

#endif
