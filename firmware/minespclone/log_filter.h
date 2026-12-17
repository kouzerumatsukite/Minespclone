#pragma once
// V63ba: runtime log filter shared by platformLog (serial + flash + WebSocket + on-screen console) and
// platformSerialPrintf (serial-only diagnostics). A line is classified by its leading "[tag]" and dropped when
// logging is off or its category is unchecked in Log Settings > Log Categories. Lines mentioning
// error / fail / crash always pass, so a fault is never hidden by the filter.
#include <stdint.h>
#include <stddef.h>
#if defined(ESP8266)
  #include <pgmspace.h>
#endif

enum LogCategory : uint8_t {
  LOGCAT_CHUNK = 0,  // [chunk] [region] [CHUNKS] [STREAM]
  LOGCAT_SLOT,       // [slot]
  LOGCAT_POOL,       // [pool] [Pool] [POOL] [RESIDENCY]
  LOGCAT_FPS,        // [FPS] [STALL] [RENDER-SPLIT] [LOG-TIME] [MENU-RENDER]
  LOGCAT_OLED,       // [OLED] [OLED-TIME]
  LOGCAT_DEBUG,      // [TRACE] [STACK-PROBE] [MEM] [MEM-ADMIN] [HEAP]
  LOGCAT_OTHER,      // everything else (UI, WIFI, World, save, LOG, CMD, untagged lines, ...)
  LOGCAT_COUNT
};
static_assert(LOGCAT_COUNT <= 8, "log category mask is one byte");

static bool log_enabled = true;          // Log Settings > Logging
static uint8_t log_category_mask = 0xFF; // bit per LogCategory; all on by default (behaviour of earlier builds)

// "<category digit><lowercase tag>," entries, matched case-insensitively against the text inside the brackets.
static const char LOG_TAG_TABLE[]
#if defined(ESP8266)
  PROGMEM
#endif
  = "0chunk,0region,0chunks,0stream,1slot,2pool,2residency,3fps,3stall,3render-split,3log-time,3menu-render,"
    "4oled,4oled-time,5trace,5stack-probe,5mem,5mem-admin,5heap,";

static inline char logReadChar(const char* s, size_t i, bool flash) {
#if defined(ESP8266)
  return flash ? (char)pgm_read_byte(s + i) : s[i];
#else
  (void)flash; return s[i];
#endif
}
static inline char logLower(char c) { return (c >= 'A' && c <= 'Z') ? (char)(c + 32) : c; }

// Category of a line from its "[tag]" prefix (leading newlines/spaces skipped). No tag -> LOGCAT_OTHER.
static inline uint8_t logCategoryOf(const char* s, bool flash) {
  if (!s) return LOGCAT_OTHER;
  size_t i = 0;
  char c;
  while ((c = logReadChar(s, i, flash)) == '\n' || c == '\r' || c == ' ') ++i;
  if (c != '[') return LOGCAT_OTHER;
  char tag[16];
  size_t n = 0;
  ++i;
  while ((c = logReadChar(s, i, flash)) && c != ']' && n < sizeof(tag) - 1) { tag[n++] = logLower(c); ++i; }
  if (c != ']') return LOGCAT_OTHER;
  tag[n] = 0;
  // Walk the table: each entry is <digit><name>,
  size_t p = 0;
  for (;;) {
    const char cat = logReadChar(LOG_TAG_TABLE, p, true);
    if (!cat) break;
    ++p;
    size_t k = 0;
    bool match = true;
    char t;
    while ((t = logReadChar(LOG_TAG_TABLE, p, true)) != ',') {
      if (k >= n || tag[k] != t) match = false;
      ++k; ++p;
    }
    ++p;  // skip ','
    if (match && k == n) return (uint8_t)(cat - '0');
  }
  return LOGCAT_OTHER;
}

// Case-insensitive search for error / fail / crash.
static inline bool logIsAlarm(const char* s, bool flash) {
  if (!s) return false;
  static const char words[]
#if defined(ESP8266)
    PROGMEM
#endif
    = "error,fail,crash,";
  for (size_t i = 0; logReadChar(s, i, flash); ++i) {
    size_t w = 0;
    while (logReadChar(words, w, true)) {
      size_t k = 0;
      char wc;
      while ((wc = logReadChar(words, w + k, true)) != ',' && logLower(logReadChar(s, i + k, flash)) == wc) ++k;
      if (logReadChar(words, w + k, true) == ',') return true;
      while (logReadChar(words, w, true) != ',') ++w;
      ++w;
    }
  }
  return false;
}

// True when the line should be emitted.
static inline bool logAllowed(const char* s, bool flash) {
  if (log_enabled && (log_category_mask & (1U << logCategoryOf(s, flash)))) return true;
  return logIsAlarm(s, flash);
}
