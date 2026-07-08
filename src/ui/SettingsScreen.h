#pragma once

// SettingsScreen — 音量調整・テスト音・戻るボタンの設定 UI。
// デバッグ画面右下の SET ボタンから遷移する。

#include <Arduino.h>
#include <M5Core2.h>

#include "../settings/VolumeSettings.h"

namespace ui {

enum class SettingsAction {
  None,
  VolumeDown,
  VolumeUp,
  TestSound,
  Back,
};

class SettingsScreen {
 public:
  void show() {
    draw(settings::volumePercent());
  }

  SettingsAction handleTap(int16_t x, int16_t y) const {
    if (hit(x, y, 24, 88, 96, 48)) {
      return SettingsAction::VolumeDown;
    }
    if (hit(x, y, 200, 88, 96, 48)) {
      return SettingsAction::VolumeUp;
    }
    if (hit(x, y, 60, 156, 200, 40)) {
      return SettingsAction::TestSound;
    }
    if (hit(x, y, 24, 200, 120, 36)) {
      return SettingsAction::Back;
    }
    return SettingsAction::None;
  }

  // デバッグ画面右下の歯車ボタン座標
  static constexpr int16_t kGearX = 268;
  static constexpr int16_t kGearY = 196;
  static constexpr int16_t kGearW = 52;
  static constexpr int16_t kGearH = 40;

  static bool isGearTap(int16_t x, int16_t y) {
    return hit(x, y, kGearX, kGearY, kGearW, kGearH);
  }

  static void drawGearButton() {
    M5.Lcd.fillRoundRect(kGearX, kGearY, kGearW, kGearH, 6, TFT_DARKGREY);
    M5.Lcd.drawRoundRect(kGearX, kGearY, kGearW, kGearH, 6, TFT_WHITE);
    M5.Lcd.setTextColor(TFT_WHITE, TFT_DARKGREY);
    M5.Lcd.setTextSize(1);
    M5.Lcd.setCursor(kGearX + 10, kGearY + 14);
    M5.Lcd.print("SET");
  }

 private:
  static bool hit(int16_t x, int16_t y, int16_t rx, int16_t ry, int16_t rw, int16_t rh) {
    return x >= rx && x < (rx + rw) && y >= ry && y < (ry + rh);
  }

  static void drawButton(int16_t x, int16_t y, int16_t w, int16_t h, const char* label, uint16_t fill) {
    M5.Lcd.fillRoundRect(x, y, w, h, 8, fill);
    M5.Lcd.drawRoundRect(x, y, w, h, 8, TFT_WHITE);
    M5.Lcd.setTextColor(TFT_WHITE, fill);
    M5.Lcd.setTextSize(2);
    const int16_t textX = x + (w - static_cast<int16_t>(strlen(label) * 12)) / 2;
    M5.Lcd.setCursor(textX, y + 12);
    M5.Lcd.print(label);
  }

  static void draw(uint8_t volumePercent) {
    M5.Lcd.fillScreen(TFT_BLACK);
    M5.Lcd.setTextColor(TFT_WHITE, TFT_BLACK);
    M5.Lcd.setTextSize(2);
    M5.Lcd.setCursor(72, 20);
    M5.Lcd.println("SETTINGS");

    M5.Lcd.setTextSize(2);
    M5.Lcd.setCursor(24, 52);
    M5.Lcd.printf("Volume %3u%%", volumePercent);

    drawButton(24, 88, 96, 48, "-", TFT_MAROON);
    drawButton(200, 88, 96, 48, "+", TFT_DARKGREEN);

    constexpr int16_t barX = 60;
    constexpr int16_t barY = 104;
    constexpr int16_t barW = 200;
    constexpr int16_t barH = 16;
    M5.Lcd.drawRect(barX, barY, barW, barH, TFT_WHITE);
    const int16_t fillW = static_cast<int16_t>((barW - 4) * volumePercent / 100);
    if (fillW > 0) {
      M5.Lcd.fillRect(barX + 2, barY + 2, fillW, barH - 4, TFT_GREEN);
    }

    drawButton(60, 156, 200, 40, "TEST", TFT_NAVY);
    drawButton(24, 200, 120, 36, "BACK", TFT_DARKGREY);

    M5.Lcd.setTextColor(TFT_LIGHTGREY, TFT_BLACK);
    M5.Lcd.setTextSize(1);
    M5.Lcd.setCursor(24, 176);
    M5.Lcd.printf("Step: %u%%", settings::kVolumeStepPercent);
  }
};

}  // namespace ui
