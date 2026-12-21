#pragma once
// Real 4 KiB flash-sector EEPROM backed by the ESP32 mask-ROM SPIRead/SPIEraseSector/SPIWrite.
// Sector chosen at boot from the partition table (nosdk32_partitions_init): a data partition
// labelled "eeprom", else the first sector of the coredump partition, else the last sector of the
// filesystem partition; 0x3FB (0x3FB000) when there is no valid table.
#include <Arduino.h>

struct NosdkEEPROM {
  uint8_t buf[256] = {};
  size_t  len = 0;
  bool    dirty = false;

  void begin(size_t n) {
    len = n > sizeof(buf) ? sizeof(buf) : n;
    nosdk_flash_read(nosdk32_eeprom_sector * 4096u, buf, (uint32_t)((len + 3u) & ~3u));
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
    const int rc = nosdk_flash_write_sector(nosdk32_eeprom_sector, buf, sz);
    dirty = false;
    return rc == 0;
  }
  void end() { commit(); }
};
static NosdkEEPROM EEPROM;
