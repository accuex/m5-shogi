// main.cpp — M5-SHOGI ファームウェアのエントリポイント
//
// NFC 駒タグを読み取り、透過 OLED (Glass2) で召喚演出 → Core2 LCD にカード画像表示。
// Phase 1: 10 キャラ単体召喚。NULL 駒 (#10) で成りモードをトグル。
//
// ハード構成 (Port A デイジーチェーン):
//   Core2 → Glass2 (0x3C) → RFID2 (0x28)
// Glass2 と RFID2 は I2C バスを共有するため、NFC ポーリング前に OLED バスを解放する。

#include <Arduino.h>
#include <M5Core2.h>
#include <Wire.h>

#include "audio/WavPlayer.h"
#include "diag/I2cScanner.h"
#include "diag/SerialLog.h"
#include "game/AssetPaths.h"
#include "game/PromotedMode.h"
#include "game/TagImageRegistry.h"
#include "glass/GlassDisplay.h"
#include "nfc/NfcReader.h"
#include "settings/VolumeSettings.h"
#include "ui/DebugScreen.h"
#include "ui/IdleScreen.h"
#include "ui/SdCardScreen.h"
#include "ui/SettingsScreen.h"

namespace {

// --- Port A (Grove) ピン定義 ---
constexpr uint8_t kPortASdaPin = 32;
constexpr uint8_t kPortASclPin = 33;
constexpr uint8_t kGlassI2cAddress = 0x3C;
constexpr uint8_t kRfidI2cAddress = 0x28;
constexpr uint32_t kPortAI2cClockHz = 100000;       // 通常時 I2C クロック (100 kHz)
constexpr unsigned long kNfcPollIntervalMs = 150;   // NFC ポーリング間隔
constexpr unsigned long kTagRemovalHoldMs = 5000;   // タグ離脱後、召喚解除までの猶予

nfc::NfcReader nfcReader;
glass::GlassDisplay glassDisplay;
ui::DebugScreen debugScreen;
ui::IdleScreen idleScreen;
ui::SdCardScreen sdCardScreen;
ui::SettingsScreen settingsScreen;
audio::WavPlayer wavPlayer;

enum class AppMode { Game, Settings };
AppMode appMode = AppMode::Game;
bool touchWasPressed = false;          // タッチのエッジ検出用
bool playbackTouchWasPressed = false;  // 召喚 SE 再生中のスキップ用

bool sdReady = false;
bool speakerReady = false;

// 周辺機器の初期化結果
bool oledReady = false;
bool oledSeenOnBus = false;
bool rfidReady = false;
bool rfidSeenOnBus = false;
uint8_t rfidVersion = 0;
char i2cSummary[48] = "none";
uint8_t i2cAddresses[diag::kMaxI2cDevices]{};
uint8_t i2cDeviceCount = 0;

// --- 召喚・NULL 駒状態 ---
nfc::TagUid lastUid{};
bool summonActive = false;           // タグがリーダー上にある間 true
bool nullTagPresent = false;         // NULL 駒が現在置かれているか
bool nullToggleCardVisible = false;  // NULL トグル後 M5 にカード表示中
unsigned long tagLostAtMs = 0;
unsigned long lastNfcPollAtMs = 0;

// Port A の I2C バスを初期化 (Glass2 / RFID2 共用)
void setupPortABus() {
  Wire.begin(kPortASdaPin, kPortASclPin);
  Wire.setClock(kPortAI2cClockHz);
  delay(20);
}

void scanPortABus() {
  i2cDeviceCount = diag::scanI2cBus(Wire, i2cAddresses, diag::kMaxI2cDevices);
  diag::formatI2cAddresses(i2cAddresses, i2cDeviceCount, i2cSummary, sizeof(i2cSummary));
  rfidSeenOnBus = diag::hasI2cAddress(i2cAddresses, i2cDeviceCount, kRfidI2cAddress);
  oledSeenOnBus = diag::hasI2cAddress(i2cAddresses, i2cDeviceCount, kGlassI2cAddress);
}

bool initRfid() {
  uint8_t version = 0;
  const bool ok = nfcReader.begin(&version);
  rfidVersion = version;
  if (ok) {
    diag::logf("RFID ready (version 0x%02X)\n", version);
  } else {
    diag::logf("RFID init failed (version 0x%02X, expect 0x92)\n", version);
  }
  return ok;
}

// OLED 使用後に I2C バスを RFID 側へ返却する。
// Glass2 がバスを掴んだままだと MFRC522 が応答しない。
void restoreRfidBus(bool reinitChip) {
  if (oledReady) {
    glassDisplay.releaseBus();
  }
  setupPortABus();
  if (reinitChip) {
    rfidReady = initRfid();
  }
}

// Core2 LCD の表示状態
enum class UiScreen { None, Waiting, Tag, Card };
enum class WaitingView { Attract, Debug };  // 待機中: アトラクト / デバッグ情報

UiScreen renderedScreen = UiScreen::None;
WaitingView waitingView = WaitingView::Attract;
nfc::TagUid renderedUid{};
const game::TagImageEntry* renderedImage = nullptr;

// タグ検出直後に再生する短い react SE のパスを解決する。
// 個別ファイルが無ければ /cards/react.wav にフォールバック。
const char* resolveReactWavPath(const game::TagImageEntry* entry) {
  char basePath[game::kAssetPathBufferSize]{};
  char nariPath[game::kAssetPathBufferSize]{};
  const bool promoted = game::promotedMode();
  const bool strictNari = promoted && game::requiresStrictNariAssets(entry);
  if (entry != nullptr && entry->stem != nullptr) {
    const char* reactPath = game::resolveEntryAssetPath(entry, game::kReactWavSuffix, promoted,
                                                        strictNari, basePath, nariPath,
                                                        sizeof(basePath));
    if (reactPath != nullptr && SD.exists(reactPath)) {
      return reactPath;
    }
  }
  if (!strictNari && SD.exists(game::kDefaultReactWavPath)) {
    return game::kDefaultReactWavPath;
  }
  return nullptr;
}

void showWaitingDebug() {
  debugScreen.showWaiting(rfidReady, oledReady, i2cSummary, rfidSeenOnBus, rfidVersion);
}

// 待機画面へ遷移 (Glass OLED 待機表示 + Core2 idle アニメ)
void enterWaitingState() {
  renderedScreen = UiScreen::Waiting;
  renderedUid = nfc::TagUid{};
  renderedImage = nullptr;
  waitingView = WaitingView::Attract;
  if (oledReady) {
    glassDisplay.showStandby(game::promotedMode());
    restoreRfidBus(true);
  }
  idleScreen.reset();
}

// NULL 駒 (#10) 検出時: 成りモードをトグルし、OLED → M5 LCD の順で表示。
void handleNullToggle() {
  const game::TagImageEntry* nullEntry = game::lookupNullToggleEntry();
  const bool promoted = game::promotedMode();
  const char* reactPath = resolveReactWavPath(nullEntry);
  if (speakerReady && sdReady && reactPath != nullptr) {
    const audio::WavPlayResult result = wavPlayer.playFile(reactPath);
    if (result == audio::WavPlayResult::Completed) {
      diag::logf("Null toggle react: %s\n", reactPath);
    }
  }
  if (oledReady) {
    glassDisplay.showPromotedToggle(promoted);
    restoreRfidBus(true);
  }
  if (nullEntry != nullptr) {
    sdCardScreen.showCard(*nullEntry, promoted);
  }
  diag::logf("Promoted mode: %s\n", promoted ? "ON" : "OFF");
}

// 召喚演出: react SE → Glass OLED アニメーション
void runSummonIntro(const nfc::TagUid& uid, const game::TagImageEntry* entry, const char* spiritName) {
  const char* reactPath = resolveReactWavPath(entry);
  if (speakerReady && sdReady && reactPath != nullptr) {
    const audio::WavPlayResult result = wavPlayer.playFile(reactPath);
    if (result == audio::WavPlayResult::Completed) {
      diag::logf("React WAV: %s\n", reactPath);
    } else if (result == audio::WavPlayResult::Failed) {
      diag::logf("React WAV failed: %s\n", reactPath);
    }
  }

  if (oledReady) {
    glassDisplay.showSummonEffect(uid, spiritName, game::promotedMode());
    restoreRfidBus(true);
  }
}

// 長い召喚 SE を再生。タッチでスキップ可能。
void playSummonSound(const game::TagImageEntry* entry) {
  if (!speakerReady || !sdReady || entry == nullptr || entry->stem == nullptr) {
    return;
  }
  char basePath[game::kAssetPathBufferSize]{};
  char nariPath[game::kAssetPathBufferSize]{};
  const bool strictNari = game::promotedMode() && game::requiresStrictNariAssets(entry);
  const char* summonPath = game::resolveEntryAssetPath(entry, game::kSummonWavSuffix,
                                                       game::promotedMode(), strictNari, basePath,
                                                       nariPath, sizeof(basePath));
  if (summonPath == nullptr || !SD.exists(summonPath)) {
    if (strictNari) {
      diag::logLine("Summon WAV missing (NARI)\n");
    } else {
      game::buildCardAssetPath(entry->stem, game::kSummonWavSuffix, basePath, sizeof(basePath));
      diag::logf("Summon WAV missing: %s\n", basePath);
    }
    return;
  }
  playbackTouchWasPressed = false;
  const audio::WavPlayResult result = wavPlayer.playFile(summonPath, []() {
    M5.update();
    const TouchPoint_t pos = M5.Touch.getPressPoint();
    const bool pressed = pos.x >= 0;
    const bool cancel = pressed && !playbackTouchWasPressed;
    playbackTouchWasPressed = pressed;
    return cancel;
  });
  if (result == audio::WavPlayResult::Completed) {
    diag::logf("Summon WAV: %s\n", summonPath);
  } else if (result == audio::WavPlayResult::Cancelled) {
    diag::logLine("Summon WAV cancelled\n");
    touchWasPressed = true;
  } else {
    diag::logf("Summon WAV failed: %s\n", summonPath);
  }
}

// 現在の NFC / 召喚状態に応じて Core2 LCD と Glass OLED を更新する。
void drawUi() {
  if (summonActive) {
    if (game::isNullToggleUid(lastUid)) {
      return;  // NULL 駒は handleNullTogglePresent で別処理
    }

    const game::TagImageEntry* image = game::lookupTagImage(lastUid);
    if (image != nullptr && !game::isNullToggleEntry(image)) {
      const char* spiritName = image->nameEn;
      const char* spiritNameJa = image->nameJa;
      game::resolveDisplayNames(image, game::promotedMode(), spiritName, spiritNameJa);
      (void)spiritNameJa;

      if (renderedScreen == UiScreen::Card && renderedUid.equals(lastUid) && renderedImage == image) {
        return;
      }
      renderedScreen = UiScreen::Card;
      renderedUid = lastUid;
      renderedImage = image;
      runSummonIntro(lastUid, image, spiritName);
      sdCardScreen.showCard(*image, game::promotedMode());
      playSummonSound(image);
      restoreRfidBus(true);
      return;
    }

    if (renderedScreen == UiScreen::Tag && renderedUid.equals(lastUid)) {
      return;
    }
    renderedScreen = UiScreen::Tag;
    renderedUid = lastUid;
    renderedImage = nullptr;
    runSummonIntro(lastUid, nullptr, "");
    debugScreen.showTag(lastUid, oledReady);
    return;
  }

  if (renderedScreen == UiScreen::Waiting) {
    return;
  }
  enterWaitingState();
}

void openSettings() {
  appMode = AppMode::Settings;
  settingsScreen.show();
}

void closeSettings() {
  appMode = AppMode::Game;
  renderedScreen = UiScreen::None;
  drawUi();
}

void handleSettingsTouch(const TouchPoint_t& pos) {
  switch (settingsScreen.handleTap(pos.x, pos.y)) {
    case ui::SettingsAction::VolumeDown:
      settings::adjustVolume(-static_cast<int>(settings::kVolumeStepPercent));
      settingsScreen.show();
      diag::logf("Volume: %u%%\n", settings::volumePercent());
      break;
    case ui::SettingsAction::VolumeUp:
      settings::adjustVolume(static_cast<int>(settings::kVolumeStepPercent));
      settingsScreen.show();
      diag::logf("Volume: %u%%\n", settings::volumePercent());
      break;
    case ui::SettingsAction::TestSound:
      wavPlayer.prepareSpeaker();
      wavPlayer.playTestTone();
      break;
    case ui::SettingsAction::Back:
      closeSettings();
      break;
    case ui::SettingsAction::None:
      break;
  }
}

void handleGameTouch(const TouchPoint_t& pos) {
  if (appMode != AppMode::Game || summonActive || renderedScreen != UiScreen::Waiting) {
    return;
  }

  if (waitingView == WaitingView::Debug) {
    if (ui::SettingsScreen::isGearTap(pos.x, pos.y)) {
      openSettings();
      return;
    }
    waitingView = WaitingView::Attract;
    idleScreen.reset();
    return;
  }

  waitingView = WaitingView::Debug;
  showWaitingDebug();
}

void handleTouchInput() {
  const TouchPoint_t pos = M5.Touch.getPressPoint();
  const bool pressed = pos.x >= 0;
  if (pressed && !touchWasPressed) {
    if (appMode == AppMode::Settings) {
      handleSettingsTouch(pos);
    } else {
      handleGameTouch(pos);
    }
  }
  touchWasPressed = pressed;
}

// タグ離脱猶予経過後、召喚状態を解除して待機画面へ
void clearSummon() {
  if (!summonActive) {
    return;
  }
  nfcReader.releaseTag();
  summonActive = false;
  tagLostAtMs = 0;
  lastUid = nfc::TagUid{};
  drawUi();
}

// NULL 駒が新規に置かれた瞬間 (連続検出の debounce 済み)
void handleNullTogglePresent() {
  game::togglePromotedMode();
  summonActive = false;
  tagLostAtMs = 0;
  lastUid = nfc::TagUid{};
  renderedScreen = UiScreen::Card;
  renderedImage = game::lookupNullToggleEntry();
  nullToggleCardVisible = true;
  handleNullToggle();
  waitingView = WaitingView::Attract;
}

// NFC リーダーを定期ポーリングし、タグ検出 / 離脱 / NULL トグルを処理する。
void pollNfc(unsigned long nowMs) {
  if (!rfidReady || nowMs - lastNfcPollAtMs < kNfcPollIntervalMs) {
    return;
  }
  lastNfcPollAtMs = nowMs;
  if (oledReady) {
    restoreRfidBus(false);
  }

  if (summonActive && tagLostAtMs != 0 && nowMs - tagLostAtMs >= kTagRemovalHoldMs) {
    clearSummon();
    return;
  }

  nfc::TagUid uid;
  if (!nfcReader.poll(&uid)) {
    const bool wasNullPresent = nullTagPresent;
    nullTagPresent = false;
    // NULL 駒を離したら M5 カード表示を終了して idle アニメへ
    if (wasNullPresent && nullToggleCardVisible) {
      nullToggleCardVisible = false;
      enterWaitingState();
    }
    if (summonActive && tagLostAtMs == 0) {
      tagLostAtMs = nowMs;  // 離脱タイマー開始
    }
    return;
  }

  tagLostAtMs = 0;

  // NULL 駒: 初回検出時のみトグル (置きっぱなしでは連続トグルしない)
  if (game::isNullToggleUid(uid)) {
    if (!nullTagPresent) {
      nullTagPresent = true;
      handleNullTogglePresent();
    }
    return;
  }

  nullTagPresent = false;

  if (!summonActive || !uid.equals(lastUid)) {
    lastUid = uid;
    summonActive = true;
    drawUi();
    const game::TagImageEntry* entry = game::lookupTagImage(uid);
    if (entry != nullptr && !game::isNullToggleEntry(entry)) {
      const char* spiritName = entry->nameEn;
      const char* spiritNameJa = entry->nameJa;
      game::resolveDisplayNames(entry, game::promotedMode(), spiritName, spiritNameJa);
      (void)spiritNameJa;
      diag::logf("NFC summon [%s]: %s\n", spiritName, uid.toHexString().c_str());
    } else {
      diag::logf("NFC tag (unregistered): %s\n", uid.toHexString().c_str());
    }
  }
}

}  // namespace

void setup() {
  Serial.begin(115200);
  delay(200);
  diag::logLine("\n");
  diag::logLine("m5-shogi tag+oled test\n");

  M5.begin(true, true, true, true, mbus_mode_t::kMBusModeOutput, true);
  M5.Axp.ScreenBreath(9);
  settings::beginVolumeSettings();
  M5.Axp.SetSpkEnable(true);
  wavPlayer.prepareSpeaker();
  speakerReady = true;
  sdReady = SD.cardType() != CARD_NONE;
  sdCardScreen.setSdReady(sdReady);
  if (sdReady) {
    diag::logLine("SD card ready\n");
  } else {
    diag::logLine("SD card not detected\n");
  }
  debugScreen.begin();
  idleScreen.begin();

  setupPortABus();
  scanPortABus();

  if (rfidSeenOnBus) {
    rfidReady = initRfid();
  }

  const bool glassOnBus = oledSeenOnBus;
  if (glassOnBus) {
    oledReady = glassDisplay.begin();
    if (oledReady) {
      diag::logLine("Glass OLED ready\n");
      glassDisplay.showSelfTest();
      delay(1500);
    } else {
      diag::logLine("Glass OLED init failed (0x3C seen but driver init failed)\n");
    }
    restoreRfidBus(true);
    scanPortABus();
  } else {
    diag::logLine("Glass OLED skipped (0x3C not on I2C bus)\n");
  }

  if (!rfidSeenOnBus) {
    diag::logLine("RFID not detected on I2C (check 0x28 on Port A)\n");
  }

  if (oledReady) {
    glassDisplay.showBoot(oledReady, rfidReady);
    restoreRfidBus(true);
  }
  debugScreen.showBoot(oledReady, rfidReady, sdReady, i2cSummary, rfidVersion);
  delay(2500);
  drawUi();
}

void loop() {
  M5.update();
  handleTouchInput();
  if (appMode == AppMode::Settings) {
    return;
  }
  if (!summonActive && renderedScreen == UiScreen::Waiting && waitingView == WaitingView::Attract) {
    idleScreen.tick(millis());
  }
  pollNfc(millis());
}
