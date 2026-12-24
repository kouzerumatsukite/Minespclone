#pragma once
// Phase encoder: FlashText helpers, I2C phase stream for the SPI FIFO (split from oled_2bit_core.h, Refactor v2 Phase 4).
// Not a stand-alone header: include oled_2bit_core.h, which pulls the pieces in this order (code order is unchanged).
namespace oled2 {
static const int MAX_PLANES = 4;
// Copy a flash string (texts below are PROGMEM so they cost no DRAM on the ESP8266).
static inline void copyP(char* dst, size_t n, const char* src) {
  if (!n) return;
  size_t i = 0;
  for (; i + 1 < n; ++i) { const char c = (char)OLED2_RB(src + i); if (!c) break; dst[i] = c; }
  dst[i] = '\0';
}
// V63fh: append a flash string (bounded by n, the whole buffer).
static inline void appendP(char* dst, size_t n, const char* src) {
  size_t at = 0; while (at + 1 < n && dst[at]) ++at;
  copyP(dst + at, n - at, src);
}
// V63fh: a short-lived RAM copy of a flash text, for calls that read the bytes directly (drawing, %s arguments):
// FT("Yes") lives until the end of the statement. Texts in FT/PSTR cost no DRAM (the SRAM hunt).
struct FlashText { char s[48]; explicit FlashText(const char* p) { copyP(s, sizeof s, p); } const char* c() const { return s; } };
#define FT(str) (oled2::FlashText(PSTR(str)).c())
static const int HUD_ROWS = 16;              // the yellow band: settings line + status line, always white

// ---------------------------------------------------------------- I2C phase encoding ---------------------------------
// Which bit of a 2-bit phase pair drives SDA. The wiring is fixed: GPIO13 (MOSI) = SDA, GPIO12 (MISO) = SCL.
// V63eg: the owner's logic analyzer showed the ESP8266 dual write puts the HIGH bit of each pair on MISO and the low
// bit on MOSI (with the old high-on-MOSI order the clock pattern came out on SDA and the data on SCL). So 0 is the
// default ("SPI Lines: Normal"); "Swapped" stays as an escape hatch.
static uint8_t sda_high_bit = 0;
static inline uint8_t pairOf(int sda, int scl) {
  return sda_high_bit ? (uint8_t)(((sda & 1) << 1) | (scl & 1)) : (uint8_t)(((scl & 1) << 1) | (sda & 1));
}
// V63em: START hold, STOP setup and bus-free time in phases (one phase = one SPI clock in dual mode), stretched to
// the SSD1306 Rev 1.5 I2C minimums for the chosen clock (tHSTART 0.6 us, tSSTOP 0.6 us, tIDLE 1.3 us). Data bits
// stay 3 phases each: they are 99 % of the stream, so above ~1.2 MHz the bit cycle (2.5 us) and, from 4 MHz, the
// SDA hold (0.3 us) remain faster than the datasheet minimum, as before.
static uint8_t t_hstart = 1, t_sstop = 1, t_idle = 1;
static inline uint8_t phasesFor(uint32_t ns, uint32_t clockHz) {
  const uint32_t n = (uint32_t)(((uint64_t)ns * clockHz + 999999999ULL) / 1000000000ULL);
  return (uint8_t)(n < 1 ? 1 : (n > 200 ? 200 : n));   // V63ff: up to 80 MHz (was 60)
}
static void phaseTiming(uint32_t clockHz) {
  t_hstart = phasesFor(600, clockHz);
  t_sstop = phasesFor(600, clockHz);
  const uint8_t freeN = phasesFor(1300, clockHz);       // STOP's trailing idle + the next START's leading idle
  t_idle = (uint8_t)(freeN > 1 ? freeN - 1 : 1);
}
// V63fb: the stream is made of 7-byte blocks (28 phases), and FIFO chunks are cut only between blocks.
// The owner's captures (V63ez, V63fa, 400 kHz) show what the ESP8266 does at the end of every FIFO transfer: on the
// trailing SCK fall both lines go LOW (MOSI and MISO shift out 0), about 3 us later MISO (= SCL) is released and the
// pull-up takes it high, and the next transfer drives it again. So every gap adds: SDA -> 0, SCL low, then SCL high.
// V63ea..V63ez ended chunks in the middle of bytes, V63fa ended them with SCL high (then pulled low and released =
// one extra clock): both slip bits. A gap is harmless only where the stream itself is "SDA 0, SCL low" and its next
// phase is "SDA 0, SCL high" (the gap's SCL rise is then the intended one, and if the gap is too short to float, the
// next chunk drives it), or where the bus is idle (a stray START/STOP with no byte).
// Every block boundary is one of those two, and the chunker only cuts at block boundaries:
//   byte unit (any I2C byte: address, control, command or data), 28 phases:
//     (0,H) (0,H)                    the previous ACK's clock-high (or (1,H) (0,H) = idle + START for the first byte)
//     8 x [(p,L) (b,L) (b,H)]        p = previous bit (SDA held while SCL falls), bit b set up, clock high
//     (b0,L) (0,L)                   ACK slot set up: SDA low (the panel pulls it low too), SCL low
//   STOP block: (0,H) the ACK clock, (0,L) the panel releases SDA, (0,H) x STOP setup, then (1,H) (STOP, bus free);
//   more idle blocks if needed.
// SCL high is one phase per bit and the START hold one phase: within the datasheet up to a 1.6 MHz SPI clock, beyond it
// as fast as the bits themselves (as before). STOP setup and bus-free time still follow phaseTiming.
static const uint8_t BLOCK = 7;                         // stream bytes per block; chunks are whole blocks
struct PhaseWriter {
  uint8_t* out = nullptr; uint16_t cap = 0, n = 0;
  uint8_t acc = 0, k = 0, last = 3; bool overflow = false, pendingStart = false;
  void reset(uint8_t* o, uint16_t c) { out = o; cap = c; n = 0; acc = 0; k = 0; last = pairOf(1, 1); overflow = false; pendingStart = false; }
  void push(int d, int scl) {
    const uint8_t v = pairOf(d, scl);
    acc = (uint8_t)(acc | (v << (6 - 2 * k))); last = v;
    if (++k == 4) { if (n < cap) out[n++] = acc; else overflow = true; acc = 0; k = 0; }
  }
  void idleBlock() { for (int i = 0; i < 4 * BLOCK; ++i) push(1, 1); }
  void idle() {}                                         // blocks already end idle (STOP) or start from idle
  void start() { pendingStart = true; }                  // the next byte unit begins with the START
  void byte(uint8_t v) {
    if (pendingStart) { push(1, 1); push(0, 1); pendingStart = false; } else { push(0, 1); push(0, 1); }
    int p = 0;
    for (int i = 7; i >= 0; --i) { const int b = (v >> i) & 1; push(p, 0); push(b, 0); push(b, 1); p = b; }
    push(p, 0); push(0, 0);
  }
  void stop() {                                          // after a byte unit (SDA low, SCL low)
    // V63fd: the last ACK's clock, then SCL low so the panel lets go of SDA, then the STOP. Without the low phase
    // the panel still held SDA low (its ACK) and no STOP ever reached it (V63fb capture).
    push(0, 1); push(0, 0);
    uint8_t ks = t_sstop < 1 ? 1 : t_sstop; if (ks > 4 * BLOCK - 3) ks = 4 * BLOCK - 3;
    for (uint8_t i = 0; i < ks; ++i) push(0, 1);
    int freeN = 1;                                       // the next START unit's leading idle phase
    while (k || (n % BLOCK)) { push(1, 1); ++freeN; }
    while (freeN < t_idle + 1) { idleBlock(); freeN += 4 * BLOCK; }
  }
};
static inline void phaseHold(PhaseWriter&) {}            // everything is whole blocks
// expandByte tables: the 7 stream bytes of a byte unit depend on bit pairs (see the layout above):
// o0: b7, o1: b7 b6, o2: b6 b5, o3: b4 b3, o4: b3 b2, o5: b2 b1, o6: b0.
static uint8_t u0[2], u1[4], u2[4], u3[4], u4[4], u5[4], u6[2];
// Rebuild after sda_high_bit changes.
static void tablesInit() {
  uint8_t o[BLOCK];
  auto unit = [&](uint8_t v) { PhaseWriter w; w.reset(o, BLOCK); w.byte(v); };
  for (int i = 0; i < 2; ++i) { unit((uint8_t)(i << 7)); u0[i] = o[0]; unit((uint8_t)i); u6[i] = o[6]; }
  for (int i = 0; i < 4; ++i) {
    unit((uint8_t)(i << 6)); u1[i] = o[1];
    unit((uint8_t)(i << 5)); u2[i] = o[2];
    unit((uint8_t)(i << 3)); u3[i] = o[3];
    unit((uint8_t)(i << 2)); u4[i] = o[4];
    unit((uint8_t)(i << 1)); u5[i] = o[5];
  }
}
OLED2_ISR static inline void expandByte(uint8_t v, uint8_t* o) {
  o[0] = u0[v >> 7]; o[1] = u1[v >> 6]; o[2] = u2[(v >> 5) & 3]; o[3] = u3[(v >> 3) & 3];
  o[4] = u4[(v >> 2) & 3]; o[5] = u5[(v >> 1) & 3]; o[6] = u6[v & 1];
}
// One command transaction (control byte 0x00). Returns stream bytes, 0 if cap is too small.
static uint16_t buildCommands(uint8_t* out, uint16_t cap, uint8_t addr7, const uint8_t* cmds, unsigned count) {
  PhaseWriter w; w.reset(out, cap);
  w.idle(); w.start(); w.byte((uint8_t)(addr7 << 1)); w.byte(0x00);
  for (unsigned i = 0; i < count; ++i) w.byte(cmds[i]);
  w.stop(); phaseHold(w);
  return w.overflow ? 0 : w.n;
}
// Head of one plane: command transaction (optional mux re-write, contrast, horizontal addressing over the whole panel),
// then START + address + 0x40 (data follows).
static const uint16_t HEAD_CAP = 224, TAIL_CAP = 35;   // V63fz: tail 35 = its size at 80 MHz (was 63)
static const uint16_t HEAD_CAP_KEEP_NOTE = 0;   // V63fb: 7-byte units (head <= 2 STARTs + 17 bytes + STOP)
// V63ex: startLineCmd = the 40h..7Fh command to restore the base start line after a low-mux phase (0 = none).
// V63fw: the firmware no longer sends one-transaction planes; kept for the host stream tests (non-paged PlaneStream).
static inline uint16_t buildHead(uint8_t* out, uint16_t cap, uint8_t addr7, uint8_t contrast, bool muxSync, uint8_t startLineCmd = 0) {
  PhaseWriter w; w.reset(out, cap);
  w.idle(); w.start(); w.byte((uint8_t)(addr7 << 1)); w.byte(0x00);
  if (muxSync) { w.byte(0xA8); w.byte(0x3F); }
  if (startLineCmd) w.byte(startLineCmd);                 // V63ep/V63ex: back to the base start line after a C8h low-mux phase
  const uint8_t cmds[] = {0x81, contrast, 0x20, 0x00, 0x21, 0, 127, 0x22, 0, 7};
  for (uint8_t c : cmds) w.byte(c);
  w.stop(); w.start(); w.byte((uint8_t)(addr7 << 1)); w.byte(0x40);
  phaseHold(w);
  return w.overflow ? 0 : w.n;
}
// V63es Park+write: the head without contrast or mux (addressing only), then the data START. V63fw: host stream tests only.
static inline uint16_t buildDataHead(uint8_t* out, uint16_t cap, uint8_t addr7) {
  PhaseWriter w; w.reset(out, cap);
  w.idle(); w.start(); w.byte((uint8_t)(addr7 << 1)); w.byte(0x00);
  const uint8_t cmds[] = {0x20, 0x00, 0x21, 0, 127, 0x22, 0, 7};
  for (uint8_t c : cmds) w.byte(c);
  w.stop(); w.start(); w.byte((uint8_t)(addr7 << 1)); w.byte(0x40);
  phaseHold(w);
  return w.overflow ? 0 : w.n;
}
// V63et page-by-page writes: one page's header (horizontal mode, full width, that page only, then the data START);
// the page then ends with the normal tail (STOP). The plane head becomes a command-only transaction (headCommands).
static const uint16_t PAGE_HDR_CAP = 119;               // V63fz: its size at 80 MHz (was 140)              // V63fb: 12 byte units + STOP block(s); V63ff: 5 at 80 MHz
// V63fz: every slot is sized to its worst case at the fastest SPI clock (80 MHz: the START/STOP/idle holds are longest
// there); tests/cpp/oled2_stream_test.cpp checks each builder at every listed clock against these caps.
static const uint16_t SHEAD_CAP = 98;                   // V63fw: a plane's head is commands only (V63fz: was 63, too small above ~20 MHz; V63gs: 7 commands, was 84)
static const uint16_t PRE_CAP = 84;                     // mux pulse transaction (V63gs: 5 commands with Mux high, was 2 / 63)
static const uint16_t MID_CAP = 70;                     // V63eq: the delayed start-line transaction (V63gs: + D3 offset, 3 commands, was 56)
static const uint16_t UNPARK_CAP = 98;                  // V63es: Park+write unpark transaction per plane (V63gs: 7 commands, was 5 / 84)
// V63fz: the session setup (clean state + D5/D9/DB/scan/offset/start line) is no longer held in stream_buf: sendSetup
// builds it on the stack in transactions of up to SETUP_CHUNK_CMDS command bytes, cut between commands.
static const unsigned SETUP_CHUNK_CMDS = 12;
static const uint16_t SETUP_CHUNK_CAP = 133;
static uint16_t buildPageHeader(uint8_t* out, uint16_t cap, uint8_t addr7, uint8_t page) {
  PhaseWriter w; w.reset(out, cap);
  w.idle(); w.start(); w.byte((uint8_t)(addr7 << 1)); w.byte(0x00);
  const uint8_t cmds[] = {0x20, 0x00, 0x21, 0, 127, 0x22, page, page};
  for (uint8_t c : cmds) w.byte(c);
  w.stop(); w.start(); w.byte((uint8_t)(addr7 << 1)); w.byte(0x40);
  phaseHold(w);
  return w.overflow ? 0 : w.n;
}
// The plane head as a command transaction only (no data START), for page-by-page writes.
static uint16_t buildHeadCommands(uint8_t* out, uint16_t cap, uint8_t addr7, uint8_t contrast, bool muxSync, uint8_t startLineCmd) {
  PhaseWriter w; w.reset(out, cap);
  w.idle(); w.start(); w.byte((uint8_t)(addr7 << 1)); w.byte(0x00);
  if (muxSync) { w.byte(0xA8); w.byte(0x3F); }
  if (startLineCmd) w.byte(startLineCmd);
  w.byte(0x81); w.byte(contrast);
  w.stop(); phaseHold(w);
  return w.overflow ? 0 : w.n;
}
static uint16_t buildTail(uint8_t* out, uint16_t cap) {
  PhaseWriter w; w.reset(out, cap); w.stop(); phaseHold(w);
  return w.overflow ? 0 : w.n;
}

// V63en: vertical mirror of a 128x64 page buffer: page p <-> page 7-p, bits reversed (row y <-> row 63-y).
static const uint8_t REV4[16] = {0x0, 0x8, 0x4, 0xC, 0x2, 0xA, 0x6, 0xE, 0x1, 0x9, 0x5, 0xD, 0x3, 0xB, 0x7, 0xF};   // RAM: ISR
OLED2_ISR static inline uint8_t rev8(uint8_t b) { return (uint8_t)((REV4[b & 15] << 4) | REV4[b >> 4]); }
// Byte i of the mirrored image, read from the unmirrored buffer.
OLED2_ISR static inline uint8_t mirrorByteAt(const uint8_t* buf, uint16_t i) {
  return rev8(buf[(uint16_t)(((7U - (i >> 7)) << 7) | (i & 127U))]);
}
// V63er: byte i as sent: mirrored or not, and black unless the plane is shown or the byte lies in a HUD page.
OLED2_ISR static inline uint8_t planeByte(const uint8_t* buf, uint16_t i, bool vflip, bool shown, uint8_t hudPages) {
  const uint16_t src = vflip ? (uint16_t)(((7U - (i >> 7)) << 7) | (i & 127U)) : i;
  if (!shown && !((hudPages >> (src >> 7)) & 1)) return 0;
  return vflip ? rev8(buf[src]) : buf[src];
}
// In place (an involution: applying it twice restores the buffer).
static void mirrorPlane(uint8_t* buf) {
  for (uint16_t p = 0; p < 4; ++p)
    for (uint16_t x = 0; x < 128; ++x) {
      uint8_t* a = buf + p * 128 + x; uint8_t* b = buf + (7 - p) * 128 + x;
      const uint8_t t = rev8(*a); *a = rev8(*b); *b = t;
    }
}

}  // namespace oled2
