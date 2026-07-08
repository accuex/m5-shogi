#pragma once

// PieceRegistry — [将来] UID 先頭 1 バイトで駒種を判定する方式。
// コンボ (3 スロット FIFO) 実装向け。現 Phase 1 では TagImageRegistry を使用。

#include <Arduino.h>

#include "../nfc/NfcReader.h"

namespace game {

enum class PieceType : uint8_t {
  None = 0,
  Null,    // NULL駒（文字なし・キュークリア専用）
  King,    // 王
  Rook,    // 飛
  Bishop,  // 角
  Gold,    // 金
  Silver,  // 銀
  Knight,  // 桂
  Lance,   // 香
  Pawn,    // 歩
};

struct PieceEntry {
  uint8_t uidPrefix;
  PieceType type;
};

inline bool isNullPiece(PieceType type) { return type == PieceType::Null; }

inline bool isComboPiece(PieceType type) {
  return type != PieceType::None && type != PieceType::Null;
}

inline const char* pieceLabel(PieceType type) {
  switch (type) {
    case PieceType::Null:
      return "---";
    case PieceType::King:
      return u8"\u738b";
    case PieceType::Rook:
      return u8"\u98db";
    case PieceType::Bishop:
      return u8"\u89d2";
    case PieceType::Silver:
      return u8"\u9280";
    case PieceType::Gold:
      return u8"\u91d1";
    case PieceType::Knight:
      return u8"\u6842";
    case PieceType::Lance:
      return u8"\u9999";
    case PieceType::Pawn:
      return u8"\u6b69";
    case PieceType::None:
      return "-";
  }
  return "?";
}

inline const char* pieceLabelEn(PieceType type) {
  switch (type) {
    case PieceType::Null:
      return "0";
    case PieceType::King:
      return "K";
    case PieceType::Rook:
      return "R";
    case PieceType::Bishop:
      return "B";
    case PieceType::Silver:
      return "S";
    case PieceType::Gold:
      return "G";
    case PieceType::Knight:
      return "N";
    case PieceType::Lance:
      return "L";
    case PieceType::Pawn:
      return "P";
    case PieceType::None:
      return "-";
  }
  return "?";
}

// UID 先頭バイト -> 駒種（実タグに合わせて登録）
const PieceEntry kPieceTable[] = {
    {0x00, PieceType::Null},  // NULL駒（文字なしレジン駒）
    {0x04, PieceType::King},
    {0x08, PieceType::Knight},
    {0x12, PieceType::Bishop},
    {0x1A, PieceType::Silver},
    {0x22, PieceType::Rook},
    {0x2B, PieceType::Gold},
    {0x30, PieceType::Lance},
    {0x33, PieceType::Pawn},
};

constexpr size_t kPieceTableSize = sizeof(kPieceTable) / sizeof(kPieceTable[0]);

inline PieceType lookupPieceType(const nfc::TagUid& uid) {
  if (uid.isEmpty()) {
    return PieceType::None;
  }

  const uint8_t key = uid.bytes[0];
  for (size_t i = 0; i < kPieceTableSize; ++i) {
    if (kPieceTable[i].uidPrefix == key) {
      return kPieceTable[i].type;
    }
  }
  return PieceType::None;
}

}  // namespace game
