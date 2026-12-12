// Host mock of the Arduino-ESP8266 core: just enough for firmware/minespclone/*.h to compile and run.
#pragma once
#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include <math.h>
#include <string>
#include <deque>
#include <algorithm>
#include <functional>
#define MINESPCLONE_HOST_MOCK 1   // V63dz: lets firmware keep register-level code (SPI FIFO, Timer1) out of host builds
#define PROGMEM
#define IRAM_ATTR
#define ICACHE_RAM_ATTR
#define ICACHE_FLASH_ATTR
#define HEX 16
// V63bu: function-like macros the ESP8266 core's Arduino.h defines (3.1.2), so a firmware identifier with the same
// name fails on the host too (px1::Decoder::bit() only failed in the real build).
#define bit(b) (1UL << (b))
#define _BV(b) (1UL << (b))
#define lowByte(w) ((uint8_t) ((w) & 0xff))
#define highByte(w) ((uint8_t) ((w) >> 8))
#define bitRead(value, bit) (((value) >> (bit)) & 0x01)
#define bitSet(value, bit) ((value) |= (1UL << (bit)))
#define bitClear(value, bit) ((value) &= ~(1UL << (bit)))
#define bitWrite(value, bit, bitvalue) ((bitvalue) ? bitSet(value, bit) : bitClear(value, bit))
#define DEC 10
#define PSTR(s) (__extension__({static const char __c[] = (s); &__c[0];}))
class __FlashStringHelper;
#define F(s) (reinterpret_cast<const __FlashStringHelper*>(PSTR(s)))
typedef const char* PGM_P;
#define pgm_read_byte(p) (*(const uint8_t*)(p))
#define pgm_read_word(p) (*(const uint16_t*)(p))
#define pgm_read_dword(p) (*(const uint32_t*)(p))
#define pgm_read_ptr(p) (*(void* const*)(p))
#define memcpy_P memcpy
#define strlen_P strlen
#define strcpy_P strcpy
#define strncpy_P strncpy
#define strcmp_P strcmp
#define snprintf_P snprintf
#define vsnprintf_P vsnprintf
#ifndef constrain
#define constrain(a,lo,hi) ((a)<(lo)?(lo):((a)>(hi)?(hi):(a)))
#endif
using std::min; using std::max;

// ---- controllable time and heap -------------------------------------------------------------
static uint32_t g_mock_millis = 1000;
static uint32_t g_mock_free_heap = 20000;
static inline uint32_t millis() { return g_mock_millis; }
static inline uint32_t micros() { return g_mock_millis * 1000u; }
static inline void delay(uint32_t ms) { g_mock_millis += ms; }
static inline void delayMicroseconds(uint32_t) {}
// V63bs: GPIO for the display probe. Each pin has a mode and an output latch; the line reads the latch only while
// the pin is an OUTPUT (else the pull-up, 1). A test can attach a simulated bus device: g_mock_pin_changed runs after
// every pin change and g_mock_pin_pull[p] = 1 makes that device hold the line low (wired-AND).
#define INPUT 0
#define OUTPUT 1
#define INPUT_PULLUP 2
#define LOW 0
#define HIGH 1
static int g_mock_pin_mode[40] = {}, g_mock_pin_level[40] = {}, g_mock_pin_pull[40] = {};
static void (*g_mock_pin_changed)() = nullptr;
static inline int mockPinLine(int p) {
  if (p < 0 || p >= 40) return 1;
  const int driven = g_mock_pin_mode[p] == OUTPUT ? g_mock_pin_level[p] : 1;
  return driven && !g_mock_pin_pull[p];
}
static inline void pinMode(int p, int m) { if (p >= 0 && p < 40) { g_mock_pin_mode[p] = m; if (g_mock_pin_changed) g_mock_pin_changed(); } }
static inline void digitalWrite(int p, int v) { if (p >= 0 && p < 40) { g_mock_pin_level[p] = v ? 1 : 0; if (g_mock_pin_changed) g_mock_pin_changed(); } }
static inline int digitalRead(int p) { return mockPinLine(p); }
static inline void yield() {}
static inline void optimistic_yield(uint32_t) {}

class String {
  std::string s_;
public:
  String() {}
  String(const char* c) : s_(c ? c : "") {}
  String(const std::string& c) : s_(c) {}
  String(char c) : s_(1, c) {}
  String(int v) : s_(std::to_string(v)) {}
  String(unsigned v) : s_(std::to_string(v)) {}
  String(long v) : s_(std::to_string(v)) {}
  String(unsigned long v) : s_(std::to_string(v)) {}
  String(const __FlashStringHelper* f) : s_((const char*)f) {}
  const char* c_str() const { return s_.c_str(); }
  size_t length() const { return s_.size(); }
  char operator[](size_t i) const { return s_[i]; }
  char& operator[](size_t i) { return s_[i]; }
  String& operator+=(const String& o) { s_ += o.s_; return *this; }
  String& operator+=(const char* o) { s_ += o; return *this; }
  String& operator+=(char o) { s_ += o; return *this; }
  String operator+(const String& o) const { String r(*this); r += o; return r; }
  String operator+(const char* o) const { String r(*this); r += o; return r; }
  bool operator==(const String& o) const { return s_ == o.s_; }
  bool operator==(const char* o) const { return s_ == o; }
  bool operator!=(const String& o) const { return s_ != o.s_; }
  bool operator!=(const char* o) const { return s_ != o; }
  operator const char*() const { return s_.c_str(); }
  bool equals(const char* o) const { return s_ == o; }
  bool startsWith(const char* p) const { return s_.rfind(p, 0) == 0; }
  bool endsWith(const char* p) const { size_t n = strlen(p); return s_.size() >= n && s_.compare(s_.size()-n, n, p) == 0; }
  int indexOf(char c) const { auto i = s_.find(c); return i == std::string::npos ? -1 : (int)i; }
  int lastIndexOf(char c) const { auto i = s_.rfind(c); return i == std::string::npos ? -1 : (int)i; }
  String substring(size_t a) const { return String(s_.substr(std::min(a, s_.size()))); }
  String substring(size_t a, size_t b) const { return String(s_.substr(std::min(a, s_.size()), b > a ? b - a : 0)); }
  void remove(size_t i) { s_.erase(i); }
  void remove(size_t i, size_t n) { s_.erase(i, n); }
  void trim() { size_t a = s_.find_first_not_of(" \t\r\n"); size_t b = s_.find_last_not_of(" \t\r\n"); s_ = a == std::string::npos ? "" : s_.substr(a, b - a + 1); }
  void toLowerCase() { for (auto& c : s_) c = (char)tolower(c); }
  long toInt() const { return atol(s_.c_str()); }
  bool reserve(size_t) { return true; }
};
static inline String operator+(const char* a, const String& b) { return String(a) + b; }

struct MockSerial {
  std::deque<char> in;
  std::string out;
  void begin(unsigned long) {}
  void flush() {}
  int available() { return (int)in.size(); }
  int peek() { return in.empty() ? -1 : in.front(); }
  int read() { if (in.empty()) return -1; char c = in.front(); in.pop_front(); return (unsigned char)c; }
  String readStringUntil(char t) { String r; while (!in.empty()) { char c = in.front(); in.pop_front(); if (c == t) break; r += c; } return r; }
  size_t write(uint8_t c) { out += (char)c; return 1; }
  size_t write(const uint8_t* b, size_t n) { out.append((const char*)b, n); return n; }
  size_t print(const char* s) { out += s; return strlen(s); }
  size_t print(const String& s) { out += s.c_str(); return s.length(); }
  size_t print(const __FlashStringHelper* s) { out += (const char*)s; return strlen((const char*)s); }
  size_t print(int v, int = 10) { char b[24]; snprintf(b, sizeof b, "%d", v); out += b; return strlen(b); }
  size_t print(unsigned v, int = 10) { char b[24]; snprintf(b, sizeof b, "%u", v); out += b; return strlen(b); }
  size_t println(const char* s) { print(s); out += '\n'; return 1; }
  size_t println(const String& s) { print(s); out += '\n'; return 1; }
  size_t println(const __FlashStringHelper* s) { print(s); out += '\n'; return 1; }
  size_t println() { out += '\n'; return 1; }
  size_t println(int v) { print(v); out += '\n'; return 1; }
  size_t println(unsigned v) { print(v); out += '\n'; return 1; }
  size_t vappend(const char* f, va_list a) { char b[512]; int n = vsnprintf(b, sizeof b, f, a); if (n > 0) out += b; return n > 0 ? (size_t)n : 0; }
  // A flash-string printf must be called with PSTR(): the mock cannot tell, so tests grep the sources instead.
  size_t printf(const char* f, ...) __attribute__((format(printf, 2, 3))) { va_list a; va_start(a, f); size_t n = vappend(f, a); va_end(a); return n; }
  size_t printf_P(PGM_P f, ...) __attribute__((format(printf, 2, 3))) { va_list a; va_start(a, f); size_t n = vappend(f, a); va_end(a); return n; }
};
static MockSerial Serial;

struct rst_info; // defined in user_interface.h
struct MockEsp {
  uint32_t getCpuFreqMHz() { return 160; }
  uint32_t getFlashChipSpeed() { return 80000000u; }
  uint32_t getFreeHeap() { return g_mock_free_heap; }
  uint32_t getMaxFreeBlockSize() { return g_mock_free_heap > 600 ? g_mock_free_heap - 300 : g_mock_free_heap; }
  uint8_t getHeapFragmentation() { return 2; }
  uint32_t getFreeContStack() { return 3000; }
  uint32_t getSketchSize() { return 812016u; }             // V63gd: Memory view > Firmware
  uint32_t getFreeSketchSpace() { return 1282048u; }
  uint32_t getFlashChipRealSize() { return 4194304u; }
  void resetFreeContStack() {}
  uint32_t getCycleCount() { return g_mock_millis * 80000u; }
  String getResetReason() { return String("External System"); }
  String getResetInfo() { return String("External System"); }
  bool rtcUserMemoryRead(uint32_t, uint32_t*, size_t) { return false; }
  bool rtcUserMemoryWrite(uint32_t, uint32_t*, size_t) { return true; }
  int restarts = 0;
  void restart() { ++restarts; }
  void wdtFeed() {}
};
static MockEsp ESP;
