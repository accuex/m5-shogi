#pragma once

// MonsterDatabase — [将来] モンスターのステータス (HP/ATK 等) 定義。
// UiScreen がテキストカード描画に使用する予定。

#include <Arduino.h>

#include "../nfc/NfcReader.h"

namespace game {

enum class Element : uint8_t {
  Light = 0,
  Dark,
  Fire,
  Water,
  Earth,
};

enum class Species : uint8_t {
  Beast = 0,
  Human,
  Spirit,
  Dragon,
};

struct Monster {
  const char* number;
  const char* nameJa;
  const char* nameEn;
  uint8_t rarity;
  Element element;
  Species species;
  uint16_t hp;
  uint16_t attack;
  uint16_t defense;
  uint16_t intelligence;
  uint16_t strStat;
  uint16_t vitStat;
  uint16_t intStat;
  const char* skillName;
  const char* skillDescription;
};

struct MonsterEntry {
  uint8_t uidPrefix;
  Monster monster;
};

inline Monster makeKingRabbit() {
  return {"No.023", u8"\u30ad\u30f3\u30b0\u30e9\u30d3\u30c3\u30c8", "KING RABBIT", 5,
          Element::Light, Species::Beast,       5300, 5300, 2570, 480,
          3450,           1230,           4,    u8"\u30ed\u30a4\u30e4\u30eb\u30d6\u30ec\u30a4\u30af",
          u8"\u738b\u306e\u5a01\u5149\u3067\u6575\u9663\u3092\u5207\u308a\u88c2\u304f"};
}

inline Monster makeShadowPawn() {
  return {"No.007", u8"\u5f71\u306e\u6b69\u5175", "SHADOW PAWN", 3, Element::Dark,
          Species::Spirit, 2100, 1800, 1200, 900, 1200, 980, 120, u8"\u5f71\u6e21\u308a",
          u8"\u76e4\u4e0a\u3092\u3059\u308a\u629c\u3051\u308b"};
}

inline Monster makeFlameRook() {
  return {"No.001", u8"\u708e\u306e\u98db\u8eca", "FLAME ROOK", 4, Element::Fire,
          Species::Dragon, 4100, 4600, 1900, 320, 2800, 1500, 80, u8"\u7d05\u84ee\u7a81\u304d",
          u8"\u4e00\u76f4\u7dda\u306b\u708e\u3092\u653e\u3064"};
}

inline Monster makeUnknown() {
  return {"No.???", u8"\u672a\u767b\u9332\u306e\u99c6", "UNKNOWN", 1, Element::Earth,
          Species::Spirit, 100, 100, 100, 10, 100, 100, 1, "-",
          u8"\u56f3\u9451\u306b\u672a\u767b\u9332"};
}

const MonsterEntry kMonsterTable[] = {
    {0x04, makeKingRabbit()},
    {0x08, makeShadowPawn()},
    {0x12, makeFlameRook()},
};

constexpr size_t kMonsterTableSize = sizeof(kMonsterTable) / sizeof(kMonsterTable[0]);

inline const Monster kUnknownMonster = makeUnknown();

inline const Monster& lookupMonster(const nfc::TagUid& uid) {
  if (uid.isEmpty()) {
    return kUnknownMonster;
  }

  const uint8_t key = uid.bytes[0];
  for (size_t i = 0; i < kMonsterTableSize; ++i) {
    if (kMonsterTable[i].uidPrefix == key) {
      return kMonsterTable[i].monster;
    }
  }

  return kUnknownMonster;
}

inline const char* elementLabel(Element element) {
  switch (element) {
    case Element::Light:
      return u8"\u5149";
    case Element::Dark:
      return u8"\u95c7";
    case Element::Fire:
      return u8"\u706b";
    case Element::Water:
      return u8"\u6c34";
    case Element::Earth:
      return u8"\u571f";
  }
  return "?";
}

inline const char* speciesLabel(Species species) {
  switch (species) {
    case Species::Beast:
      return u8"\u7363\u65cf";
    case Species::Human:
      return u8"\u4eba\u65cf";
    case Species::Spirit:
      return u8"\u970a\u65cf";
    case Species::Dragon:
      return u8"\u7adc\u65cf";
  }
  return "?";
}

}  // namespace game
