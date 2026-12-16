#pragma once
// Real 4 KiB flash-sector EEPROM backed by ESP8266 Boot ROM SPIRead/SPIEraseSector/SPIWrite.
// Uses sector 0x3FB (offset 0x3FB000 on 4 MiB flash, matching standard Arduino-ESP8266 EEPROM sector).
#include <Arduino.h>

struct NosdkEEPROM {
  static constexpr uint32_t SECTOR = 0x3FBu;
  uint8_t buf[256] = {};
  size_t  len = 0;
  bool    dirty = false;

  void begin(size_t n) {
    len = n > sizeof(buf) ? sizeof(buf) : n;
    nosdk_flash_read(SECTOR * 4096u, buf, (uint32_t)((len + 3u) & ~3u));
    dirty = false;
  }
  uint8_t read(size_t a) const { return a < len ? buf[a] : 0xFFu; }
  void write(size_t a, uint8_t v) { if (a < len && buf[a] != v) { buf[a] = v; dirty = true; } }
  template <typename T> T& get(size_t a, T& v) const {
    if (a + sizeof(T) <= len) memcpy(&v, buf + a, sizeof(T));
    return v;
  }
  template <typename T> const T& put(size_t a, const T& v) {
    if (a + sizeof(T) <= len) { memcpy(buf + a, &v, sizeof(T)); dirty = true; }
    return v;
  }
  bool commit() {
    if (!dirty) return true;
    const uint32_t sz = (uint32_t)((len + 3u) & ~3u);
    const int rc = nosdk_flash_write_sector(SECTOR, buf, sz);
    dirty = false;
    return rc == 0;
  }
  void end() { commit(); }
};
static NosdkEEPROM EEPROM;
