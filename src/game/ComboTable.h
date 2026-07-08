#pragma once

// ComboTable — [将来] 駒の連続コンボから召喚ランク (B/A/S/SS/SSS) を判定するルール表。

#include <Arduino.h>

#include "ComboBuffer.h"
#include "PieceRegistry.h"

namespace game {

enum class ComboTier : uint8_t {
  None = 0,
  B,
  A,
  S,
  SS,
  SSS,
};

struct ComboMatch {
  ComboTier tier = ComboTier::None;
  const char* name = nullptr;
  bool misfire = false;
};

struct TwoPieceRule {
  PieceType first;
  PieceType second;
  const char* name;
};

struct ThreePieceRule {
  PieceType first;
  PieceType second;
  PieceType third;
  ComboTier tier;
  const char* name;
};

// 1駒: 全8種 → B（駒と無関係の中二病モンスター名）
inline const char* soloSummonName(PieceType piece) {
  switch (piece) {
    case PieceType::King:
      return u8"\u865a\u6212\u738b";              // 虚戒王
    case PieceType::Rook:
      return u8"\u7d05\u84ee\u65a7";                // 紅蓮斧
    case PieceType::Bishop:
      return u8"\u6c37\u68d8\u9b54";              // 氷棘魔
    case PieceType::Gold:
      return u8"\u92fc\u7ffc\u7adc";              // 鋼翼竜
    case PieceType::Silver:
      return u8"\u6708\u875f\u7363";              // 月蝕獣
    case PieceType::Knight:
      return u8"\u75be\u98a8\u7259";              // 疾風牙
    case PieceType::Lance:
      return u8"\u7a7f\u6ec5\u69cd";              // 穿滅槍
    case PieceType::Pawn:
      return u8"\u9ed9\u793a\u7363";              // 黙示獣
    default:
      return u8"\u540d\u7121\u3057\u306e\u602a";  // 名無しの怪
  }
}

// 2駒: 先頭駒8種それぞれ1コンボ → A
const TwoPieceRule kTwoPieceRules[] = {
    {PieceType::King, PieceType::Rook, u8"\u53cc\u6975\u5929\u4f7f"},    // 双極天使
    {PieceType::Rook, PieceType::Bishop, u8"\u70bc\u7344\u5951\u7d04\u8005"},  // 煉獄契約者
    {PieceType::Bishop, PieceType::Silver, u8"\u6df1\u6df5\u7e1b"},      // 深淵縛
    {PieceType::Silver, PieceType::Gold, u8"\u9280\u6cb3\u55b0"},        // 銀河喰
    {PieceType::Gold, PieceType::Knight, u8"\u9ece\u660e\u756a\u4eba"},  // 黎明番人
    {PieceType::Knight, PieceType::Lance, u8"\u9ed2\u7ffc\u7d99\u627f"},  // 黒翼継承
    {PieceType::Lance, PieceType::Pawn, u8"\u7d42\u7109\u5ba3\u544a"},  // 終焉宣告
    {PieceType::Pawn, PieceType::Gold, u8"\u8987\u90aa\u7d99\u627f"},  // 覇邪継承
};

constexpr size_t kTwoPieceRuleCount = sizeof(kTwoPieceRules) / sizeof(kTwoPieceRules[0]);

// 3駒: S×5 / SS×3 / SSS×1（順番あり）
const ThreePieceRule kThreePieceRules[] = {
    // SSS ×1
    {PieceType::Knight, PieceType::Bishop, PieceType::Silver, ComboTier::SSS,
     u8"\u7d42\u672b\u8987\u795e\u30bc\u30ed\u30b9"},  // 終末覇神ゼロス

    // SS ×3
    {PieceType::King, PieceType::Rook, PieceType::Bishop, ComboTier::SS,
     u8"\u8987\u738b\u90aa\u7adc"},  // 覇王邪竜
    {PieceType::Gold, PieceType::Silver, PieceType::Knight, ComboTier::SS,
     u8"\u5f6b\u6052\u661f\u7363"},  // 彗恒星獣
    {PieceType::Rook, PieceType::Lance, PieceType::Pawn, ComboTier::SS,
     u8"\u6df1\u7d05\u72ec\u88c1\u8005"},  // 深紅独裁者

    // S ×5
    {PieceType::Bishop, PieceType::Rook, PieceType::Pawn, ComboTier::S,
     u8"\u5f71\u55b0\u3044"},        // 影喰い
    {PieceType::Lance, PieceType::Knight, PieceType::Pawn, ComboTier::S,
     u8"\u8650\u6bba\u5316\u8eab"},  // 虐殺化身
    {PieceType::Gold, PieceType::Pawn, PieceType::Knight, ComboTier::S,
     u8"\u65ad\u7f6a\u4f7f\u5f92"},  // 断罪使徒
    {PieceType::King, PieceType::Gold, PieceType::Silver, ComboTier::S,
     u8"\u795e\u7f70\u306e\u5f92"},  // 神罰の徒
    {PieceType::Rook, PieceType::Silver, PieceType::Pawn, ComboTier::S,
     u8"\u8e81\u8e6d\u5de8\u795e"},  // 蹂躙巨神
};

constexpr size_t kThreePieceRuleCount =
    sizeof(kThreePieceRules) / sizeof(kThreePieceRules[0]);

inline const char* comboTierLabel(ComboTier tier) {
  switch (tier) {
    case ComboTier::SSS:
      return "SSS";
    case ComboTier::SS:
      return "SS";
    case ComboTier::S:
      return "S";
    case ComboTier::A:
      return "A";
    case ComboTier::B:
      return "B";
    case ComboTier::None:
      return "-";
  }
  return "?";
}

inline ComboMatch makeComboMatch(ComboTier tier, const char* name, bool misfire) {
  ComboMatch match;
  match.tier = tier;
  match.name = name;
  match.misfire = misfire;
  return match;
}

inline ComboMatch makeComboMatch(ComboTier tier, const char* name) {
  return makeComboMatch(tier, name, false);
}

inline ComboMatch evaluateCombo(const ComboBuffer& buffer) {
  const uint8_t count = buffer.count();

  if (count == 0) {
    return makeComboMatch(ComboTier::None, nullptr, false);
  }

  if (count == 1) {
    return makeComboMatch(ComboTier::B, soloSummonName(buffer.slot(0)));
  }

  if (count == 2) {
    const PieceType a = buffer.slot(0);
    const PieceType b = buffer.slot(1);
    for (size_t i = 0; i < kTwoPieceRuleCount; ++i) {
      const TwoPieceRule& rule = kTwoPieceRules[i];
      if (rule.first == a && rule.second == b) {
        return makeComboMatch(ComboTier::A, rule.name);
      }
    }
    return makeComboMatch(ComboTier::B, u8"\u6df7\u6c8c\u306e\u843d\u3068\u3057\u5b50");  // 混沌の落とし子
  }

  const PieceType a = buffer.slot(0);
  const PieceType b = buffer.slot(1);
  const PieceType c = buffer.slot(2);

  for (size_t i = 0; i < kThreePieceRuleCount; ++i) {
    const ThreePieceRule& rule = kThreePieceRules[i];
    if (rule.first == a && rule.second == b && rule.third == c) {
      return makeComboMatch(rule.tier, rule.name);
    }
  }

  return makeComboMatch(ComboTier::S, u8"\u66b4\u8d70\u865a\u50cf", true);  // 暴走虚像
}

}  // namespace game
