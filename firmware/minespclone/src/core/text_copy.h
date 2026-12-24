#pragma once
// Copy a C string byte by byte. On the ESP8266 the linker can place a string literal inside a longer one
// (suffix merging: "start" ended up at 0x3ffe9a51, the tail of "...world start"), so it can sit at an odd address,
// while GCC expands snprintf(buf, n, "start") / strcpy / memcpy of a literal into 16/32-bit loads that assume
// alignment. Hardware fault V63ew: LoadStoreAlignment, Exception (9), in the tuning HUD (decoded from the owner's ELF). Literal
// copies go through this function instead: noinline, so the source is a plain pointer read one byte at a time.
#include <stddef.h>

static __attribute__((noinline)) size_t textCopy(char* dst, size_t cap, const char* src) {
  if (!dst || !cap) return 0;
  size_t i = 0;
  if (src) for (; i + 1 < cap && src[i]; ++i) dst[i] = src[i];
  dst[i] = '\0';
  return i;
}
// Append (bounded by cap, the whole buffer size).
static __attribute__((noinline)) size_t textAppend(char* dst, size_t cap, const char* src) {
  if (!dst || !cap) return 0;
  size_t n = 0;
  while (n + 1 < cap && dst[n]) ++n;
  return n + textCopy(dst + n, cap - n, src);
}
