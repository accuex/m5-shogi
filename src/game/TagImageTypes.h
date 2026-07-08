#pragma once

// TagImageEntry — NFC タグ UID と SD カード上のアセットを紐付けるレコード型。
// SD ファイル ID: {mode}{slot} の 3 桁 (0xx=通常, 1xx=成り) — AssetPaths.h 参照

#include <stdint.h>

namespace game {

struct TagImageEntry {
  const char* nameEn;         // 通常時の英語名 (Glass OLED / ログ)
  const char* nameJa;         // 通常時の日本語名
  const char* promotedNameEn; // 成り ON 時の英語名 (nullptr なら通常名を使用)
  const char* promotedNameJa; // 成り ON 時の日本語名
  uint8_t uid[7];             // NFC UID バイト列
  uint8_t uidSize;
  uint8_t slot;               // NFC 番号 1〜10 (SD ID の下 2 桁)
  bool isPromoteToggle;       // true = NULL 駒 (召喚せず成りモードをトグル)
  bool strictNariAssets;      // true = 成り ON 時 1xx 必須 (0xx へフォールバック不可)
};

}  // namespace game
