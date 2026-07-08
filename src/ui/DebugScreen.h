#pragma once

// DebugScreen — Core2 LCD のデバッグ / 診断表示。
// 起動時セルフテスト、待機中の I2C / RFID 状態、未登録タグの UID 表示。

#include <Arduino.h>
#include <M5Core2.h>

#include "../nfc/NfcReader.h"
#include "SettingsScreen.h"

namespace ui {

class DebugScreen {
 public:
  void begin() {
    M5.Lcd.setRotation(1);
    M5.Lcd.fillScreen(BLACK);
    M5.Lcd.setTextColor(WHITE, BLACK);
    M5.Lcd.setTextSize(2);
  }

  // 起動直後: 各周辺機器の OK/NG を一覧表示
  void showBoot(bool oledOk, bool rfidOk, bool sdOk, const char* i2cSummary, uint8_t rfidVersion) {
    M5.Lcd.fillScreen(BLACK);
    M5.Lcd.setCursor(16, 40);
    M5.Lcd.println("M5-SHOGI TEST");
    M5.Lcd.setTextSize(2);
    M5.Lcd.setCursor(16, 80);
    M5.Lcd.printf("OLED %s\n", oledOk ? "OK" : "NG");
    M5.Lcd.printf("RFID %s\n", rfidOk ? "OK" : "NG");
    M5.Lcd.printf("SD   %s\n", sdOk ? "OK" : "NG");
    M5.Lcd.setTextSize(1);
    M5.Lcd.setCursor(16, 140);
    M5.Lcd.printf("I2C: %s\n", i2cSummary);
    if (rfidVersion != 0) {
      M5.Lcd.printf("RFID ver: 0x%02X\n", rfidVersion);
    }
    if (oledOk) {
      M5.Lcd.println("Check Glass OLED pattern");
    } else {
      M5.Lcd.println("Port A: Core2->Glass->RFID");
    }
  }

  // 待機画面タップで表示: RFID / I2C 診断 + 設定ボタン
  void showWaiting(bool rfidOk, bool oledOk, const char* i2cSummary, bool rfidSeenOnBus, uint8_t rfidVersion) {
    M5.Lcd.fillScreen(BLACK);
    M5.Lcd.setTextSize(2);
    M5.Lcd.setCursor(40, 50);
    M5.Lcd.println(rfidOk ? "WAIT TAG..." : "RFID NG");
    M5.Lcd.setTextSize(1);
    M5.Lcd.setCursor(16, 100);
    M5.Lcd.printf("Glass OLED: %s\n", oledOk ? "OK" : "NG");
    M5.Lcd.printf("I2C: %s\n", i2cSummary);
    if (!rfidSeenOnBus) {
      M5.Lcd.setTextColor(TFT_RED, TFT_BLACK);
      M5.Lcd.println("0x28 not found on chain");
      M5.Lcd.println("Core2 -> Glass2 -> RFID2");
      M5.Lcd.setTextColor(TFT_WHITE, TFT_BLACK);
      return;
    }
    M5.Lcd.printf("RFID chip ver: 0x%02X\n", rfidVersion);
    if (!rfidOk) {
      M5.Lcd.setTextColor(TFT_RED, TFT_BLACK);
      M5.Lcd.println("Chip found but init failed");
      M5.Lcd.println("Try another Grove cable");
      M5.Lcd.setTextColor(TFT_WHITE, TFT_BLACK);
      return;
    }
    M5.Lcd.setCursor(16, 150);
    if (oledOk) {
      M5.Lcd.println("Glass shows WAIT TAG / UID");
    } else {
      M5.Lcd.println("Glass OLED not ready");
    }
    SettingsScreen::drawGearButton();
  }

  // 未登録タグ検出時: UID を表示 (画像なし)
  void showTag(const nfc::TagUid& uid, bool oledOk) {
    M5.Lcd.fillScreen(BLACK);
    M5.Lcd.setTextColor(TFT_GREEN, TFT_BLACK);
    M5.Lcd.setTextSize(2);
    M5.Lcd.setCursor(24, 60);
    M5.Lcd.println("TAG OK!");

    M5.Lcd.setTextColor(TFT_WHITE, TFT_BLACK);
    M5.Lcd.setTextSize(1);
    M5.Lcd.setCursor(16, 110);
    M5.Lcd.print("UID: ");
    M5.Lcd.println(uid.toHexString());

    M5.Lcd.setCursor(16, 150);
    M5.Lcd.println(oledOk ? "Glass OLED should match" : "Glass OLED offline");
  }

  void showError(const char* message) {
    M5.Lcd.fillScreen(BLACK);
    M5.Lcd.setTextColor(TFT_RED, TFT_BLACK);
    M5.Lcd.setTextSize(2);
    M5.Lcd.setCursor(24, 100);
    M5.Lcd.println(message);
  }
};

}  // namespace ui
