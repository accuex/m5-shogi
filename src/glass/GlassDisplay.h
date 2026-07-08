#pragma once

// GlassDisplay — M5Unit GLASS2 (128x64 透過 OLED) の表示制御。
// 待機画面・召喚演出アニメ・NULL トグル表示を担当する。
// RFID と I2C バスを共有するため releaseBus() でバスを解放できる。

#include <Arduino.h>

#include "../nfc/NfcReader.h"

namespace glass {

class GlassDisplay {
 public:
  GlassDisplay();
  ~GlassDisplay();

  GlassDisplay(const GlassDisplay&) = delete;
  GlassDisplay& operator=(const GlassDisplay&) = delete;

  bool begin();
  void releaseBus();
  void initBus();
  void clear();
  void turnOff();
  void showBoot(bool oledOk, bool rfidOk);
  void showSelfTest();
  void showStandby(bool promoted);
  void showPromotedToggle(bool promoted);
  void showSummonEffect(const nfc::TagUid& uid, const char* spiritName, bool promoted);
  void showError(const char* message);

 private:
  struct Impl;
  Impl* impl_ = nullptr;
};

}  // namespace glass
