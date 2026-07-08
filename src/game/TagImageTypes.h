#pragma once

// TagImageEntry — NFC タグ UID と SD カード上のアセットを紐付けるレコード型。
// SD ファイルは /cards/{stem}.png 等。成り面は {stem}.nari.* (AssetPaths.h)

#include <stdint.h>

namespace game {

struct TagImageEntry {
  const char* nameEn;         // 通常時の英語名 (Glass OLED / ログ)
  const char* nameJa;         // 通常時の日本語名
  const char* promotedNameEn; // 成り ON 時の英語名 (nullptr なら通常名を使用)
  const char* promotedNameJa; // 成り ON 時の日本語名
  uint8_t uid[7];             // NFC UID バイト列
  uint8_t uidSize;
  const char* stem;           // SD ファイル名の番号 ("01"〜"10")
  bool isPromoteToggle;       // true = NULL 駒 (召喚せず成りモードをトグル)
  bool strictNariAssets;      // true = 成り ON 時 .nari.* 必須 (フォールバック不可)
};

}  // namespace game
