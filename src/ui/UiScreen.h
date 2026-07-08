#pragma once

// UiScreen — [将来] コンボ召喚用のモンスターカード描画 UI。
// 現 Phase 1 ファームでは未使用 (SdCardScreen が SD 画像表示を担当)。

#include <Arduino.h>
#include <M5Core2.h>

#include "../game/MonsterDatabase.h"
#include "../nfc/NfcReader.h"

namespace ui {

constexpr uint16_t kFrameGold = 0xFEA0;

class UiScreen {
 public:
  void begin() {
    M5.Lcd.setRotation(1);
    M5.Lcd.fillScreen(BLACK);
    sprite_.setPsram(true);
    sprite_.setColorDepth(16);
    sprite_.createSprite(320, 240);
    drawIdle();
  }

  void drawIdle() {
    sprite_.fillSprite(TFT_BLACK);
    sprite_.setTextColor(TFT_WHITE, TFT_BLACK);
    sprite_.setTextSize(2);
    sprite_.setCursor(24, 96);
    sprite_.print("SHOGI SUMMON");
    sprite_.setTextSize(1);
    sprite_.setCursor(40, 130);
    sprite_.print("Place a piece on the reader");
    sprite_.pushSprite(0, 0);
  }

  void drawSummonCard(const game::Monster& monster, const nfc::TagUid& uid) {
    sprite_.fillSprite(TFT_BLACK);

    sprite_.setTextColor(TFT_YELLOW, TFT_BLACK);
    sprite_.setTextSize(1);
    sprite_.setCursor(8, 8);
    sprite_.print(monster.number);

    sprite_.setTextColor(TFT_WHITE, TFT_BLACK);
    sprite_.setTextSize(2);
    sprite_.setCursor(72, 6);
    sprite_.print(monster.nameEn);

    sprite_.drawRect(8, 28, 304, 132, kFrameGold);
    sprite_.drawLine(8, 28, 20, 40, kFrameGold);
    sprite_.drawLine(312, 28, 300, 40, kFrameGold);
    sprite_.drawLine(8, 160, 20, 148, kFrameGold);
    sprite_.drawLine(312, 160, 300, 148, kFrameGold);

    sprite_.setTextColor(TFT_CYAN, TFT_BLACK);
    sprite_.setTextSize(1);
    sprite_.setCursor(16, 44);
    sprite_.printf("%s", monster.nameJa);

    sprite_.setTextColor(TFT_ORANGE, TFT_BLACK);
    for (uint8_t i = 0; i < monster.rarity; ++i) {
      sprite_.print("*");
    }

    sprite_.setTextColor(TFT_WHITE, TFT_BLACK);
    sprite_.setCursor(16, 64);
    sprite_.printf("ATTR %s  TYPE %s", game::elementLabel(monster.element),
                   game::speciesLabel(monster.species));

    sprite_.setCursor(16, 82);
    sprite_.printf("HP %u  ATK %u", monster.hp, monster.attack);
    sprite_.setCursor(16, 98);
    sprite_.printf("DEF %u  INT %u", monster.defense, monster.intelligence);

    sprite_.setTextColor(TFT_YELLOW, TFT_BLACK);
    sprite_.setCursor(16, 120);
    sprite_.printf("SKILL %s", monster.skillName);

    sprite_.setTextColor(TFT_LIGHTGREY, TFT_BLACK);
    sprite_.setCursor(16, 136);
    sprite_.print(monster.skillDescription);

    sprite_.setTextColor(TFT_DARKGREY, TFT_BLACK);
    sprite_.setCursor(8, 172);
    sprite_.printf("UID %s", uid.toHexString().c_str());

    sprite_.setTextColor(TFT_WHITE, TFT_BLACK);
    sprite_.setCursor(250, 172);
    sprite_.print("1/1");

    sprite_.pushSprite(0, 0);
  }

 private:
  TFT_eSprite sprite_{&M5.Lcd};
};

}  // namespace ui
