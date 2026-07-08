// I2cScanner.cpp — アドレス 1〜126 を endTransmission でプローブ

#include "I2cScanner.h"

#include "SerialLog.h"

#include <Wire.h>

namespace diag {

uint8_t scanI2cBus(TwoWire& wire, uint8_t* outAddresses, uint8_t maxAddresses) {
  logLine("I2C scan start\n");
  uint8_t found = 0;
  for (uint8_t address = 1; address < 127; ++address) {
    wire.beginTransmission(address);
    const uint8_t error = wire.endTransmission();
    if (error == 0) {
      logf("  device @ 0x%02X\n", address);
      if (outAddresses != nullptr && found < maxAddresses) {
        outAddresses[found] = address;
      }
      ++found;
    }
  }
  logf("I2C scan done (%u device(s))\n", found);
  return found;
}

}  // namespace diag
