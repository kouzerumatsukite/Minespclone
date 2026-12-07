#pragma once
#include <stdint.h>
#include <string.h>
struct MockEeprom {
  uint8_t mem[4096];
  MockEeprom() { memset(mem, 0xFF, sizeof mem); }
  void begin(size_t) {}
  bool commit() { return true; }
  uint8_t read(int i) const { return mem[i]; }
  void write(int i, uint8_t v) { mem[i] = v; }
  template<class T> T& get(int a, T& t) { memcpy(&t, mem + a, sizeof(T)); return t; }
  template<class T> const T& put(int a, const T& t) { memcpy(mem + a, &t, sizeof(T)); return t; }
};
static MockEeprom EEPROM;
