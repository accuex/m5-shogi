#pragma once

// SdCardScreen — Core2 メイン LCD (320x240) に SD カードのカード画像を表示。
// JPG を優先し、無ければ PNG。成りモード時は 1xx ID を解決。

#include <Arduino.h>
#include <M5Core2.h>
#include <SD.h>

#include "../game/AssetPaths.h"
#include "../game/TagImageRegistry.h"

namespace ui {

class SdCardScreen {
 public:
  void setSdReady(bool ready) { sdReady_ = ready; }

  // タグに対応するカード画像を全画面表示。成功なら true。
  bool showCard(const game::TagImageEntry& entry, bool promoted) {
    M5.Lcd.fillScreen(BLACK);
    if (!sdReady_) {
      showLoadError("SD card not ready");
      return false;
    }

    char pathBuf[game::kAssetPathBufferSize]{};
    const bool strictNari = promoted && game::requiresStrictNariAssets(&entry);

    const char* jpgPath = game::resolveSlotAssetPath(entry.slot, game::kJpgSuffix, promoted, strictNari,
                                                     pathBuf, sizeof(pathBuf));
    if (jpgPath != nullptr && SD.exists(jpgPath)) {
      M5.Lcd.drawJpgFile(SD, jpgPath, 0, 0, 320, 240);
      return true;
    }

    const char* pngPath = game::resolveSlotAssetPath(entry.slot, game::kPngSuffix, promoted, strictNari,
                                                     pathBuf, sizeof(pathBuf));
    if (pngPath != nullptr && SD.exists(pngPath)) {
      M5.Lcd.drawPngFile(SD, pngPath, 0, 0, 320, 240);
      return true;
    }

    if (strictNari) {
      showLoadError("NARI image missing");
      M5.Lcd.setTextSize(1);
      M5.Lcd.setCursor(16, 150);
      game::buildSlotAssetPath(entry.slot, game::kAssetModeNari, game::kPngSuffix, pathBuf,
                               sizeof(pathBuf));
      M5.Lcd.println(pathBuf);
      return false;
    }

    showLoadError("Image not found on SD");
    M5.Lcd.setTextSize(1);
    M5.Lcd.setCursor(16, 150);
    game::buildSlotAssetPath(entry.slot, game::kAssetModeNormal, game::kPngSuffix, pathBuf,
                             sizeof(pathBuf));
    M5.Lcd.println(pathBuf);
    return false;
  }

  void showLoadError(const char* message) {
    M5.Lcd.fillScreen(BLACK);
    M5.Lcd.setTextColor(TFT_RED, TFT_BLACK);
    M5.Lcd.setTextSize(2);
    M5.Lcd.setCursor(24, 90);
    M5.Lcd.println(message);
  }

 private:
  bool sdReady_ = false;
};

}  // namespace ui
