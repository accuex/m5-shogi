#pragma once

// NfcReader — MFRC522_I2C (Unit RFID2, アドレス 0x28) の薄いラッパー。
// TagUid 構造体で UID の比較・表示用フォーマットを提供する。

#include <Arduino.h>
#include <MFRC522_I2C.h>
#include <Wire.h>

namespace nfc {

constexpr uint8_t kRfidI2cAddress = 0x28;

// NFC タグの UID (最大 10 バイト)
struct TagUid {
  uint8_t bytes[10]{};
  uint8_t size = 0;

  bool isEmpty() const { return size == 0; }

  bool equals(const TagUid& other) const {
    if (size != other.size) {
      return false;
    }
    for (uint8_t i = 0; i < size; ++i) {
      if (bytes[i] != other.bytes[i]) {
        return false;
      }
    }
    return true;
  }

  // 登録済み UID バイト列と完全一致するか
  bool matchesBytes(const uint8_t* expected, uint8_t expectedSize) const {
    if (expected == nullptr || size != expectedSize) {
      return false;
    }
    for (uint8_t i = 0; i < size; ++i) {
      if (bytes[i] != expected[i]) {
        return false;
      }
    }
    return true;
  }

  // 表示用: "04:54:3E:82:7E:24:91"
  String toHexString() const {
    String out;
    for (uint8_t i = 0; i < size; ++i) {
      if (i > 0) {
        out += ':';
      }
      char buf[3];
      snprintf(buf, sizeof(buf), "%02X", bytes[i]);
      out += buf;
    }
    return out;
  }

  // UID のコロンなし16進表記 (デバッグ用。SD stem は TagImageRegistry の #01〜10)
  String toShortHex() const {
    String out;
    for (uint8_t i = 0; i < size; ++i) {
      char buf[3];
      snprintf(buf, sizeof(buf), "%02X", bytes[i]);
      out += buf;
    }
    return out;
  }
};

class NfcReader {
 public:
  explicit NfcReader(TwoWire& wire = Wire) : reader_(kRfidI2cAddress, -1, &wire) {}

  // チップ初期化。VersionReg が 0x00/0xFF なら通信失敗。
  bool begin(uint8_t* outVersion = nullptr) {
    reader_.PCD_Init();
    const uint8_t version = reader_.PCD_ReadRegister(MFRC522_I2C::VersionReg);
    if (outVersion != nullptr) {
      *outVersion = version;
    }
    if (version == 0x00 || version == 0xFF) {
      return false;
    }
    reader_.PCD_AntennaOn();
    return true;
  }

  // タグを 1 回ポーリング。検出できれば outUid に UID を格納して true。
  bool poll(TagUid* outUid) {
    if (outUid == nullptr) {
      return false;
    }

    bool readOk = false;
    if (reader_.PICC_IsNewCardPresent()) {
      readOk = reader_.PICC_ReadCardSerial();
    } else {
      // 既に置かれているタグの再読み取り (WakeupA)
      byte atqa[2];
      byte atqaSize = sizeof(atqa);
      if (reader_.PICC_WakeupA(atqa, &atqaSize) == MFRC522_I2C::STATUS_OK) {
        readOk = reader_.PICC_ReadCardSerial();
      }
    }

    if (!readOk) {
      return false;
    }

    outUid->size = reader_.uid.size;
    for (uint8_t i = 0; i < reader_.uid.size && i < sizeof(outUid->bytes); ++i) {
      outUid->bytes[i] = reader_.uid.uidByte[i];
    }
    reader_.PCD_StopCrypto1();
    return true;
  }

  // タグを Halt 状態にし、離脱検出を可能にする
  void releaseTag() {
    reader_.PICC_HaltA();
    reader_.PCD_StopCrypto1();
  }

 private:
  MFRC522_I2C reader_;
};

}  // namespace nfc
