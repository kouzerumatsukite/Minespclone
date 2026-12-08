// Parses a line of hex bytes ("D5 F0", "0xA8,0x3F", "81CF") into bytes. Returns the count, or -1 on bad input / overflow.
#pragma once
#include <stddef.h>
#include <stdint.h>
static int oledParseHex(const char* s, uint8_t* out, size_t max) {
  size_t n = 0; int hi = -1;
  for (; *s; ++s) {
    const char c = *s;
    if (c == ' ' || c == ',' || c == '\t' || c == '\r' || c == '\n') { if (hi >= 0) return -1; continue; }   // odd digit count in a token
    if (c == 'x' || c == 'X') { if (hi != 0 || s[-1] != '0') return -1; hi = -1; continue; }                  // "0x" prefix
    int v;
    if (c >= '0' && c <= '9') v = c - '0'; else if (c >= 'a' && c <= 'f') v = c - 'a' + 10; else if (c >= 'A' && c <= 'F') v = c - 'A' + 10; else return -1;
    if (hi < 0) hi = v; else { if (n >= max) return -1; out[n++] = (uint8_t)(hi * 16 + v); hi = -1; }
  }
  return hi >= 0 ? -1 : (int)n;
}
