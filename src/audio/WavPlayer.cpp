// WavPlayer.cpp — RIFF/WAVE パーサ + I2S スピーカー出力

#include "WavPlayer.h"

#include <M5Core2.h>
#include <SD.h>
#include <math.h>

#include "diag/SerialLog.h"
#include "settings/VolumeSettings.h"

namespace audio {

namespace {

struct WavInfo {
  uint16_t audioFormat = 0;
  uint16_t channels = 0;
  uint32_t sampleRate = 0;
  uint16_t bitsPerSample = 0;
};

// RIFF チャンクヘッダ (4 バイト ID + 4 バイト size) を読む
bool readChunkHeader(File& file, char outId[4], uint32_t& outSize) {
  if (file.read(reinterpret_cast<uint8_t*>(outId), 4) != 4) {
    return false;
  }
  if (file.read(reinterpret_cast<uint8_t*>(&outSize), 4) != 4) {
    return false;
  }
  return true;
}

void skipChunk(File& file, uint32_t size) {
  file.seek(file.position() + size);
  if ((size & 1U) != 0U) {
    file.seek(file.position() + 1);
  }
}

bool parseFmtChunk(File& file, uint32_t size, WavInfo& info) {
  if (size < 16) {
    return false;
  }

  file.read(reinterpret_cast<uint8_t*>(&info.audioFormat), sizeof(info.audioFormat));
  file.read(reinterpret_cast<uint8_t*>(&info.channels), sizeof(info.channels));
  file.read(reinterpret_cast<uint8_t*>(&info.sampleRate), sizeof(info.sampleRate));
  file.seek(file.position() + 4);  // bytePerSec
  file.seek(file.position() + 2);  // blockAlign
  file.read(reinterpret_cast<uint8_t*>(&info.bitsPerSample), sizeof(info.bitsPerSample));
  if (size > 16) {
    file.seek(file.position() + (size - 16));
  }
  return true;
}

// fmt チャンクを解析し、data チャンク先頭まで seek する
bool seekPcmData(File& file, WavInfo& info) {
  file.seek(0);

  char riff[4];
  uint32_t riffSize = 0;
  if (file.read(reinterpret_cast<uint8_t*>(riff), 4) != 4 || memcmp(riff, "RIFF", 4) != 0) {
    diag::logLine("WAV: missing RIFF\n");
    return false;
  }
  if (file.read(reinterpret_cast<uint8_t*>(&riffSize), 4) != 4) {
    diag::logLine("WAV: missing RIFF size\n");
    return false;
  }

  char wave[4];
  if (file.read(reinterpret_cast<uint8_t*>(wave), 4) != 4 || memcmp(wave, "WAVE", 4) != 0) {
    diag::logLine("WAV: missing WAVE\n");
    return false;
  }

  bool hasFmt = false;
  bool hasData = false;
  const uint32_t riffEnd = 8 + riffSize;

  while (file.position() + 8 <= riffEnd) {
    char chunkId[4];
    uint32_t chunkSize = 0;
    if (!readChunkHeader(file, chunkId, chunkSize)) {
      break;
    }

    if (memcmp(chunkId, "fmt ", 4) == 0) {
      if (!parseFmtChunk(file, chunkSize, info)) {
        diag::logLine("WAV: invalid fmt chunk\n");
        return false;
      }
      hasFmt = true;
      continue;
    }

    if (memcmp(chunkId, "data", 4) == 0) {
      if (!hasFmt) {
        diag::logLine("WAV: data before fmt\n");
        return false;
      }
      hasData = true;
      return true;
    }

    skipChunk(file, chunkSize);
  }

  if (!hasFmt) {
    diag::logLine("WAV: fmt chunk not found\n");
  } else {
    diag::logLine("WAV: data chunk not found\n");
  }
  return false;
}

bool validateWavInfo(const WavInfo& info) {
  if (info.audioFormat != 1) {
    diag::logf("WAV: need PCM (got format %u)\n", info.audioFormat);
    return false;
  }
  if (info.sampleRate != 44100) {
    diag::logf("WAV: need 44100 Hz (got %lu)\n", static_cast<unsigned long>(info.sampleRate));
    return false;
  }
  if (info.bitsPerSample != 16) {
    diag::logf("WAV: need 16-bit (got %u)\n", info.bitsPerSample);
    return false;
  }
  if (info.channels != 1 && info.channels != 2) {
    diag::logf("WAV: need mono or stereo (got %u ch)\n", info.channels);
    return false;
  }
  return true;
}

// 設定音量 (0〜100%) を 16-bit PCM サンプルに乗算
void applyVolume(uint8_t* buffer, size_t byteCount) {
  const uint8_t volume = settings::volumePercent();
  if (volume >= settings::kMaxVolumePercent) {
    return;
  }
  if (volume == 0) {
    memset(buffer, 0, byteCount);
    return;
  }

  auto* samples = reinterpret_cast<int16_t*>(buffer);
  const size_t sampleCount = byteCount / 2;
  for (size_t i = 0; i < sampleCount; ++i) {
    const int32_t scaled = (static_cast<int32_t>(samples[i]) * volume) / 100;
    samples[i] = static_cast<int16_t>(scaled);
  }
}

bool pollCancel(bool (*shouldCancel)()) {
  if (shouldCancel == nullptr) {
    return false;
  }
  return shouldCancel();
}

bool playMonoPcm(File& file, bool (*shouldCancel)()) {
  uint8_t buffer[1024];
  while (file.available()) {
    if (pollCancel(shouldCancel)) {
      return true;
    }
    const size_t readBytes = file.read(buffer, sizeof(buffer));
    if (readBytes == 0) {
      break;
    }
    applyVolume(buffer, readBytes);
    M5.Spk.PlaySound(buffer, readBytes);
  }
  return false;
}

// ステレオ WAV は L チャンネルのみ抽出してモノラル再生
bool playStereoPcmAsMono(File& file, bool (*shouldCancel)()) {
  uint8_t stereoBuffer[1024];
  uint8_t monoBuffer[512];

  while (file.available()) {
    if (pollCancel(shouldCancel)) {
      return true;
    }
    const size_t readBytes = file.read(stereoBuffer, sizeof(stereoBuffer));
    if (readBytes < 4) {
      break;
    }

    const size_t frameCount = readBytes / 4;
    for (size_t i = 0; i < frameCount; ++i) {
      monoBuffer[i * 2] = stereoBuffer[i * 4];
      monoBuffer[i * 2 + 1] = stereoBuffer[i * 4 + 1];
    }

    const size_t monoBytes = frameCount * 2;
    applyVolume(monoBuffer, monoBytes);
    M5.Spk.PlaySound(monoBuffer, monoBytes);
  }
  return false;
}

}  // namespace

void WavPlayer::prepareSpeaker() {
  M5.Axp.SetSpkEnable(true);
  if (!speakerPrepared_) {
    M5.Spk.InitI2SSpeakOrMic(MODE_SPK);
    speakerPrepared_ = true;
  }
}

WavPlayResult WavPlayer::playFile(const char* path, bool (*shouldCancel)()) {
  if (path == nullptr) {
    diag::logLine("WAV: path is null\n");
    return WavPlayResult::Failed;
  }
  if (!SD.exists(path)) {
    diag::logf("WAV: file not found: %s\n", path);
    return WavPlayResult::Failed;
  }

  File file = SD.open(path, FILE_READ);
  if (!file) {
    diag::logf("WAV: open failed: %s\n", path);
    return WavPlayResult::Failed;
  }

  WavInfo info;
  if (!seekPcmData(file, info)) {
    file.close();
    return WavPlayResult::Failed;
  }
  if (!validateWavInfo(info)) {
    diag::logLine("WAV: use ffmpeg -i in.wav -vn -ac 1 -ar 44100 -acodec pcm_s16le out.wav\n");
    file.close();
    return WavPlayResult::Failed;
  }

  prepareSpeaker();
  diag::logf("WAV: play %s (%u ch, %lu Hz)\n", path, info.channels,
             static_cast<unsigned long>(info.sampleRate));

  const bool cancelled =
      info.channels == 1 ? playMonoPcm(file, shouldCancel) : playStereoPcmAsMono(file, shouldCancel);

  file.close();
  return cancelled ? WavPlayResult::Cancelled : WavPlayResult::Completed;
}

void WavPlayer::playTestTone() {
  prepareSpeaker();

  constexpr uint32_t kSampleRate = 44100;
  constexpr uint32_t kDurationMs = 250;
  constexpr uint32_t kFreqHz = 1000;
  constexpr int16_t kAmplitude = 12000;
  const uint32_t totalSamples = (kSampleRate * kDurationMs) / 1000;

  int16_t buffer[256];
  uint32_t sampleIndex = 0;
  while (sampleIndex < totalSamples) {
    const size_t maxChunk = sizeof(buffer) / sizeof(int16_t);
    const size_t remaining = totalSamples - sampleIndex;
    const size_t chunkSamples = maxChunk < remaining ? maxChunk : remaining;
    for (size_t i = 0; i < chunkSamples; ++i) {
      const float t = static_cast<float>(sampleIndex + i) / static_cast<float>(kSampleRate);
      buffer[i] = static_cast<int16_t>(kAmplitude * sinf(2.0f * static_cast<float>(M_PI) * kFreqHz * t));
    }

    const size_t chunkBytes = chunkSamples * sizeof(int16_t);
    applyVolume(reinterpret_cast<uint8_t*>(buffer), chunkBytes);
    M5.Spk.PlaySound(reinterpret_cast<uint8_t*>(buffer), chunkBytes);
    sampleIndex += chunkSamples;
  }
}

}  // namespace audio
