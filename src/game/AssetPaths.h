#pragma once

// AssetPaths — SD カード上の成り (.nari) アセットパス解決。
//
// 成りモード ON 時、stem に .nari を挿入したファイル名を優先する。
//   例: /cards/03.jpg → /cards/03.nari.jpg
//
// strictNariAssets=true (#01〜09): .nari.* が無ければ nullptr (エラー表示)
// strictNariAssets=false (#10 NULL): .nari.* が無ければ通常版にフォールバック

#include <SD.h>
#include <string.h>

#include "TagImageTypes.h"

namespace game {

constexpr size_t kAssetPathBufferSize = 72;

constexpr const char* kCardDir = "/cards/";
constexpr const char* kJpgSuffix = ".jpg";
constexpr const char* kPngSuffix = ".png";
constexpr const char* kReactWavSuffix = ".react.wav";
constexpr const char* kSummonWavSuffix = ".wav";

// /cards/{stem}{suffix} を組み立てる (例: stem="03", suffix=".png" → /cards/03.png)
inline void buildCardAssetPath(const char* stem, const char* suffix, char* out, size_t outSize) {
  if (stem == nullptr || suffix == nullptr || out == nullptr || outSize == 0) {
    return;
  }
  snprintf(out, outSize, "%s%s%s", kCardDir, stem, suffix);
}

// 通常パスの拡張子を .nari.* に変換する (scratch バッファに書き込む)
inline bool buildNariPath(const char* basePath, char* out, size_t outSize) {
  if (basePath == nullptr || out == nullptr || outSize == 0) {
    return false;
  }

  struct SuffixRule {
    const char* suffix;
    const char* nariSuffix;
  };

  constexpr SuffixRule kRules[] = {
      {".react.wav", ".nari.react.wav"},
      {".jpg", ".nari.jpg"},
      {".png", ".nari.png"},
      {".wav", ".nari.wav"},
  };

  const size_t baseLen = strlen(basePath);
  for (const SuffixRule& rule : kRules) {
    const size_t suffixLen = strlen(rule.suffix);
    if (baseLen < suffixLen) {
      continue;
    }
    if (strcmp(basePath + baseLen - suffixLen, rule.suffix) != 0) {
      continue;
    }
    const size_t stemLen = baseLen - suffixLen;
    snprintf(out, outSize, "%.*s%s", static_cast<int>(stemLen), basePath, rule.nariSuffix);
    return true;
  }
  return false;
}

// 成りモードに応じて最適なアセットパスを返す
inline const char* pickAssetPath(const char* basePath, bool promoted, bool strictNari, char* scratch,
                                 size_t scratchSize) {
  if (basePath == nullptr) {
    return nullptr;
  }
  if (!promoted) {
    return basePath;
  }
  // 成り ON: .nari.* を SD 上で探す
  if (buildNariPath(basePath, scratch, scratchSize) && SD.exists(scratch)) {
    return scratch;
  }
  if (strictNari) {
    return nullptr;  // #01〜09 は成り版必須
  }
  return basePath;  // #10 NULL などは通常版にフォールバック
}

// stem から通常/成りパスを解決する
inline const char* resolveEntryAssetPath(const TagImageEntry* entry, const char* suffix, bool promoted,
                                         bool strictNari, char* baseBuf, char* nariBuf,
                                         size_t bufSize) {
  if (entry == nullptr || entry->stem == nullptr || baseBuf == nullptr || nariBuf == nullptr ||
      bufSize == 0) {
    return nullptr;
  }
  buildCardAssetPath(entry->stem, suffix, baseBuf, bufSize);
  return pickAssetPath(baseBuf, promoted, strictNari, nariBuf, bufSize);
}

}  // namespace game
