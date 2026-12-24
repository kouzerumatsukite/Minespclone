#pragma once
// V63v: keep string LITERALS in flash on ESP8266. Its DRAM holds .rodata, so a plain "..." literal costs RAM.
// Every macro takes a string LITERAL (PSTR needs one) and only works inside function bodies.
// Other targets get the plain C behaviour, so native and ESP32 builds are unchanged.
#if defined(ENGINE_FREESTANDING)
  // W2a: the wasm build (engine/simulator.cpp) is -nostdlib with no libc headers. It supplies its own
  // strncpy/strcmp/snprintf and a no-op Serial shim; declare the two string functions the inline helpers below need.
  #include <stddef.h>
  extern "C" { char* strncpy(char*, const char*, size_t); int strcmp(const char*, const char*); }
#else
  #include <stdio.h>
  #include <string.h>
#endif
#include "firmware_version.h" // MINESPCLONE_VERSION
#include "log_filter.h"   // V63ba: platformSerialPrintf honours Log Settings (logging switch + categories)
#if defined(ESP8266)
  #include <pgmspace.h>
  #ifndef platformSerialPrintf
  #define platformSerialPrintf(fmt, ...) do { const char* _lf = PSTR(fmt); \
    if (logAllowed(_lf, true)) Serial.printf_P(_lf, ##__VA_ARGS__); } while (0)
  #endif
  // snprintf with a flash format: platformSnprintf(buf, size, "fmt %u", value)
  #define platformSnprintf(buf, n, fmt, ...) snprintf_P((buf), (n), PSTR(fmt), ##__VA_ARGS__)
  // flash string for APIs that accept __FlashStringHelper* (WebSocket text/textAll, String, Print)
  #define platformFlash(s) F(s)
  // WebSocket text()/textAll() take __FlashStringHelper* in ESPAsyncWebServer. If your library copy lacks that
  // overload, change this ONE macro to String(F(s)) (costs a short-lived heap copy per message).
  #define platformWsFlash(s) F(s)
  // V63du: printf with a flash format on a Print (AsyncResponseStream, Serial): platformStreamPrintf(s, "fmt", ...)
  #define platformStreamPrintf(stream, fmt, ...) (stream)->printf_P(PSTR(fmt), ##__VA_ARGS__)
  // flash pointer for APIs that accept PGM_P (send_P, strcmp_P, strncpy_P)
  #define platformFlashP(s) PSTR(s)
  // compare a RAM string with a PGM_P string
  static inline int platformStrcmpP(const char* ram, const char* pgm) { return strcmp_P(ram, pgm); }
  // copy a PGM_P string into a RAM buffer (truncates, always terminates)
  static inline void platformFlashCopy(char* dst, size_t cap, const char* pgm) {
    if (!cap) return; strncpy_P(dst, pgm, cap - 1); dst[cap - 1] = 0;
  }
#else
  #ifndef platformSerialPrintf
  #define platformSerialPrintf(fmt, ...) do { const char* _lf = (fmt); \
    if (logAllowed(_lf, false)) Serial.printf(_lf, ##__VA_ARGS__); } while (0)
  #endif
  #define platformSnprintf(...) snprintf(__VA_ARGS__)
  #define platformFlash(s) (s)
  #define platformWsFlash(s) (s)
  #define platformFlashP(s) (s)
  #define platformStreamPrintf(stream, fmt, ...) (stream)->printf(fmt, ##__VA_ARGS__)
  static inline int platformStrcmpP(const char* ram, const char* other) { return strcmp(ram, other); }
  static inline void platformFlashCopy(char* dst, size_t cap, const char* src) {
    if (!cap) return; strncpy(dst, src, cap - 1); dst[cap - 1] = 0;
  }
#endif

// V63dn: append to buf[0..cap) at pos with a flash format (pos stays <= cap). Lets a message be built in pieces, so
// optional words are formats of their own instead of RAM literals passed as %s (ESP8266 keeps those in RAM).
#define platformAppendf(buf, cap, pos, ...) do { \
    if ((size_t)(pos) < (size_t)(cap)) { \
      const int _an = platformSnprintf((buf) + (pos), (size_t)(cap) - (size_t)(pos), __VA_ARGS__); \
      if (_an > 0) (pos) += (size_t)_an; \
      if ((size_t)(pos) > (size_t)(cap)) (pos) = (cap); \
    } } while (0)
