#pragma once

// ComboSession — [将来] 置く/離す/タイムアウト/NULL クリアのセッション管理。

#include <Arduino.h>

#include "../nfc/NfcReader.h"
#include "ComboBuffer.h"
#include "ComboTable.h"
#include "PieceRegistry.h"

namespace game {

enum class SessionPhase : uint8_t {
  Idle = 0,
  Holding,         // 駒をリーダー上に置いている
  WaitingCommit,   // 離したあと、自動トライ待ち
  Summoned,        // 召喚結果表示中
};

enum class SessionEvent : uint8_t {
  None = 0,
  SlotUpdated,
  QueueCleared,    // NULL駒
  AutoTrial,       // 自動判定開始
  Aborted,         // 長時間放置で放棄
  SummonFinished,  // 表示完了でスロットクリア
};

struct SessionState {
  SessionPhase phase = SessionPhase::Idle;
  ComboBuffer buffer{};
  ComboMatch lastMatch{};
  bool lastMisfire = false;
  PieceType holdingPiece = PieceType::None;
  nfc::TagUid holdingUid{};
  unsigned long phaseStartedAtMs = 0;
  unsigned long readerEmptySinceMs = 0;
};

class ComboSession {
 public:
  static constexpr unsigned long kCommitDelayMs = 2000;
  static constexpr unsigned long kAbortDelayMs = 15000;
  static constexpr unsigned long kSummonedHoldMs = 2500;

  const SessionState& state() const { return state_; }

  SessionEvent onTagPresent(const nfc::TagUid& uid, unsigned long nowMs) {
    state_.readerEmptySinceMs = 0;
    markActivity(nowMs);

    if (state_.phase == SessionPhase::Summoned) {
      return SessionEvent::None;
    }

    const PieceType piece = lookupPieceType(uid);
    if (isNullPiece(piece)) {
      state_.buffer.clear();
      state_.holdingPiece = PieceType::None;
      state_.holdingUid = nfc::TagUid{};
      state_.phase = SessionPhase::Idle;
      state_.lastMatch = {};
      state_.lastMisfire = false;
      return SessionEvent::QueueCleared;
    }

    if (!isComboPiece(piece)) {
      return SessionEvent::None;
    }

    state_.holdingPiece = piece;
    state_.holdingUid = uid;
    state_.phase = SessionPhase::Holding;
    state_.phaseStartedAtMs = nowMs;
    return SessionEvent::None;
  }

  SessionEvent onTagAbsent(unsigned long nowMs) {
    if (state_.phase != SessionPhase::Holding || !isComboPiece(state_.holdingPiece)) {
      if (state_.buffer.count() > 0 && state_.phase != SessionPhase::Summoned) {
        if (state_.readerEmptySinceMs == 0) {
          state_.readerEmptySinceMs = nowMs;
        }
        if (state_.phase != SessionPhase::WaitingCommit) {
          state_.phase = SessionPhase::WaitingCommit;
          state_.phaseStartedAtMs = nowMs;
        }
      }
      return SessionEvent::None;
    }

    const ComboPushResult pushResult = state_.buffer.push(state_.holdingPiece);
    state_.holdingPiece = PieceType::None;
    state_.holdingUid = nfc::TagUid{};
    markActivity(nowMs);

    if (pushResult.isFull) {
      return beginTrial(nowMs);
    }

    state_.phase = SessionPhase::WaitingCommit;
    state_.phaseStartedAtMs = nowMs;
    state_.readerEmptySinceMs = nowMs;
    return SessionEvent::SlotUpdated;
  }

  SessionEvent tick(unsigned long nowMs) {
    switch (state_.phase) {
      case SessionPhase::Idle:
        return tickAbortWhileIdle(nowMs);

      case SessionPhase::WaitingCommit:
        return tickWaitingCommit(nowMs);

      case SessionPhase::Summoned:
        if (nowMs - state_.phaseStartedAtMs >= kSummonedHoldMs) {
          state_.buffer.clear();
          state_.lastMatch = {};
          state_.lastMisfire = false;
          state_.phase = SessionPhase::Idle;
          return SessionEvent::SummonFinished;
        }
        return SessionEvent::None;

      case SessionPhase::Holding:
        return SessionEvent::None;
    }

    return SessionEvent::None;
  }

  SessionEvent onPostSummonPiece(PieceType piece, unsigned long nowMs) {
    if (!state_.lastMisfire || !isComboPiece(piece)) {
      return SessionEvent::None;
    }

    const ComboPushResult pushResult = state_.buffer.push(piece);
    markActivity(nowMs);
    if (pushResult.rotated) {
      return SessionEvent::SlotUpdated;
    }
    if (pushResult.isFull) {
      return beginTrial(nowMs);
    }
    return SessionEvent::SlotUpdated;
  }

 private:
  SessionState state_;
  unsigned long lastActivityAtMs_ = 0;

  void markActivity(unsigned long nowMs) { lastActivityAtMs_ = nowMs; }

  SessionEvent beginTrial(unsigned long nowMs) {
    state_.lastMatch = evaluateCombo(state_.buffer);
    state_.lastMisfire = state_.lastMatch.misfire;
    state_.phase = SessionPhase::Summoned;
    state_.phaseStartedAtMs = nowMs;
    state_.readerEmptySinceMs = 0;
    return SessionEvent::AutoTrial;
  }

  SessionEvent tickWaitingCommit(unsigned long nowMs) {
    if (state_.readerEmptySinceMs == 0) {
      return SessionEvent::None;
    }

    const unsigned long emptyFor = nowMs - state_.readerEmptySinceMs;

    if (state_.buffer.count() > 0 && emptyFor >= kCommitDelayMs) {
      return beginTrial(nowMs);
    }

    if (emptyFor >= kAbortDelayMs) {
      state_.buffer.clear();
      state_.lastMatch = {};
      state_.lastMisfire = false;
      state_.phase = SessionPhase::Idle;
      return SessionEvent::Aborted;
    }

    return SessionEvent::None;
  }

  SessionEvent tickAbortWhileIdle(unsigned long nowMs) {
    if (state_.buffer.count() == 0) {
      return SessionEvent::None;
    }
    if (nowMs - lastActivityAtMs_ >= kAbortDelayMs) {
      state_.buffer.clear();
      return SessionEvent::Aborted;
    }
    return SessionEvent::None;
  }
};

}  // namespace game
