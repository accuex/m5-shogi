#pragma once

// TagImageRegistry — UID → キャラクター / アセットのルックアップテーブル。
// キャラ定義の編集は characters.inc を触る。

#include <Arduino.h>

#include "../nfc/NfcReader.h"
#include "TagImageTypes.h"

namespace game {

constexpr size_t kSoloSummonSlotCount = 10;

constexpr const char* kDefaultReactWavPath = "/cards/react.wav";

#define CHAR(slot, nameEn, nameJa, promotedEn, promotedJa, u0, u1, u2, u3, u4, u5, u6, toggle, \
            strict)                                                                            \
  {nameEn,                                                                                       \
   nameJa,                                                                                       \
   promotedEn,                                                                                   \
   promotedJa,                                                                                   \
   {u0, u1, u2, u3, u4, u5, u6},                                                                 \
   7,                                                                                            \
   static_cast<uint8_t>(slot),                                                                   \
   toggle,                                                                                       \
   strict},

#define CHAR_TOGGLE(slot, nameEn, nameJa, u0, u1, u2, u3, u4, u5, u6) \
  CHAR(slot, nameEn, nameJa, nullptr, nullptr, u0, u1, u2, u3, u4, u5, u6, true, false)

constexpr TagImageEntry kTagImageTable[] = {
#include "characters.inc"
};

#undef CHAR
#undef CHAR_TOGGLE

constexpr size_t kTagImageTableSize = sizeof(kTagImageTable) / sizeof(kTagImageTable[0]);
static_assert(kTagImageTableSize == kSoloSummonSlotCount, "kTagImageTable must have 10 entries");

inline const TagImageEntry* lookupNullToggleEntry() {
  for (size_t i = 0; i < kTagImageTableSize; ++i) {
    if (kTagImageTable[i].isPromoteToggle) {
      return &kTagImageTable[i];
    }
  }
  return nullptr;
}

inline const TagImageEntry* lookupTagImage(const nfc::TagUid& uid) {
  if (uid.isEmpty()) {
    return nullptr;
  }

  for (size_t i = 0; i < kTagImageTableSize; ++i) {
    if (uid.matchesBytes(kTagImageTable[i].uid, kTagImageTable[i].uidSize)) {
      return &kTagImageTable[i];
    }
  }
  return nullptr;
}

inline bool isNullToggleUid(const nfc::TagUid& uid) {
  const TagImageEntry* entry = lookupTagImage(uid);
  return entry != nullptr && entry->isPromoteToggle;
}

inline bool isNullToggleEntry(const TagImageEntry* entry) {
  return entry != nullptr && entry->isPromoteToggle;
}

inline bool hasPromotedVariant(const TagImageEntry* entry) {
  return entry != nullptr &&
         (entry->promotedNameEn != nullptr || entry->promotedNameJa != nullptr);
}

inline bool requiresStrictNariAssets(const TagImageEntry* entry) {
  return entry != nullptr && entry->strictNariAssets;
}

inline void resolveDisplayNames(const TagImageEntry* entry, bool promoted, const char*& nameEn,
                                const char*& nameJa) {
  if (entry == nullptr) {
    nameEn = "";
    nameJa = "";
    return;
  }
  nameEn = entry->nameEn;
  nameJa = entry->nameJa;
  if (!promoted) {
    return;
  }
  if (entry->promotedNameEn != nullptr) {
    nameEn = entry->promotedNameEn;
  }
  if (entry->promotedNameJa != nullptr) {
    nameJa = entry->promotedNameJa;
  }
}

}  // namespace game
