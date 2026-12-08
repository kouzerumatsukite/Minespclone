// Byte-aligned, ISR-friendly producer for one plane flush. The phase stream is: [head][data bytes x 8 pages][tail].
//  head / tail : pre-encoded with OledPhaseWriter (RAM buffers; last phase held to pad to a byte).
//  data byte   : exactly 7 stream bytes = 28 phases = 8 bits x 3 phases + ACK slot (SDA low, 3 phases) + 1 extra hold phase (SDA=0,SCL=0),
//                built from a 16-entry nibble table (48 B RAM), so next() touches only RAM and can run in an interrupt.
#pragma once
#include "oled_i2c_phase.h"

#ifndef OLED_ISR_ATTR
#define OLED_ISR_ATTR
#endif

static uint8_t g_oledNib[16][3];
static uint8_t g_oledAck;
static void oledNibbleInit() {
  const uint8_t one = (uint8_t)((oledPairOf(1, 0) << 4) | (oledPairOf(1, 1) << 2) | oledPairOf(1, 0));
  const uint8_t zero = (uint8_t)((oledPairOf(0, 0) << 4) | (oledPairOf(0, 1) << 2) | oledPairOf(0, 0));
  for (int n = 0; n < 16; ++n) {
    uint32_t acc = 0;
    for (int b = 3; b >= 0; --b) acc = (acc << 6) | ((n >> b) & 1 ? one : zero);
    g_oledNib[n][0] = (uint8_t)(acc >> 16); g_oledNib[n][1] = (uint8_t)(acc >> 8); g_oledNib[n][2] = (uint8_t)acc;
  }
  g_oledAck = (uint8_t)((oledPairOf(0, 0) << 6) | (oledPairOf(0, 1) << 4) | (oledPairOf(0, 0) << 2) | oledPairOf(0, 0));
}
OLED_ISR_ATTR static inline void oledExpandByte(uint8_t v, uint8_t* o) {
  const uint8_t* h = g_oledNib[v >> 4]; const uint8_t* l = g_oledNib[v & 15];
  o[0] = h[0]; o[1] = h[1]; o[2] = h[2]; o[3] = l[0]; o[4] = l[1]; o[5] = l[2]; o[6] = g_oledAck;
}

struct OledAsyncStream {
  const uint8_t* head = nullptr; const uint8_t* col = nullptr; const uint8_t* tail = nullptr;
  uint16_t headLen = 0, headPos = 0, dataPos = 0, tailLen = 0, tailPos = 0;
  static const uint16_t DATA_TOTAL = 8 * 128;   // 8 pages x 128 columns; column x repeats on every page

  void begin(const uint8_t* h, uint16_t hl, const uint8_t* column, const uint8_t* t, uint16_t tl) {
    head = h; headLen = hl; col = column; tail = t; tailLen = tl; headPos = dataPos = tailPos = 0;
  }
  // Fills out[] with up to max bytes (max >= 7); returns the count, 0 when the transfer is complete.
  OLED_ISR_ATTR size_t next(uint8_t* out, size_t max) {
    size_t n = 0;
    while (n < max) {
      if (headPos < headLen) out[n++] = head[headPos++];
      else if (dataPos < DATA_TOTAL) { if (max - n < 7) break; oledExpandByte(col[dataPos & 127], out + n); n += 7; ++dataPos; }
      else if (tailPos < tailLen) out[n++] = tail[tailPos++];
      else break;
    }
    return n;
  }
};
