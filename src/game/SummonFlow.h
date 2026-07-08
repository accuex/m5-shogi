#pragma once

// SummonFlow — [将来] 検出→スキャン→解析→召喚のフェーズ遷移管理。

#include <Arduino.h>

#include "../nfc/NfcReader.h"
#include "MonsterDatabase.h"

namespace game {

enum class SummonPhase : uint8_t {
  Idle = 0,
  Detected,
  Scanning,
  Analyzing,
  Summoned,
};

struct SummonState {
  SummonPhase phase = SummonPhase::Idle;
  nfc::TagUid activeUid{};
  const Monster* monster = nullptr;
  unsigned long phaseStartedAtMs = 0;
  uint8_t scanProgress = 0;
  uint8_t analyzeStep = 0;
};

class SummonFlow {
 public:
  static constexpr unsigned long kDetectedHoldMs = 400;
  static constexpr unsigned long kScanStepMs = 80;
  static constexpr unsigned long kAnalyzeStepMs = 650;
  static constexpr unsigned long kSummonedHoldMs = 2500;

  void reset() {
    state_.phase = SummonPhase::Idle;
    state_.activeUid = nfc::TagUid{};
    state_.monster = nullptr;
    state_.phaseStartedAtMs = 0;
    state_.scanProgress = 0;
    state_.analyzeStep = 0;
  }

  const SummonState& state() const { return state_; }

  bool onTagDetected(const nfc::TagUid& uid, unsigned long nowMs) {
    if (state_.phase != SummonPhase::Idle && state_.phase != SummonPhase::Summoned) {
      return false;
    }

    if (state_.phase == SummonPhase::Summoned && state_.activeUid.equals(uid)) {
      return false;
    }

    state_.phase = SummonPhase::Detected;
    state_.activeUid = uid;
    state_.monster = &lookupMonster(uid);
    state_.phaseStartedAtMs = nowMs;
    state_.scanProgress = 0;
    state_.analyzeStep = 0;
    return true;
  }

  bool tick(unsigned long nowMs) {
    switch (state_.phase) {
      case SummonPhase::Idle:
      case SummonPhase::Summoned:
        return false;

      case SummonPhase::Detected:
        if (nowMs - state_.phaseStartedAtMs >= kDetectedHoldMs) {
          enterPhase(SummonPhase::Scanning, nowMs);
          return true;
        }
        return false;

      case SummonPhase::Scanning: {
        const unsigned long elapsed = nowMs - state_.phaseStartedAtMs;
        const uint8_t nextProgress =
            static_cast<uint8_t>(min(100UL, elapsed / kScanStepMs));
        if (nextProgress != state_.scanProgress) {
          state_.scanProgress = nextProgress;
          if (state_.scanProgress >= 100) {
            enterPhase(SummonPhase::Analyzing, nowMs);
          }
          return true;
        }
        return false;
      }

      case SummonPhase::Analyzing:
        if (nowMs - state_.phaseStartedAtMs >= kAnalyzeStepMs) {
          state_.analyzeStep++;
          state_.phaseStartedAtMs = nowMs;
          if (state_.analyzeStep >= 3) {
            enterPhase(SummonPhase::Summoned, nowMs);
          }
          return true;
        }
        return false;
    }

    return false;
  }

  bool isBusy() const {
    return state_.phase != SummonPhase::Idle && state_.phase != SummonPhase::Summoned;
  }

 private:
  SummonState state_;

  void enterPhase(SummonPhase phase, unsigned long nowMs) {
    state_.phase = phase;
    state_.phaseStartedAtMs = nowMs;
    if (phase == SummonPhase::Scanning) {
      state_.scanProgress = 0;
    }
    if (phase == SummonPhase::Analyzing) {
      state_.analyzeStep = 0;
    }
  }
};

}  // namespace game
