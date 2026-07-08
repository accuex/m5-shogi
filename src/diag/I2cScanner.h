#pragma once

// I2cScanner — Port A I2C バスのデバイススキャンと結果フォーマット。
// 起動時に Glass2 (0x3C) / RFID2 (0x28) の存在確認に使用。

#include <Arduino.h>
#include <Wire.h>

namespace diag {

constexpr uint8_t kMaxI2cDevices = 8;

uint8_t scanI2cBus(TwoWire& wire, uint8_t* outAddresses, uint8_t maxAddresses);

inline bool hasI2cAddress(const uint8_t* addresses, uint8_t count, uint8_t address) {
  for (uint8_t i = 0; i < count; ++i) {
    if (addresses[i] == address) {
      return true;
    }
  }
  return false;
}

// 例: "0x3C 0x28" または "none"
inline void formatI2cAddresses(const uint8_t* addresses, uint8_t count, char* out, size_t outSize) {
  if (out == nullptr || outSize == 0) {
    return;
  }
  out[0] = '\0';
  if (count == 0) {
    snprintf(out, outSize, "none");
    return;
  }
  size_t offset = 0;
  for (uint8_t i = 0; i < count; ++i) {
    const int written = snprintf(out + offset, outSize - offset, "%s0x%02X", i == 0 ? "" : " ", addresses[i]);
    if (written < 0 || static_cast<size_t>(written) >= outSize - offset) {
      break;
    }
    offset += static_cast<size_t>(written);
  }
}

}  // namespace diag
