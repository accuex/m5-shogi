#pragma once

// PromotedMode — NULL 駒 (#10) でトグルする「成りモード」フラグ。
// ON の間、#01〜09 の召喚は 1xx アセット ID と成り名を使用する。
// RAM 上の volatile な状態 (再起動で NORMAL に戻る)。

namespace game {

inline bool& promotedModeFlag() {
  static bool flag = false;
  return flag;
}

inline bool promotedMode() { return promotedModeFlag(); }

// 成りモードを反転し、反転後の状態を返す
inline bool togglePromotedMode() {
  promotedModeFlag() = !promotedModeFlag();
  return promotedMode();
}

}  // namespace game
