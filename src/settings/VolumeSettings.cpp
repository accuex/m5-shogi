// VolumeSettings.cpp — ESP32 Preferences (NVS) への音量読み書き

#include "VolumeSettings.h"

#if defined(__has_include) && __has_include(<Preferences.h>)
#include <Preferences.h>
#else
#include <cstdint>

// Stub for IDE/clangd when Arduino-ESP32 headers are unavailable.
class Preferences {
 public:
  bool begin(const char* /*name*/, bool /*readOnly*/, const char* /*partition*/ = nullptr) { return true; }
  void putUChar(const char* /*key*/, uint8_t /*value*/) {}
  uint8_t getUChar(const char* /*key*/, uint8_t defaultValue) const { return defaultValue; }
};
#endif

namespace settings {

namespace {

constexpr const char* kPrefsNamespace = "m5shogi";
constexpr const char* kVolumeKey = "volume";

Preferences prefs;
uint8_t cachedVolume = kDefaultVolumePercent;
bool ready = false;

uint8_t clampVolume(uint8_t percent) {
  if (percent < kMinVolumePercent) {
    return kMinVolumePercent;
  }
  if (percent > kMaxVolumePercent) {
    return kMaxVolumePercent;
  }
  return percent;
}

void persistVolume() {
  if (!ready) {
    return;
  }
  prefs.putUChar(kVolumeKey, cachedVolume);
}

}  // namespace

void beginVolumeSettings() {
  if (ready) {
    return;
  }
  prefs.begin(kPrefsNamespace, false);
  cachedVolume = clampVolume(prefs.getUChar(kVolumeKey, kDefaultVolumePercent));
  ready = true;
}

uint8_t volumePercent() {
  return cachedVolume;
}

void setVolumePercent(uint8_t percent) {
  cachedVolume = clampVolume(percent);
  persistVolume();
}

void adjustVolume(int deltaPercent) {
  const int next = static_cast<int>(cachedVolume) + deltaPercent;
  if (next < kMinVolumePercent) {
    setVolumePercent(kMinVolumePercent);
    return;
  }
  if (next > kMaxVolumePercent) {
    setVolumePercent(kMaxVolumePercent);
    return;
  }
  setVolumePercent(static_cast<uint8_t>(next));
}

}  // namespace settings
