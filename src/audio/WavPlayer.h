#pragma once

// WavPlayer — SD カード上の WAV ファイルを Core2 スピーカーで再生。
// 44100 Hz / 16-bit PCM のみ対応。設定画面の音量をサンプル振幅に反映する。

#include <Arduino.h>

namespace audio {

enum class WavPlayResult { Completed, Cancelled, Failed };

class WavPlayer {
 public:
  void prepareSpeaker();
  // shouldCancel が true を返すと再生を中断 (召喚 SE スキップ用)
  WavPlayResult playFile(const char* path, bool (*shouldCancel)() = nullptr);
  void playTestTone();

 private:
  bool speakerPrepared_ = false;
};

}  // namespace audio
