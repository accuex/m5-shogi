#pragma once

// IdleScreen — 待機中の Core2 LCD アトラクトアニメーション。
// レーダー風エフェクト + "PLACE PIECE" メッセージ。90 ms ごとにフレーム更新。

#include <Arduino.h>
#include <M5Core2.h>
#include <math.h>

namespace ui {

constexpr uint16_t kIdleGold = 0xFEA0;

class IdleScreen {
public:
  void begin() {
    sprite_.setColorDepth(16);
    sprite_.createSprite(320, 240);
    reset();
  }

  void reset() {
    frame_ = 0;
    lastTickMs_ = 0;
    drawFrame();
  }

  void tick(unsigned long nowMs) {
    if (lastTickMs_ != 0 && nowMs - lastTickMs_ < 90) {
      return;
    }
    lastTickMs_ = nowMs;
    ++frame_;
    drawFrame();
  }

private:
  TFT_eSprite sprite_{&M5.Lcd};
  uint8_t frame_ = 0;
  unsigned long lastTickMs_ = 0;

  void drawCornerPulse(int16_t inset) {
    const int16_t arm = 14;
    sprite_.drawLine(inset, inset, inset + arm, inset, kIdleGold);
    sprite_.drawLine(inset, inset, inset, inset + arm, kIdleGold);
    sprite_.drawLine(319 - inset, inset, 319 - inset - arm, inset, kIdleGold);
    sprite_.drawLine(319 - inset, inset, 319 - inset, inset + arm, kIdleGold);
    sprite_.drawLine(inset, 239 - inset, inset + arm, 239 - inset, kIdleGold);
    sprite_.drawLine(inset, 239 - inset, inset, 239 - inset - arm, kIdleGold);
    sprite_.drawLine(319 - inset, 239 - inset, 319 - inset - arm, 239 - inset,
                     kIdleGold);
    sprite_.drawLine(319 - inset, 239 - inset, 319 - inset, 239 - inset - arm,
                     kIdleGold);
  }

  void drawScanLine(uint8_t phase) {
    const int16_t y = static_cast<int16_t>((phase * 9) % 240);
    sprite_.drawFastHLine(24, y, 272, TFT_DARKGREY);
  }

  void drawFrame() {
    sprite_.fillSprite(TFT_BLACK);

    const uint8_t pulse = frame_ % 24;
    const int16_t inset = static_cast<int16_t>(pulse);
    drawCornerPulse(inset);
    if (pulse > 4) {
      drawCornerPulse(inset - 4);
    }

    drawScanLine(frame_);

    sprite_.drawCircle(160, 118, 34 + (frame_ % 6), TFT_NAVY);
    sprite_.drawCircle(160, 118, 24 + (frame_ % 4), TFT_DARKCYAN);

    const float angle = static_cast<float>(frame_) * 0.35f;
    const int16_t x2 = 160 + static_cast<int16_t>(cosf(angle) * 30);
    const int16_t y2 = 118 + static_cast<int16_t>(sinf(angle) * 30);
    sprite_.drawLine(160, 118, x2, y2, TFT_CYAN);

    sprite_.setTextColor(TFT_YELLOW, TFT_BLACK);
    sprite_.setTextSize(3);
    sprite_.setCursor(52, 36);
    sprite_.print("M5-SHOGI");

    sprite_.setTextColor(TFT_WHITE, TFT_BLACK);
    sprite_.setTextSize(2);
    sprite_.setCursor(88, 78);
    sprite_.print("SUMMON");

    sprite_.setTextColor(TFT_CYAN, TFT_BLACK);
    sprite_.setCursor(72, 108);
    sprite_.print("PLACE PIECE");

    const uint8_t dots = static_cast<uint8_t>((frame_ / 10) % 4);
    sprite_.setCursor(248, 108);
    for (uint8_t i = 0; i < dots; ++i) {
      sprite_.print('.');
    }

    const bool showReadyTagline = ((frame_ / 18) % 2) == 0;
    sprite_.setTextColor(kIdleGold, TFT_BLACK);
    sprite_.setTextSize(1);
    sprite_.setCursor(showReadyTagline ? 108 : 118, 150);
    if (showReadyTagline) {
      sprite_.print(">>> READY TO SUMMON <<<");
    } else {
      sprite_.print("=- YUNA ITO WORKS -=");
    }

    sprite_.setTextColor(TFT_DARKGREY, TFT_BLACK);
    sprite_.setTextSize(1);
    sprite_.setCursor(108, 214);
    sprite_.print("TAP FOR DEBUG / SET");
    sprite_.pushSprite(0, 0);
  }
};

} // namespace ui
