#pragma once

// VolumeSettings — NVS (Preferences) に永続化する音量設定 (0〜100%)。
// WavPlayer が PCM 振幅に反映する。

#include <Arduino.h>

namespace settings {

constexpr uint8_t kDefaultVolumePercent = 80;
constexpr uint8_t kMinVolumePercent = 0;
constexpr uint8_t kMaxVolumePercent = 100;
constexpr uint8_t kVolumeStepPercent = 5;  // 設定画面 +/- ボタンの刻み

void beginVolumeSettings();
uint8_t volumePercent();
void setVolumePercent(uint8_t percent);
void adjustVolume(int deltaPercent);

}  // namespace settings
