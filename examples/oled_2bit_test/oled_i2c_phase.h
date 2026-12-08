// I2C master traffic encoded as a stream of (SDA,SCL) line-state pairs ("phases").
// One phase = 2 bits, 4 phases per byte, first phase in the top bits. Playing one phase per clock of an
// SPI dual-line transfer (MOSI=SDA, MISO=SCL) or per GPIO write produces I2C with no I2C peripheral.
//
// Per I2C bit (3 phases):   (SDA=b,SCL=0) (SDA=b,SCL=1) (SDA=b,SCL=0)
// ACK slot: SDA is driven LOW by the master (the OLED pulls it low anyway), so push-pull pins never fight the slave.
// START: (1,1) (0,1) (0,0)      STOP: (0,0) (0,1) (1,1)       (SDA changes only while SCL is low, except START/STOP)
#pragma once
#include <stddef.h>
#include <stdint.h>

#ifndef OLED_PHASE_SDA_BIT
#define OLED_PHASE_SDA_BIT 1   // bit of the 2-bit pair that drives SDA (the other drives SCL); swap if the hardware is the other way round
#endif

static inline uint8_t oledPairOf(int sda, int scl) {
  return OLED_PHASE_SDA_BIT ? (uint8_t)(((sda & 1) << 1) | (scl & 1)) : (uint8_t)(((scl & 1) << 1) | (sda & 1));
}

struct OledPhaseWriter {
  typedef void (*FlushFn)(void* ctx, const uint8_t* bytes, size_t n);
  uint8_t  buf[64];            // 256 phases = one ESP8266 SPI FIFO fill
  uint16_t n = 0;              // phases in buf
  uint8_t  last = 3;           // last pair written (used to pad a partial last byte: lines simply hold)
  FlushFn  fn = nullptr;
  void*    ctx = nullptr;
  uint32_t totalPhases = 0;

  void push(int sda, int scl) {
    const uint8_t v = oledPairOf(sda, scl);
    const unsigned i = n >> 2, sh = 6 - 2 * (n & 3);
    if ((n & 3) == 0) buf[i] = 0;
    buf[i] |= (uint8_t)(v << sh);
    last = v; ++n; ++totalPhases;
    if (n == 256) emit();
  }
  void emit() {
    if (!n) return;
    while (n & 3) { buf[n >> 2] |= (uint8_t)(last << (6 - 2 * (n & 3))); ++n; }   // hold the last state
    if (fn) fn(ctx, buf, n >> 2);
    n = 0;
  }
  void flush() { emit(); }

  void idle()  { push(1, 1); }
  void start() { push(1, 1); push(0, 1); push(0, 0); }
  void stop()  { push(0, 0); push(0, 1); push(1, 1); }
  void byte(uint8_t v) {
    for (int i = 7; i >= 0; --i) { const int b = (v >> i) & 1; push(b, 0); push(b, 1); push(b, 0); }
    push(0, 0); push(0, 1); push(0, 0);   // ACK slot, SDA held low
  }
};
