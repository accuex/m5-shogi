#pragma once

// AssetPaths — SD カード上のアセット ID / パス解決。
//
// 3 桁 ID = モード(百の位) × 100 + NFC 番号(01〜10)
//   0xx … NORMAL (通常面)
//   1xx … NARI   (成り面)
//   2xx … 将来: かわいい系モード等
//   7xx, 8xx, 9xx … 将来: コンボ用 (予約)
//
// 例: NFC #02 + NARI → 102.png / 102.wav / 102.react.wav
//     NFC #02 + NORMAL → 002.png 等

#include <SD.h>
#include <stdio.h>
#include <stdint.h>
#include <string.h>

namespace game {

constexpr size_t kAssetPathBufferSize = 72;

constexpr const char* kCardDir = "/cards/";
constexpr const char* kJpgSuffix = ".jpg";
constexpr const char* kPngSuffix = ".png";
constexpr const char* kReactWavSuffix = ".react.wav";
constexpr const char* kSummonWavSuffix = ".wav";

// 百の位 = アセットモード (将来拡張用)
constexpr uint8_t kAssetModeNormal = 0;
constexpr uint8_t kAssetModeNari = 1;

// 3 桁 ID を文字列化 (mode=1, slot=2 → "102")
inline void formatAssetId(uint8_t modePrefix, uint8_t slot, char* out, size_t outSize) {
  if (out == nullptr || outSize == 0) {
    return;
  }
  snprintf(out, outSize, "%03u", static_cast<unsigned>(modePrefix) * 100U + slot);
}

// /cards/{assetId}{suffix} を組み立てる (例: "102", ".png" → /cards/102.png)
inline void buildCardAssetPath(const char* assetId, const char* suffix, char* out, size_t outSize) {
  if (assetId == nullptr || suffix == nullptr || out == nullptr || outSize == 0) {
    return;
  }
  snprintf(out, outSize, "%s%s%s", kCardDir, assetId, suffix);
}

inline void buildSlotAssetPath(uint8_t slot, uint8_t modePrefix, const char* suffix, char* out,
                               size_t outSize) {
  if (out == nullptr || outSize == 0) {
    return;
  }
  char assetId[8]{};
  formatAssetId(modePrefix, slot, assetId, sizeof(assetId));
  buildCardAssetPath(assetId, suffix, out, outSize);
}

// 成りモードに応じて SD 上のパスを解決する
inline const char* resolveSlotAssetPath(uint8_t slot, const char* suffix, bool promoted,
                                        bool strictPromoted, char* pathBuf, size_t bufSize) {
  if (pathBuf == nullptr || bufSize == 0) {
    return nullptr;
  }

  const uint8_t mode = promoted ? kAssetModeNari : kAssetModeNormal;
  buildSlotAssetPath(slot, mode, suffix, pathBuf, bufSize);
  if (SD.exists(pathBuf)) {
    return pathBuf;
  }

  if (promoted && !strictPromoted) {
    buildSlotAssetPath(slot, kAssetModeNormal, suffix, pathBuf, bufSize);
    if (SD.exists(pathBuf)) {
      return pathBuf;
    }
  }

  if (promoted && strictPromoted) {
    return nullptr;
  }
  return pathBuf;
}

}  // namespace game
