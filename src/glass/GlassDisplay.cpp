// GlassDisplay.cpp — Glass2 向け描画・召喚演出アニメーション実装
//
// 演出中は I2C を 400 kHz に上げてスプライトへダブルバッファ描画し、
// 終了後に 100 kHz へ戻して RFID との共存を維持する。

#include "GlassDisplay.h"

#include "GlassDraw.h"
#include <M5GFX.h>
#include <M5UnitGLASS2.h>
#include <math.h>

namespace glass {

namespace {

constexpr uint8_t kGlassI2cAddress = 0x3C;
constexpr uint8_t kPortASdaPin = 32;
constexpr uint8_t kPortASclPin = 33;
constexpr uint32_t kPortAI2cClockHz = 100000;   // 通常表示時
constexpr uint32_t kEffectI2cClockHz = 400000;  // 演出アニメ中 (高速転送)
constexpr int16_t kGlassWidth = 128;
constexpr int16_t kGlassHeight = 64;

using FrameDrawer = void (*)(GlassDraw&, uint8_t);  // アニメ 1 フレーム描画関数

constexpr int16_t kCenterX = 64;
constexpr int16_t kCenterY = 32;

// 召喚演出用: 四隅のコーナーブラケット
void drawCornerBrackets(GlassDraw& display, int16_t inset, int16_t arm) {
  display.drawLine(inset, inset, inset + arm, inset, WHITE);
  display.drawLine(inset, inset, inset, inset + arm, WHITE);

  display.drawLine(127 - inset, inset, 127 - inset - arm, inset, WHITE);
  display.drawLine(127 - inset, inset, 127 - inset, inset + arm, WHITE);

  display.drawLine(inset, 63 - inset, inset + arm, 63 - inset, WHITE);
  display.drawLine(inset, 63 - inset, inset, 63 - inset - arm, WHITE);

  display.drawLine(127 - inset, 63 - inset, 127 - inset - arm, 63 - inset, WHITE);
  display.drawLine(127 - inset, 63 - inset, 127 - inset, 63 - inset - arm, WHITE);
}

void drawProgressBar(GlassDraw& display, int16_t x, int16_t y, int16_t w, int16_t h, uint8_t percent) {
  display.drawRect(x, y, w, h, WHITE);
  const int16_t fillW = static_cast<int16_t>((w - 2) * percent / 100);
  if (fillW > 0) {
    display.fillRect(x + 1, y + 1, fillW, h - 2, WHITE);
  }
}

void drawRadarSweep(GlassDraw& display, float angleRad, int16_t radius) {
  display.drawCircle(kCenterX, kCenterY, radius, WHITE);
  display.drawCircle(kCenterX, kCenterY, radius - 6, WHITE);
  const int16_t x2 = kCenterX + static_cast<int16_t>(cosf(angleRad) * (radius - 2));
  const int16_t y2 = kCenterY + static_cast<int16_t>(sinf(angleRad) * (radius - 2));
  display.drawLine(kCenterX, kCenterY, x2, y2, WHITE);
}

void drawStarburst(GlassDraw& display, float baseAngleRad, uint8_t rays) {
  for (uint8_t i = 0; i < rays; ++i) {
    const float angle = baseAngleRad + (static_cast<float>(i) * 2.0f * static_cast<float>(M_PI) / rays);
    const int16_t x2 = kCenterX + static_cast<int16_t>(cosf(angle) * 28);
    const int16_t y2 = kCenterY + static_cast<int16_t>(sinf(angle) * 28);
    display.drawLine(kCenterX, kCenterY, x2, y2, WHITE);
  }
}

void formatUidLine(const nfc::TagUid& uid, uint8_t startByte, uint8_t endByte, char* out, size_t outSize) {
  if (outSize == 0) {
    return;
  }
  out[0] = '\0';
  if (uid.size == 0 || startByte >= uid.size) {
    return;
  }
  if (endByte >= uid.size) {
    endByte = uid.size - 1;
  }

  size_t pos = 0;
  for (uint8_t i = startByte; i <= endByte; ++i) {
    if (pos + 3 >= outSize) {
      break;
    }
    if (i > startByte) {
      out[pos++] = ':';
    }
    snprintf(out + pos, outSize - pos, "%02X", uid.bytes[i]);
    pos += 2;
  }
}

void formatUidLines(const nfc::TagUid& uid, char* line1, size_t line1Size, char* line2, size_t line2Size) {
  line1[0] = '\0';
  line2[0] = '\0';
  if (uid.size == 0) {
    return;
  }

  if (uid.size <= 4) {
    formatUidLine(uid, 0, static_cast<uint8_t>(uid.size - 1), line1, line1Size);
    return;
  }

  const uint8_t split = uid.size / 2;
  formatUidLine(uid, 0, static_cast<uint8_t>(split - 1), line1, line1Size);
  formatUidLine(uid, split, static_cast<uint8_t>(uid.size - 1), line2, line2Size);
}

// 召喚演出 Phase 1: システム起動風の収束アニメ
void playConvergeFrame(GlassDraw& display, uint8_t frame) {
  display.fillScreen(BLACK);
  const int16_t inset = static_cast<int16_t>(frame) * 5;
  drawCornerBrackets(display, inset, 8);
  display.drawRect(52 - frame, 24 - frame / 2, 16 + frame * 2, 16 + frame, WHITE);
  display.setTextSize(1);
  display.setTextColor(WHITE, BLACK);
  display.setCursor(30, 4);
  display.print("SYSTEM BOOT");
  display.setCursor(24, 54);
  display.print("INITIALIZING");
  drawProgressBar(display, 16, 44, 96, 8, static_cast<uint8_t>((frame + 1) * 12));
}

// 召喚演出 Phase 2: レーダースキャン
void playScanFrame(GlassDraw& display, uint8_t frame) {
  display.fillScreen(BLACK);
  drawRadarSweep(display, static_cast<float>(frame) * 0.55f, 22);
  display.setTextSize(1);
  display.setTextColor(WHITE, BLACK);
  display.setCursor(34, 2);
  display.print("TAG LOCK");
  display.setCursor(24, 54);
  display.print("SCANNING");
  for (uint8_t i = 0; i <= frame % 3; ++i) {
    display.print(".");
  }
}

// 召喚演出 Phase 3: SUMMON フラッシュ (反転点滅)
void playSummonFlashFrame(GlassDraw& display, uint8_t frame) {
  const bool inverted = (frame % 2) == 1;
  display.fillScreen(inverted ? WHITE : BLACK);
  display.setTextColor(inverted ? BLACK : WHITE, inverted ? WHITE : BLACK);
  display.setTextSize(2);
  display.setCursor(8, 10);
  display.print("SUMMON");
  display.setTextSize(1);
  display.setCursor(20, 34);
  display.print(">>> LINK START <<<");
  display.setCursor(28, 48);
  display.print("CHARGING SPIRIT");
  drawProgressBar(display, 12, 56, 104, 6, static_cast<uint8_t>(20 + frame * 14));
}

// 召喚演出 Phase 4: 星型バースト → GO!
void playBurstFrame(GlassDraw& display, uint8_t frame) {
  display.fillScreen(BLACK);
  drawStarburst(display, static_cast<float>(frame) * 0.4f, 10);
  display.drawCircle(kCenterX, kCenterY, 6 + frame, WHITE);
  display.setTextSize(2);
  display.setTextColor(WHITE, BLACK);
  display.setCursor(34, 24);
  display.print("GO!");
  display.setTextSize(1);
  display.setCursor(18, 54);
  display.print("SOUL CONNECTED!!");
}

// 成りモード ON/OFF バッジ (右上)
void drawPromotedBadge(GlassDraw& display, bool promoted, int16_t x, int16_t y) {
  if (promoted) {
    display.fillRect(x, y, 34, 10, WHITE);
    display.setTextColor(BLACK, WHITE);
    display.setCursor(x + 2, y + 1);
    display.print("NARI");
  } else {
    display.drawRect(x, y, 34, 10, WHITE);
    display.setTextColor(WHITE, BLACK);
    display.setCursor(x + 4, y + 1);
    display.print("OFF");
  }
}

// 召喚完了画面: スピリット名 + UID 表示
void drawSummonResult(GlassDraw& display, const nfc::TagUid& uid, const char* spiritName, bool promoted) {
  display.fillScreen(BLACK);
  drawCornerBrackets(display, 2, 8);
  display.setTextColor(WHITE, BLACK);
  display.setTextSize(1);
  display.setCursor(18, 4);
  display.print("** SUMMON OK **");
  drawPromotedBadge(display, promoted, 90, 4);
  if (spiritName != nullptr && spiritName[0] != '\0') {
    display.setCursor(8, 18);
    display.print(spiritName);
  }
  display.setCursor(8, 32);
  display.print("SPIRIT ID");
  char uidLine1[20];
  char uidLine2[20];
  formatUidLines(uid, uidLine1, sizeof(uidLine1), uidLine2, sizeof(uidLine2));
  display.setCursor(8, 46);
  display.print(uidLine1);
  if (uidLine2[0] != '\0') {
    display.setCursor(8, 56);
    display.print(uidLine2);
  }
}

}  // namespace

struct GlassDisplay::Impl {
  M5UnitGLASS2 display;
  M5Canvas sprite{&display};
  bool spriteReady = false;

  void drawHeader(const char* text) {
    display.setCursor(0, 0);
    display.println(text);
    display.drawLine(0, 12, 128, 12, WHITE);
  }

  void wake() {
    display.initBus();
    display.wakeup();
    display.setTextColor(WHITE, BLACK);
    display.setTextSize(1);
  }

  void ensureSprite() {
    if (spriteReady) {
      return;
    }
    sprite.createSprite(kGlassWidth, kGlassHeight);
    sprite.setTextColor(WHITE, BLACK);
    sprite.setTextSize(1);
    spriteReady = true;
  }

  // 演出用: I2C 高速 + スプライトバッファ確保
  void beginEffectBus() {
    display.releaseBus();
    display.init(kPortASdaPin, kPortASclPin, kEffectI2cClockHz, 0, kGlassI2cAddress);
    wake();
    ensureSprite();
  }

  // 演出終了: I2C 通常速度へ復帰
  void endEffectBus() {
    display.releaseBus();
    display.init(kPortASdaPin, kPortASclPin, kPortAI2cClockHz, 0, kGlassI2cAddress);
    wake();
  }

  void pushFrame(FrameDrawer drawFn, uint8_t frame) {
    sprite.fillScreen(BLACK);
    GlassDraw canvas(sprite);
    drawFn(canvas, frame);
    sprite.pushSprite(0, 0);
  }
};

GlassDisplay::GlassDisplay() : impl_(new Impl()) {}

GlassDisplay::~GlassDisplay() { delete impl_; }

bool GlassDisplay::begin() {
  if (!impl_->display.init(kPortASdaPin, kPortASclPin, kPortAI2cClockHz, 0, kGlassI2cAddress)) {
    return false;
  }
  impl_->display.setTextColor(WHITE, BLACK);
  impl_->display.setTextSize(1);
  clear();
  return true;
}

void GlassDisplay::releaseBus() { impl_->display.releaseBus(); }

void GlassDisplay::initBus() { impl_->display.initBus(); }

void GlassDisplay::clear() {
  initBus();
  impl_->display.fillScreen(BLACK);
}

void GlassDisplay::turnOff() {
  initBus();
  impl_->display.fillScreen(BLACK);
  impl_->display.sleep();
}

void GlassDisplay::showSelfTest() {
  impl_->wake();
  impl_->display.drawRect(0, 0, 128, 64, WHITE);
  impl_->display.drawLine(0, 0, 127, 63, WHITE);
  impl_->display.drawLine(127, 0, 0, 63, WHITE);
  impl_->display.setCursor(24, 12);
  impl_->display.println("GLASS2");
  impl_->display.setCursor(34, 28);
  impl_->display.println("TEST");
  impl_->display.setCursor(20, 48);
  impl_->display.println("OLED OK");
}

void GlassDisplay::showBoot(bool oledOk, bool rfidOk) {
  impl_->wake();
  impl_->display.setTextSize(1);
  impl_->display.setCursor(0, 0);
  impl_->display.println("M5-SHOGI");
  impl_->display.printf("OLED: %s\n", oledOk ? "OK" : "NG");
  impl_->display.printf("RFID: %s\n", rfidOk ? "OK" : "NG");
  impl_->display.println("PLACE TAG");
}

void GlassDisplay::showStandby(bool promoted) {
  // 待機画面: 成りモード状態 (NARI ON / NORMAL) を常時表示
  impl_->wake();
  impl_->display.fillScreen(BLACK);
  impl_->display.drawLine(0, 12, 128, 12, WHITE);
  impl_->display.setTextSize(1);
  impl_->display.setTextColor(WHITE, BLACK);
  impl_->display.setCursor(24, 2);
  impl_->display.print("M5-SHOGI");
  impl_->display.setCursor(16, 18);
  impl_->display.print("PROMOTE MODE");
  impl_->display.setTextSize(2);
  if (promoted) {
    impl_->display.fillRect(14, 30, 100, 20, WHITE);
    impl_->display.setTextColor(BLACK, WHITE);
    impl_->display.setCursor(30, 34);
    impl_->display.print("NARI ON");
  } else {
    impl_->display.setTextColor(WHITE, BLACK);
    impl_->display.setCursor(22, 34);
    impl_->display.print("NORMAL");
  }
  impl_->display.setTextSize(1);
  impl_->display.setTextColor(WHITE, BLACK);
  impl_->display.setCursor(28, 54);
  impl_->display.print("PLACE PIECE");
}

void GlassDisplay::showPromotedToggle(bool promoted) {
  // NULL 駒トグル時のフィードバック (0.7 秒) → 待機画面へ
  impl_->wake();
  impl_->display.fillScreen(BLACK);
  impl_->display.setTextSize(1);
  impl_->display.setTextColor(WHITE, BLACK);
  impl_->display.setCursor(20, 6);
  impl_->display.print("NULL TOGGLE");
  impl_->display.setTextSize(2);
  impl_->display.setCursor(16, 22);
  impl_->display.print("PROMOTE");
  impl_->display.setTextSize(1);
  if (promoted) {
    impl_->display.fillRect(18, 44, 92, 14, WHITE);
    impl_->display.setTextColor(BLACK, WHITE);
    impl_->display.setCursor(34, 48);
    impl_->display.print(">>> ON <<<");
  } else {
    impl_->display.setTextColor(WHITE, BLACK);
    impl_->display.setCursor(30, 48);
    impl_->display.print(">>> OFF <<<");
  }
  delay(700);
  showStandby(promoted);
}

void GlassDisplay::showSummonEffect(const nfc::TagUid& uid, const char* spiritName, bool promoted) {
  // 召喚演出シーケンス: 収束 → スキャン → フラッシュ → バースト → 結果表示
  impl_->beginEffectBus();

  auto step = [&](FrameDrawer drawFn, uint8_t frame, uint8_t delayMs) {
    impl_->pushFrame(drawFn, frame);
    delay(delayMs);
  };

  for (uint8_t frame = 0; frame < 5; ++frame) {
    step(playConvergeFrame, frame, 30);
  }
  for (uint8_t frame = 0; frame < 8; ++frame) {
    step(playScanFrame, frame, 35);
  }
  for (uint8_t frame = 0; frame < 3; ++frame) {
    step(playSummonFlashFrame, frame, 50);
  }
  for (uint8_t frame = 0; frame < 5; ++frame) {
    step(playBurstFrame, frame, 40);
  }

  impl_->sprite.fillScreen(BLACK);
  {
    GlassDraw canvas(impl_->sprite);
    drawSummonResult(canvas, uid, spiritName, promoted);
  }
  impl_->sprite.pushSprite(0, 0);
  impl_->endEffectBus();
}

void GlassDisplay::showError(const char* message) {
  impl_->wake();
  impl_->display.fillScreen(BLACK);
  impl_->drawHeader("ERROR");
  impl_->display.setCursor(0, 20);
  impl_->display.println(message);
}

}  // namespace glass
