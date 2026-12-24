#pragma once
// Refactor v2 Phase 4: I2S transport and SLC DMA (ESP8266) of device_oled_2bit_impl.h (code moved unchanged, same order). Included only from there.
namespace oled2 {
// ---------------------------------------------------------------- I2S (ESP8266, V64ab) ------------------------------
// The grey stream through the I2S transmitter: WS (GPIO2) is SCL and DOUT (GPIO3) is SDA (oled_2bit_i2s.h turns the
// phase stream into one 32-bit word per SCL cycle). The words reach the I2S block through the SLC DMA: a ring of
// I2S_BUFS buffers of I2S_BUF_WORDS words, each refilled by the SLC interrupt right after it has been sent, so a refill
// plays I2S_BUFS - 1 buffers later. The refill runs the same PlaneStream the SPI transports use; its plane / mux holds are
// timed in CPU cycles on the wire (i2s_tail_t = when the next word will be on the pins), not from when it was built.
// "I2S" (blocking) and "I2S async" share the ring: the DMA runs from session start to session end and sends idle frames
// (SDA high, SCL clocking, which the panel ignores) whenever the stream has nothing to say.
// The register setup follows the Arduino core's core_esp8266_i2s.cpp (TX only, 16 bit channels, 32 BCK per WS period).
#if OLED2_I2S_8266
static const uint8_t I2S_BUFS = 6;
static const uint8_t I2S_BUF_WORDS = 64;
static const uint8_t I2S_PIN_WS = 2, I2S_PIN_DATA = 3;   // fixed by the chip: I2SO_WS, I2SO_DATA
struct SlcItem {                                        // the SLC DMA descriptor (as in the core)
  uint32_t blocksize : 12, datalen : 12, unused : 5, sub_sof : 1, eof : 1;
  volatile uint32_t owner : 1;
  uint32_t* buf_ptr; SlcItem* next;
};
static SlcItem* i2s_item = nullptr;
static uint32_t* i2s_buf[I2S_BUFS] = {};
static i2s::Transcoder i2s_tc;
static i2s::SlotMap i2s_map;
static uint8_t* i2s_src = nullptr; static const uint8_t I2S_SRC_BYTES = 136; static volatile uint8_t i2s_src_n = 0, i2s_src_i = 0;   // the stream chunk (or setup bytes) being transcoded
static volatile bool i2s_feed = false, i2s_drained = true, i2s_async_running = false, i2s_open_ = false;
static uint8_t i2s_fill_idx = 0;
static uint32_t i2s_word_cycles = 0, i2s_tail_t = 0, i2s_buf_cycles = 0;
static i2s::Dividers i2s_div = {1, 1, 0};

OLED2_ISR static void i2sFill(uint32_t* b) {
  uint32_t t = i2s_tail_t;
  for (uint8_t i = 0; i < I2S_BUF_WORDS; ++i, t += i2s_word_cycles) {
    while (!i2s_tc.avail()) {
      if (i2s_src_i < i2s_src_n) { i2s::pushStreamByte(i2s_tc, i2s_src[i2s_src_i++], sda_high_bit); continue; }
      if (i2s_feed) {
        if (stream.finished) i2s_feed = false, i2s_drained = true, i2s_async_running = false;
        else { i2s_src_i = 0; i2s_src_n = (uint8_t)stream.next(i2s_src, I2S_SRC_BYTES, t); if (i2s_src_n) continue; }
      }
      i2s_tc.flushPending();                            // a hold, or nothing to send: close the frame in progress
      break;
    }
    b[i] = i2s_tc.avail() ? i2s_tc.pop() : i2s_tc.idleWord();
  }
  i2s_tail_t = t;
}
OLED2_ISR static void i2sIsr() {
  const uint32_t st = SLCIS;
  SLCIC = 0xFFFFFFFF;
  if (!(st & SLCIRXEOF)) return;
  const uint8_t last = (uint8_t)(((const SlcItem*)SLCRXEDA) - i2s_item);   // the buffer that just finished
  for (uint8_t n = 0; n < I2S_BUFS; ++n) {              // coalesced interrupts: refill everything up to `last`
    const uint8_t idx = i2s_fill_idx;
    i2sFill(i2s_buf[idx]);
    i2s_item[idx].owner = 1;                            // hand it back (the emulator's SLC model clears it when a buffer ends)
    i2s_fill_idx = (uint8_t)((idx + 1) % I2S_BUFS);
    if (idx == last) break;
  }
}
static void i2sSetDividers(uint8_t d1, uint8_t d2) {    // the core's i2s_set_dividers() with 16-bit channels
  uint32_t c = I2SC;
  c |= I2STXR; I2SC = c;                                // hold the transmitter in reset while the clock changes
  c &= ~(I2STSM | I2SRSM | (I2SBMM << I2SBM) | (I2SBDM << I2SBD) | (I2SCDM << I2SCD));
  c |= I2SRF | I2SMR | I2SRMS | I2STMS | ((uint32_t)(d1 & I2SBDM) << I2SBD) | ((uint32_t)(d2 & I2SCDM) << I2SCD);
  I2SC = c;
  c &= ~I2STXR; I2SC = c;
}
static void i2sDmaStart() {
  ETS_SLC_INTR_DISABLE();
  for (uint8_t k = 0; k < I2S_BUFS; ++k) i2s_item[k].owner = 1;
  SLCC0 |= SLCRXLR | SLCTXLR; SLCC0 &= ~(SLCRXLR | SLCTXLR);
  SLCIC = 0xFFFFFFFF;
  SLCC0 &= ~(SLCMM << SLCM); SLCC0 |= (1 << SLCM);
  SLCRXDC |= SLCBINR | SLCBTNR;
  SLCRXDC &= ~(SLCBRXFE | SLCBRXEM | SLCBRXFM);
  SLCTXL &= ~(SLCTXLAM << SLCTXLA); SLCRXL &= ~(SLCRXLAM << SLCRXLA);
  SLCTXL |= (uint32_t)&i2s_item[1] << SLCTXLA;          // the unused TX link still needs a valid descriptor
  SLCRXL |= (uint32_t)&i2s_item[0] << SLCRXLA;          // data to the I2S block goes through the RX link
  ETS_SLC_INTR_ATTACH(i2sIsr, NULL);
  SLCIE = SLCIRXEOF;
  ETS_SLC_INTR_ENABLE();
  SLCTXL |= SLCTXLS; SLCRXL |= SLCRXLS;
}
static void i2sDmaStop() {
  ETS_SLC_INTR_DISABLE();
  SLCIC = 0xFFFFFFFF; SLCIE = 0;
  SLCTXL &= ~(SLCTXLAM << SLCTXLA); SLCRXL &= ~(SLCRXLAM << SLCRXLA);
}
static void i2sFillAll(uint32_t word) { for (uint8_t k = 0; k < I2S_BUFS; ++k) for (uint8_t i = 0; i < I2S_BUF_WORDS; ++i) i2s_buf[k][i] = word; }
// Send one known word forever and watch WS / SDA on the pins (GPIO_IN): where in the frame does the bit land?
static int i2sProbeBit(uint8_t bit) {
  const unsigned N = 1800;
  uint8_t* cap = (uint8_t*)malloc(N);
  if (!cap) return -1;
  i2sFillAll(1UL << bit);
  I2SC |= I2SRST; I2SC &= ~I2SRST;                      // V64ah: empty the TX FIFO, else the last probe's words (it
                                                        // holds ~128) are what the pins show at 2 kHz, for every bit
  i2sDmaStart();                                        // no refills: SLCIE is cleared below, the ring just repeats
  SLCIE = 0;
  I2SC |= I2STXS;
  delayMicroseconds(1500);
  const uint32_t step = ESP.getCpuFreqMHz();            // ~1 us between samples
  uint32_t next = ESP.getCycleCount();
  for (unsigned i = 0; i < N; ++i) {
    while ((int32_t)(ESP.getCycleCount() - next) < 0) {}
    next += step;
    const uint32_t g = GPI;
    cap[i] = (uint8_t)(((g >> I2S_PIN_WS) & 1U) | (((g >> I2S_PIN_DATA) & 1U) << 1));
  }
  I2SC &= ~I2STXS;
  i2sDmaStop();
  const int slot = i2s::slotOfPulse(cap, N);
  free(cap);
  return slot;
}
static bool i2sOpen() {
  i2s_item = (SlcItem*)calloc(I2S_BUFS, sizeof(SlcItem));
  i2s_src = (uint8_t*)malloc(I2S_SRC_BYTES);
  bool ok = i2s_item != nullptr && i2s_src != nullptr;
  for (uint8_t k = 0; k < I2S_BUFS && ok; ++k) { i2s_buf[k] = (uint32_t*)calloc(I2S_BUF_WORDS, 4); ok = i2s_buf[k] != nullptr; }
  if (!ok) {
    for (uint8_t k = 0; k < I2S_BUFS; ++k) { free(i2s_buf[k]); i2s_buf[k] = nullptr; }
    free(i2s_item); i2s_item = nullptr; free(i2s_src); i2s_src = nullptr;
    platformLog("[OLED2] ERROR | no DMA memory for the I2S transport\n");
    return false;
  }
  for (uint8_t k = 0; k < I2S_BUFS; ++k) {
    i2s_item[k].blocksize = I2S_BUF_WORDS * 4; i2s_item[k].datalen = I2S_BUF_WORDS * 4;
    i2s_item[k].unused = 0; i2s_item[k].sub_sof = 0; i2s_item[k].eof = 1; i2s_item[k].owner = 1;
    i2s_item[k].buf_ptr = i2s_buf[k]; i2s_item[k].next = &i2s_item[(k + 1) % I2S_BUFS];
  }
  OLED2_I2S_PINFUNC(I2S_PIN_WS); OLED2_I2S_PINFUNC(I2S_PIN_DATA);   // I2SO_WS, I2SO_DATA (as the core does)
  I2S_CLK_ENABLE();
  I2SIC = 0x3F; I2SIE = 0;
  I2SC &= ~I2SRST; I2SC |= I2SRST; I2SC &= ~I2SRST;
  I2SFC &= ~(I2SDE | (I2STXFMM << I2STXFM) | (I2SRXFMM << I2SRXFM));   // 16 bit, dual channel
  I2SFC |= I2SDE;                                       // DMA on
  I2SCC &= ~((I2STXCMM << I2STXCM) | (I2SRXCMM << I2SRXCM));
  i2s_div = i2s::dividersFor(i2cClockHz(cur.i2c_clock));
  i2sSetDividers(i2s_div.d1, i2s_div.d2);
  // Where do the data bits land against WS? Probe three words at a slow clock and check the layout the transcoder
  // assumes (V64ah: a check only; the old rebuilt map could not express that a frame spans two words).
  i2s_map.setDefault();
  { i2sSetDividers(50, 50);                             // SCL 2 kHz: ~15 us per bit slot, plenty of samples
    const int p0 = i2sProbeBit(0), p1 = i2sProbeBit(1), p16 = i2sProbeBit(16);
    const int lag = i2s::probeLag(p0, p1, p16);
    if (lag >= 0) platformLog("[OLED2] I2S slots: bit0 %d, bit1 %d, bit16 %d (expected layout, data lag %d slot)\n", p0, p1, p16, lag);
    else platformLog("[OLED2] I2S WARNING | slots bit0 %d, bit1 %d, bit16 %d differ from the expected layout (16, 15, 0): the panel may not follow\n", p0, p1, p16);
    I2SC |= I2SRST; I2SC &= ~I2SRST;                    // V64ah: drop the probe words still in the FIFO
    i2sSetDividers(i2s_div.d1, i2s_div.d2); }
  i2s_tc.reset(); i2s_tc.w.build(i2s_map); i2s_tc.idle_frames = i2s::idleFramesFor(i2s_div.sclHz);
  const uint32_t mhz = ESP.getCpuFreqMHz();
  i2s_word_cycles = (uint32_t)((uint64_t)mhz * 1000000ULL / i2s_div.sclHz);
  i2s_buf_cycles = i2s_word_cycles * I2S_BUF_WORDS;
  i2s_src_n = i2s_src_i = 0;
  i2s_feed = false; i2s_drained = true; i2s_async_running = false;
  i2s_fill_idx = 0;
  i2s_tail_t = ESP.getCycleCount() + 20U * mhz;         // the ring starts a few microseconds from now
  for (uint8_t k = 0; k < I2S_BUFS; ++k) i2sFill(i2s_buf[k]);   // idle frames
  i2sDmaStart();
  I2SC |= I2STXS;
  i2s_open_ = true;
  platformLog("[OLED2] I2S SCL %lu Hz (5 MHz / %u / %u), %u x %u word ring, SDA GPIO%u = DOUT, SCL GPIO%u = WS\n", (unsigned long)i2s_div.sclHz,
              (unsigned)i2s_div.d1, (unsigned)i2s_div.d2, (unsigned)I2S_BUFS, (unsigned)I2S_BUF_WORDS, (unsigned)I2S_PIN_DATA, (unsigned)I2S_PIN_WS);
  if (i2s_div.sclHz > 600000UL) platformLog("[OLED2] I2S WARNING | above ~600 kHz the refill interrupt may not keep up\n");
  return true;
}
// Wait until the words already queued have been sent (the ring then holds only idle frames).
static void i2sWaitSent() {
  const uint32_t end = i2s_tail_t;                      // everything queued so far is on the pins by then
  while ((int32_t)(ESP.getCycleCount() - end) < 0) yield();
}
static void i2sSendRaw(const uint8_t* b, size_t n) {   // setup transactions: through the same chunk buffer, while no stream runs
  while (n) {
    const uint8_t m = n > 133U ? 133U : (uint8_t)n;
    while (i2s_src_i < i2s_src_n) yield();
    i2s_src_n = 0; i2s_src_i = 0; memcpy(i2s_src, b, m); i2s_src_n = m;
    b += m; n -= m;
  }
  while (i2s_src_i < i2s_src_n) yield();
  i2sWaitSent();
}
static void i2sAsyncStop() {
  if (!i2s_async_running) return;
  stream.requestStop();
  const uint32_t t0 = millis();
  while (i2s_async_running && millis() - t0 < 300U) yield();
  i2s_feed = false; i2s_async_running = false;
  i2sWaitSent();
}
static void i2sClose() {
  if (!i2s_open_) return;
  i2sAsyncStop();
  i2s_feed = false;
  I2SC &= ~I2STXS;
  i2sDmaStop();
  I2SC &= ~I2SRST; I2SC |= I2SRST; I2SC &= ~I2SRST;
  for (uint8_t k = 0; k < I2S_BUFS; ++k) { free(i2s_buf[k]); i2s_buf[k] = nullptr; }
  free(i2s_item); i2s_item = nullptr; free(i2s_src); i2s_src = nullptr;
  pinMode(I2S_PIN_WS, INPUT_PULLUP); pinMode(I2S_PIN_DATA, INPUT_PULLUP);   // the panel init that follows sets the I2C pins up again
  i2s_open_ = false;
  platformLog("[OLED2] I2S closed\n");
}
static void i2sPrepareStream() {
  i2s_src_n = i2s_src_i = 0; i2s_drained = false;
}
static void i2sAsyncStart() {
  if (i2s_async_running) return;
  i2s_feed = false;
  stream.begin(true, 0);
  i2sPrepareStream();
  i2s_async_running = true; i2s_feed = true;
}
static void i2sSendAll() {
  i2s_feed = false;
  stream.begin(false, stream.nplanes);
  i2sPrepareStream();
  i2s_feed = true;
  while (!i2s_drained) yield();                         // long plane-time holds yield (watchdog, Wi-Fi)
  i2sWaitSent();
}
static uint32_t i2sRingBytes() { return i2s_item ? (uint32_t)I2S_BUFS * (I2S_BUF_WORDS * 4U + sizeof(SlcItem)) + I2S_SRC_BYTES : 0U; }
#else
static volatile bool i2s_async_running = false;
static bool i2sOpen() { return false; }
static void i2sClose() {}
static void i2sAsyncStop() {}
static void i2sAsyncStart() {}
static void i2sSendAll() {}
static void i2sSendRaw(const uint8_t*, size_t) {}
static uint32_t i2sRingBytes() { return 0; }
#endif
}  // namespace oled2
