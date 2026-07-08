#pragma once

// ComboBuffer — [将来] 3 スロット FIFO キュー (置く/離すで駒を蓄積)。

#include <Arduino.h>

#include "PieceRegistry.h"

namespace game {

constexpr size_t kComboSlotCount = 3;

struct ComboPushResult {
  bool rotated = false;
  bool isFull = false;
};

class ComboBuffer {
 public:
  void clear() {
    for (size_t i = 0; i < kComboSlotCount; ++i) {
      slots_[i] = PieceType::None;
    }
    count_ = 0;
  }

  uint8_t count() const { return count_; }

  PieceType slot(size_t index) const {
    if (index >= kComboSlotCount) {
      return PieceType::None;
    }
    return slots_[index];
  }

  const PieceType* slots() const { return slots_; }

  ComboPushResult push(PieceType piece) {
    ComboPushResult result;
    if (piece == PieceType::None) {
      return result;
    }

    if (count_ < kComboSlotCount) {
      slots_[count_] = piece;
      count_++;
    } else {
      slots_[0] = slots_[1];
      slots_[1] = slots_[2];
      slots_[2] = piece;
      result.rotated = true;
    }

    result.isFull = count_ >= kComboSlotCount;
    return result;
  }

 private:
  PieceType slots_[kComboSlotCount]{};
  uint8_t count_ = 0;
};

}  // namespace game
