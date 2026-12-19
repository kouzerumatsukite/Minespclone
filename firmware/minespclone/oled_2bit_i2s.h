#pragma once
// V64ab: OLED grey modes over the ESP8266 I2S transmitter, portable part (no ESP registers: the host tests compile it).
//
// The I2S block has one clock-like line we can use as SCL and one data line we can use as SDA:
//   WS   (GPIO2)  toggles every 16 BCK = once per half channel  -> SCL (50 % duty, never stops, 1 cycle per 32-bit word)
//   DOUT (GPIO3)  the 32 bits of each DMA word, one per BCK     -> SDA
// So SCL cannot idle high or stretch: every I2C bit costs exactly one 32-bit word (one WS period), whatever the
// other transports' phase stream looks like. The SSD1306 ignores SCL clocks while no START has been seen, so between
// transactions the line simply keeps clocking with SDA high.
//
// Rather than another stream builder, this transcodes the existing phase stream (oled_2bit_core.h: one phase = one
// (SDA, SCL) pair, 3 phases per I2C bit) into I2S words, so all the timing logic (plane time, mux park, page order,
// HUD skipping, double buffering) stays shared. A "frame" is one SCL period: a low half (the run of SCL-low phases)
// followed by a high half (the run of SCL-high phases). Inside a half SDA may change once, at its middle (slot 8 of 16):
//   data bit      low half [previous bit, bit]    high half [bit]
//   START         high half [1, 0]                (SDA falls while SCL is high)
//   STOP          high half [0, 1]
//   STOP, START   the high half cannot hold three levels, so the START moves to the next frame (+ idle frames when the
//                 bus-free time asks for it)
// SDA changes sit 8 slots away from both SCL edges, so the 1-slot lag between WS and data of the I2S format (and a
// small calibration error) cannot move a data edge across an SCL edge.
//
// V64ah: word order on the pins. With the core's I2SC settings (RIGHT_FIRST, MSB_RIGHT, TRANS_MSB_SHIFT) a word goes
// out as bits 31..16 while WS is high, then bits 15..0 while WS is low, MSB first, the data one slot behind WS
// (espemu's hwtest11 model, and the same picture on a real board's logic capture). A frame starts with SCL low, so its
// low half rides in the low half-word of one word and its high half in the high half-word of the NEXT word. Before
// V64ah both halves went into the same word, so every high half came out one SCL period late: SDA jumped at the SCL
// edges and the panel saw START/STOP noise (address 0x00 in espemu, a frozen OLED on the board).
#include <stddef.h>
#include <stdint.h>

#ifndef OLED2_ISR
#define OLED2_ISR
#endif
#ifndef OLED2_NOINLINE
#define OLED2_NOINLINE __attribute__((noinline))   // IRAM is nearly full: one copy of each of these
#endif

namespace oled2 { namespace i2s {

// ---------------------------------------------------------------- word layout ---------------------------------------
// The transmitter sends the 32 bits of a word in 32 BCK slots; WS is low during slots 0..15 and high during 16..31.
// SlotMap says which word bit appears at each slot, counted from WS falling: the low half-word (bits 15..0) during the
// low half, the high half-word (bits 31..16) during the high half, most significant bit first. The high half-word on
// the pins in slots 16..31 belongs to the word AFTER the one whose low half-word filled slots 0..15 (see the note
// above), which the Transcoder takes care of. The device probe only checks this layout (probeLag); it no longer
// replaces it.
struct SlotMap {
  uint8_t bitOf[32];
  void setDefault() { for (unsigned s = 0; s < 32; ++s) bitOf[s] = (uint8_t)(s < 16 ? 15 - s : 47 - s); }
};
// A half is 16 slots with SDA = a in the first 8 and b in the last 8: code = a | (b << 1).
OLED2_ISR static inline uint8_t halfCode(uint8_t a, uint8_t b) { return (uint8_t)((a & 1U) | ((b & 1U) << 1)); }

struct Words {
  uint32_t lowW[4], highW[4];                          // word bits for each half code in the WS-low / WS-high half
  void build(const SlotMap& m) {
    for (unsigned c = 0; c < 4; ++c) {
      lowW[c] = 0; highW[c] = 0;
      for (unsigned s = 0; s < 16; ++s) {
        const unsigned v = (s < 8) ? (c & 1U) : ((c >> 1) & 1U);
        if (v) { lowW[c] |= 1UL << m.bitOf[s]; highW[c] |= 1UL << m.bitOf[16 + s]; }
      }
    }
  }
  // One word: the high half of the previous frame (sent first, WS high) and the low half of this one (WS low).
  OLED2_ISR uint32_t word(uint8_t prevHc, uint8_t lc) const { return highW[prevHc & 3] | lowW[lc & 3]; }
};

// ---------------------------------------------------------------- phase stream -> frames -----------------------------
// Feed push(sda, scl) in stream order; pop() returns finished frames. A frame is final when the next SCL-low phase
// arrives (the high run is over), so the last frame stays pending until flushPending() (the stream paused: nothing to
// say about the bus, the pending frame ends where the stream ended).
struct Transcoder {
  Words w;
  uint8_t idle_frames = 0;                             // extra idle frames between a STOP and the next START (bus-free time)
  // frame being collected: the low run's first and last SDA, the high run's levels (equal neighbours merged; at most
  // three: STOP then START inside one high run is 0, 1, 0)
  bool haveL = false, inH = false;
  uint8_t lf = 1, ll = 1, hv[3] = {}, hn = 0;
  uint8_t lastSda = 1;                                 // SDA at the end of the last frame (the bus starts idle)
  uint8_t pendH = 3;                                   // V64ah: high half of the last frame, still to go out in the next word
  // finished words (a ring of 16: one stream byte makes at most two flushes of up to four frames)
  uint32_t q[16]; uint8_t qh = 0, qt = 0;

  void reset() { haveL = inH = false; lf = ll = lastSda = 1; hn = 0; qh = qt = 0; pendH = 3; }
  OLED2_ISR bool avail() const { return qh != qt; }
  OLED2_ISR uint32_t pop() { return q[qt++ & 15U]; }
  // Nothing queued: the pending high half goes out with an idle low half (SDA high); after that the bus idles.
  OLED2_ISR uint32_t idleWord() { const uint32_t v = w.word(pendH, 3); pendH = 3; return v; }
  OLED2_ISR OLED2_NOINLINE void put(uint8_t lc, uint8_t hc) { q[qh++ & 15U] = w.word(pendH, lc); pendH = hc; }   // a flush emits a handful of frames at most
  OLED2_ISR OLED2_NOINLINE void emit() {
    const uint8_t h0 = hn ? hv[0] : ll;
    const uint8_t h1 = hn > 1 ? hv[1] : h0;
    put(halfCode(lf, ll), halfCode(h0, h1));
    lastSda = h1;
    if (hn > 2) {                                      // 0, 1, 0: the START moves to a frame of its own
      for (uint8_t k = 0; k < idle_frames; ++k) put(3, 3);
      put(3, halfCode(1, hv[2]));
      lastSda = hv[2];
    }
    haveL = inH = false; hn = 0;
  }
  OLED2_ISR OLED2_NOINLINE void push(uint8_t sda, uint8_t scl) {
    sda &= 1;
    if (!scl) {
      if (inH) emit();
      if (!haveL) { lf = sda; haveL = true; }
      ll = sda; inH = false;
    } else {
      if (!haveL) { lf = ll = lastSda; haveL = true; }  // a run that starts high continues from the last SDA level
      inH = true;
      if ((!hn || hv[hn - 1] != sda) && hn < 3) hv[hn++] = sda;
    }
  }
  // The stream paused (a hold) or ended: close the frame in progress.
  OLED2_ISR OLED2_NOINLINE void flushPending() { if (haveL || hn) emit(); }
};

// One stream byte = 4 phases, the first in the top bits; sda_high_bit as in oled_2bit_core.h (pairOf).
OLED2_ISR OLED2_NOINLINE static void pushStreamByte(Transcoder& t, uint8_t b, uint8_t sda_high_bit) {
  for (int k = 6; k >= 0; k -= 2) {
    const uint8_t v = (uint8_t)((b >> k) & 3U);
    const uint8_t hi = (uint8_t)(v >> 1), lo = (uint8_t)(v & 1U);
    t.push(sda_high_bit ? hi : lo, sda_high_bit ? lo : hi);
  }
}

// ---------------------------------------------------------------- calibration --------------------------------------
// The device sends words with one known bit set, repeated, and samples WS and SDA (GPIO_IN) at a fixed interval.
// slotOfPulse() finds the SDA pulse's position as a slot number (0..31) counted from the falling edge of WS, so the
// result includes whatever delay the I2S format adds. Samples: bit 0 = WS, bit 1 = SDA. Returns -1 if the capture
// holds no two WS falling edges or no SDA pulse between them.
static int slotOfPulse(const uint8_t* s, unsigned n) {
  int f1 = -1, f2 = -1;
  for (unsigned i = 1; i < n; ++i) {
    if ((s[i - 1] & 1U) && !(s[i] & 1U)) { if (f1 < 0) f1 = (int)i; else { f2 = (int)i; break; } }
  }
  if (f1 < 0 || f2 < 0) return -1;
  const int period = f2 - f1;
  if (period < 64) return -1;                          // fewer than 2 samples per slot: cannot place a pulse
  int a = -1, b = -1;                                  // the SDA pulse inside [f1, f2)
  for (int i = f1; i < f2; ++i) {
    if (s[i] & 2U) { if (a < 0) a = i; b = i; }
  }
  if (a < 0) return -1;
  const long centre2 = (long)(a - f1) + (long)(b - f1) + 1;   // twice the centre, in samples from the edge
  const long slot = centre2 * 32L / (2L * period);
  return (int)(slot < 0 ? 0 : slot > 31 ? 31 : slot);
}
// V64ah: from the observed slots of word bit 0, bit 1 and bit 16 (counted from WS falling, as slotOfPulse gives them)
// tell whether the pins show the layout the Transcoder assumes: bit 0 on the last slot of the low half, bit 1 one slot
// before it, bit 16 on the last slot of the high half, all delayed by the same 0 or 1 slot lag. Returns that lag, or
// -1 (the layout differs; the firmware logs it and keeps sending the default).
static int probeLag(int p0, int p1, int p16) {
  for (int lag = 0; lag <= 1; ++lag)
    if (p0 == (15 + lag) % 32 && p1 == (14 + lag) % 32 && p16 == (31 + lag) % 32) return lag;
  return -1;
}

// ---------------------------------------------------------------- timing helpers ------------------------------------
// The I2S bit clock is 160 MHz / (div1 * div2) and WS (= SCL) is BCK / 32, so SCL = 5 MHz / (div1 * div2).
static const uint8_t I2S_DIV_MIN_PRODUCT = 4;           // BCK <= 40 MHz (SCL <= 1.25 MHz); the dividers are 6-bit fields
struct Dividers { uint8_t d1, d2; uint32_t sclHz; };
// Best d1 <= d2 (each 1..63) with d1 * d2 >= minProduct for a requested SCL; ties go to the smaller d2 (finer clock).
static Dividers dividersFor(uint32_t wantHz, uint8_t minProduct = I2S_DIV_MIN_PRODUCT) {
  Dividers best = {1, 63, 5000000UL / 63U}; uint32_t bestErr = 0xFFFFFFFFUL; bool any = false;
  for (uint8_t i = 1; i < 64; ++i)
    for (uint8_t j = i; j < 64; ++j) {
      if ((unsigned)i * j < minProduct) continue;
      const uint32_t hz = 5000000UL / ((uint32_t)i * j);
      const uint32_t err = hz > wantHz ? hz - wantHz : wantHz - hz;
      if (!any || err < bestErr) { any = true; bestErr = err; best.d1 = i; best.d2 = j; best.sclHz = hz; }
    }
  return best;
}
// Idle frames to insert between a STOP and the next START so the bus-free time (SSD1306 tIDLE 1.3 us) holds: the
// frame itself already gives 24 slots (8 after the STOP edge, 16 + 8 before the START edge), one slot = 1 / (32 * SCL).
static uint8_t idleFramesFor(uint32_t sclHz) {
  const uint64_t need_slots = ((uint64_t)1300ULL * 32ULL * sclHz + 999999999ULL) / 1000000000ULL;   // 1.3 us in slots
  uint8_t n = 0; uint64_t have = 24;
  while (have < need_slots && n < 8) { have += 32; ++n; }
  return n;
}

}}  // namespace oled2::i2s
