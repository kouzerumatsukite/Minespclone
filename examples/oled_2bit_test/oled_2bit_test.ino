// EXPERIMENTAL 2-bit grayscale test for a 128x64 SSD1306 on ESP8266. Not compiled or run by the author (no ESP toolchain here);
// the phase encoder in oled_i2c_phase.h is host-tested (tests/cpp/oled_phase_test.cpp).
//
// Wiring: GPIO13 (D7, HSPI MOSI) -> OLED SDA,  GPIO12 (D6, HSPI MISO) -> OLED SCL,  3V3, GND.
// Use the OLED's own pull-ups or none; the pins are push-pull and the ACK slot is driven low (see oled_i2c_phase.h).
//
// Scene: four vertical background bands (levels 0,1,2,3), a WHITE and a BLACK 2 px vertical line moving 1 px per frame in opposite directions.
// 2 bits = two planes shown alternately: plane H (bit1) at full contrast, plane L (bit0) at about half contrast,
// so levels read 0 : 1 : 2 : 3. Cost: 2 flushes per frame instead of 3 equal-time planes.
#include <Arduino.h>
#include <SPI.h>
#define OLED_ISR_ATTR ICACHE_RAM_ATTR
#include "oled_i2c_phase.h"
#include "oled_async_stream.h"
#include "oled_hexcmd.h"

#define PLAYER        0      // 0 = GPIO bit-bang (safe first test, ~1 MHz I2C), 1 = SPI dual-line FIFO, blocking, 2 = SPI dual-line FIFO, ASYNCHRONOUS plane flush (Timer1 ISR refills the FIFO)
#define CHUNK_US      30     // PLAYER 2: ISR period; one 63-byte chunk shifts in 25 us at 10 MHz, so this leaves ~5 us of slack
#define SPI_PHASE_HZ  10000000UL   // PLAYER 1 only: dual-line clock = phase rate; I2C bit rate = this / 3
#define USE_MUX_SYNC  1      // initial value; change at runtime with ":s 0|1".  // re-send the multiplex ratio (0xA8,0x3F) before each plane: possible scan restart / "VSYNC" (unverified)
#define CONTRAST_HI   0xCF   // initial values; change at runtime with ":h xx" / ":l xx"
#define CONTRAST_LO   0x68   // about half luminance; tune by eye
#define LINE_W        2

static const uint8_t PIN_SDA = 13, PIN_SCL = 12;
static const uint8_t ADDR8 = 0x78;                    // 0x3C << 1

#if PLAYER == 0
static void playBytes(const uint8_t* b, size_t n) {
  const uint32_t both = (1u << PIN_SDA) | (1u << PIN_SCL);
  for (size_t i = 0; i < n; ++i) {
    uint8_t v = b[i];
    for (int p = 0; p < 4; ++p, v <<= 2) {
      const uint8_t pair = v >> 6;
      const uint32_t sda = (OLED_PHASE_SDA_BIT ? (pair >> 1) : (pair & 1)) ? (1u << PIN_SDA) : 0;
      const uint32_t scl = (OLED_PHASE_SDA_BIT ? (pair & 1) : (pair >> 1)) ? (1u << PIN_SCL) : 0;
      GPOS = sda | scl; GPOC = both & ~(sda | scl);
    }
  }
}
static void playerBegin() { pinMode(PIN_SDA, OUTPUT); pinMode(PIN_SCL, OUTPUT); digitalWrite(PIN_SDA, HIGH); digitalWrite(PIN_SCL, HIGH); }
#else   // PLAYER 1 and 2
// Dual-line write: MOSI/MISO both carry data, one pair of bits per SPI clock. Bit-count semantics of SPI1U1 in this mode
// (clocks = bits/2 or = bits) and the MOSI/MISO order are UNVERIFIED: check SCL frequency first with a logic analyser,
// and flip OLED_PHASE_SDA_BIT if SDA/SCL are swapped.
static void playBytes(const uint8_t* b, size_t n) {
  SPI1U |= (1u << 12);                    // SPI_FWRITE_DUAL
  SPI.writeBytes(b, (uint8_t)n);
}
static void playerBegin() {
  SPI.begin();
  SPI.beginTransaction(SPISettings(SPI_PHASE_HZ, MSBFIRST, SPI_MODE0));
  SPI1U |= (1u << 12);
}
#endif

#if PLAYER == 2
// Asynchronous plane flush. Timer1 fires every CHUNK_US; if the SPI is idle the ISR asks the stream for the next 63 bytes, drops them in the
// FIFO and starts the shift, then returns. The main thread keeps rendering. The lines hold their last level between chunks (assumed; verify).
// The ISR and everything it calls live in IRAM and touch only RAM, so a LittleFS write cannot stall it on the flash cache.
static OledAsyncStream g_stream;
static volatile bool g_busy = false;
static void ICACHE_RAM_ATTR spiPumpIsr() {
  if (SPI1CMD & SPIBUSY) return;
  uint32_t fifo[16];
  const size_t n = g_stream.next((uint8_t*)fifo, 63);
  if (!n) { timer1_disable(); g_busy = false; return; }
  for (size_t i = 0; i < (n + 3) / 4; ++i) (&SPI1W0)[i] = fifo[i];
  SPI1U1 = (SPI1U1 & ~(SPIMMOSI << SPILMOSI)) | (((uint32_t)(n * 8 - 1) & SPIMMOSI) << SPILMOSI);
  SPI1CMD |= SPIBUSY;
}
static void asyncWait() { while (g_busy) yield(); }
static void asyncStart(const uint8_t* head, uint16_t hl, const uint8_t* col, const uint8_t* tail, uint16_t tl) {
  asyncWait();
  g_stream.begin(head, hl, col, tail, tl);
  g_busy = true;
  timer1_attachInterrupt(spiPumpIsr);
  timer1_enable(TIM_DIV1, TIM_EDGE, TIM_LOOP);
  timer1_write(CHUNK_US * 80);                      // 80 MHz timer clock
}
#endif

static void flushCb(void*, const uint8_t* b, size_t n) { playBytes(b, n); }
static OledPhaseWriter w;
static uint8_t contrastHi = CONTRAST_HI, contrastLo = CONTRAST_LO, muxSync = USE_MUX_SYNC;
static bool paused = false;

static void sendCmds(const uint8_t* c, size_t n) {
#if PLAYER == 2
  asyncWait();
#endif
  w.start(); w.byte(ADDR8); w.byte(0x00);
  for (size_t i = 0; i < n; ++i) w.byte(c[i]);
  w.stop(); w.flush();
}
// Plane = one byte per column (every page repeats it, because the scene is made of full-height vertical stripes).
static void sendPlane(const uint8_t* col, uint8_t contrast) {
  uint8_t pre[16]; size_t k = 0;
  if (muxSync) { pre[k++] = 0xA8; pre[k++] = 0x3F; }
  pre[k++] = 0x81; pre[k++] = contrast;
  pre[k++] = 0x20; pre[k++] = 0x00;                       // horizontal addressing
  pre[k++] = 0x21; pre[k++] = 0; pre[k++] = 127;
  pre[k++] = 0x22; pre[k++] = 0; pre[k++] = 7;
  sendCmds(pre, k);
  w.start(); w.byte(ADDR8); w.byte(0x40);
  for (int page = 0; page < 8; ++page) for (int x = 0; x < 128; ++x) w.byte(col[x]);
  w.stop(); w.flush();
}

static uint8_t level[128], planeH[2][128], planeL[2][128];   // two sets: one is flushed while the next frame is rendered
#if PLAYER == 2
static uint8_t headBuf[2][160], tailBuf[4]; static uint16_t headLen[2], tailLen; static int headSel = 0;
struct BufSink { uint8_t* d; uint16_t n; };
static void bufSinkCb(void* c, const uint8_t* b, size_t n) { BufSink* s = (BufSink*)c; memcpy(s->d + s->n, b, n); s->n += (uint16_t)n; }
static void startPlane(const uint8_t* col, uint8_t contrast) {
  uint8_t pre[16]; size_t k = 0;
  if (muxSync) { pre[k++] = 0xA8; pre[k++] = 0x3F; }
  pre[k++] = 0x81; pre[k++] = contrast; pre[k++] = 0x20; pre[k++] = 0x00;
  pre[k++] = 0x21; pre[k++] = 0; pre[k++] = 127; pre[k++] = 0x22; pre[k++] = 0; pre[k++] = 7;
  const int sel = headSel ^= 1;                                // the other head buffer may still be streaming
  BufSink hs{headBuf[sel], 0}; OledPhaseWriter hw; hw.fn = bufSinkCb; hw.ctx = &hs;
  hw.start(); hw.byte(ADDR8); hw.byte(0x00); for (size_t i = 0; i < k; ++i) hw.byte(pre[i]); hw.stop();
  hw.start(); hw.byte(ADDR8); hw.byte(0x40); hw.flush();
  headLen[sel] = hs.n;
  if (!tailLen) { BufSink ts{tailBuf, 0}; OledPhaseWriter tw; tw.fn = bufSinkCb; tw.ctx = &ts; tw.stop(); tw.flush(); tailLen = ts.n; }
  asyncStart(headBuf[sel], headLen[sel], col, tailBuf, tailLen);   // returns immediately
}
static void waitPlane() { asyncWait(); }
#else
static void startPlane(const uint8_t* col, uint8_t contrast) { sendPlane(col, contrast); }   // blocking
static void waitPlane() {}
#endif

static void renderFrame(uint32_t f, int set) {
  for (int x = 0; x < 128; ++x) level[x] = x >> 5;               // four shades, 32 px each
  const int xw = f % 128, xb = 127 - (int)(f % 128);
  for (int i = 0; i < LINE_W; ++i) { level[(xw + i) & 127] = 3; level[(xb + i) & 127] = 0; }   // white line, then black line on top
  for (int x = 0; x < 128; ++x) { planeH[set][x] = (level[x] & 2) ? 0xFF : 0x00; planeL[set][x] = (level[x] & 1) ? 0xFF : 0x00; }
}

static void oledInit() {
  const uint8_t init[] = { 0xAE, 0xD5, 0x80, 0xA8, 0x3F, 0xD3, 0x00, 0x40, 0x8D, 0x14, 0x20, 0x00, 0xA1, 0xC8, 0xDA, 0x12,
                           0x81, 0xCF, 0xD9, 0xF1, 0xDB, 0x40, 0xA4, 0xA6, 0xAF };
  sendCmds(init, sizeof(init));
}

// Serial console. A line of hex bytes is sent as ONE command transaction (control byte 0x00), e.g. "D5 F0" sets the display clock.
// Lines starting with ':' control the sketch.  Settings you send (D5, D9, DB, A8...) persist until ":i" re-runs the init.
// Note: every plane flush re-sends contrast (0x81) and, if sync is on, 0xA8 0x3F, so use ":h/:l/:s" for those instead.
static char lineBuf[96]; static size_t lineLen = 0;
static void handleLine(char* l) {
  while (*l == ' ') ++l;
  if (!*l) return;
  if (*l == ':') {
    const char c = l[1]; const char* a = l + 2; uint8_t v[1];
    if (c == 'p') { paused = !paused; Serial.println(paused ? "animation paused" : "animation running"); }
    else if (c == 'i') { oledInit(); Serial.println("init sent"); }
    else if (c == 'h' || c == 'l') { if (oledParseHex(a, v, 1) == 1) { (c == 'h' ? contrastHi : contrastLo) = v[0]; Serial.printf("contrast %s = %02X\n", c == 'h' ? "hi" : "lo", v[0]); } else Serial.println("usage :h xx"); }
    else if (c == 's') { muxSync = (strchr(a, '1') != nullptr); Serial.printf("mux sync %u\n", muxSync); }
    else Serial.println("hex bytes -> OLED command.  :p pause  :i init  :h xx  :l xx contrast hi/lo  :s 0|1 mux sync");
    return;
  }
  uint8_t b[48]; const int n = oledParseHex(l, b, sizeof(b));
  if (n < 0) { Serial.println("bad hex (use pairs like D5 F0)"); return; }
  if (n == 0) return;
  sendCmds(b, (size_t)n);
  Serial.print("sent:"); for (int i = 0; i < n; ++i) Serial.printf(" %02X", b[i]); Serial.println();
}
static void pollSerial() {
  while (Serial.available()) {
    const char c = (char)Serial.read();
    if (c == '\n' || c == '\r') { lineBuf[lineLen] = 0; handleLine(lineBuf); lineLen = 0; }
    else if (lineLen < sizeof(lineBuf) - 1) lineBuf[lineLen++] = c;
  }
}

void setup() {
  Serial.begin(115200);
  playerBegin();
  oledNibbleInit();
  w.fn = flushCb;
  w.idle(); w.flush();
  oledInit();
  renderFrame(0, 0);
  Serial.println("Type hex opcodes (e.g. D5 F0) to send to the SSD1306, or :? for help");
}

void loop() {
  static uint32_t f = 0, t0 = 0, n = 0; static int cur = 0;
  pollSerial();
  const uint32_t fn = paused ? f : f + 1; const int nxt = cur ^ 1;
  startPlane(planeH[cur], contrastHi);     // PLAYER 2: returns at once, the ISR shifts it out
  renderFrame(fn, nxt);                    // ...so this render overlaps the flush
  waitPlane();
  startPlane(planeL[cur], contrastLo);
  waitPlane();
  f = fn; cur = nxt;
  if (++n == 30) { const uint32_t t = micros(); Serial.printf("%lu us per frame (2 planes)\n", (unsigned long)((t - t0) / n)); t0 = t; n = 0; }
}
