#pragma once

// GlassDraw — LovyanGFX / M5Canvas への描画 API を統一する薄いアダプタ。
// clangd (ホスト IDE) 向けスタブと ESP32 実機向けインライン実装を切り替える。

#include <stdint.h>

#if defined(__clang__) && !defined(__XTENSA__)
// IDE / clangd 用スタブ (実機ではコンパイルされない)
#ifndef BLACK
#define BLACK 0
#endif
#ifndef WHITE
#define WHITE 1
#endif

class GlassDraw {
 public:
  template <typename Display>
  explicit GlassDraw(Display&) {}

  void drawLine(int32_t x0, int32_t y0, int32_t x1, int32_t y1, uint16_t color);
  void drawRect(int32_t x, int32_t y, int32_t w, int32_t h, uint16_t color);
  void fillRect(int32_t x, int32_t y, int32_t w, int32_t h, uint16_t color);
  void drawCircle(int32_t x, int32_t y, int32_t r, uint16_t color);
  void fillScreen(uint16_t color);
  void setTextSize(uint8_t size);
  void setTextColor(uint16_t fg, uint16_t bg);
  void setCursor(int32_t x, int32_t y);
  void print(const char* text);
  void print(char ch);
};

#else

#include <M5GFX.h>

class GlassDraw {
 public:
  explicit GlassDraw(LovyanGFX& display) : display_(display) {}

  void drawLine(int32_t x0, int32_t y0, int32_t x1, int32_t y1, uint16_t color) {
    display_.drawLine(x0, y0, x1, y1, color);
  }

  void drawRect(int32_t x, int32_t y, int32_t w, int32_t h, uint16_t color) {
    display_.drawRect(x, y, w, h, color);
  }

  void fillRect(int32_t x, int32_t y, int32_t w, int32_t h, uint16_t color) {
    display_.fillRect(x, y, w, h, color);
  }

  void drawCircle(int32_t x, int32_t y, int32_t r, uint16_t color) {
    display_.drawCircle(x, y, r, color);
  }

  void fillScreen(uint16_t color) { display_.fillScreen(color); }

  void setTextSize(uint8_t size) { display_.setTextSize(size); }

  void setTextColor(uint16_t fg, uint16_t bg) { display_.setTextColor(fg, bg); }

  void setCursor(int32_t x, int32_t y) { display_.setCursor(x, y); }

  void print(const char* text) { display_.print(text); }

  void print(char ch) { display_.print(ch); }

 private:
  LovyanGFX& display_;
};

#endif
