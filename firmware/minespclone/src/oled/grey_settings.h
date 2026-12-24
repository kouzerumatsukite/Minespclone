#pragma once
// Grey settings: transports, mux, plane time, clamp, session commands (split from oled_2bit_core.h, Refactor v2 Phase 4).
// Not a stand-alone header: include oled_2bit_core.h, which pulls the pieces in this order (code order is unchanged).
namespace oled2 {
// ---------------------------------------------------------------- settings --------------------------------------------
// Saved in /oled2.cfg only when the demo's "Apply settings?" is answered Yes; gameplay uses the saved copy.
// V64ab: T_I2S / T_I2S_ASYNC (appended: saved indices stay valid) = the same stream through the ESP8266 I2S transmitter
// (WS = SCL on GPIO2, DOUT = SDA on GPIO3, oled_2bit_i2s.h). A board offers either the SPI pair or the I2S pair, never both:
// fast_family says which one the Transport row cycles through.
enum Transport : uint8_t { T_I2C = 0, T_SPI, T_SPI_ASYNC, T_I2S, T_I2S_ASYNC, T_COUNT };
enum FastFamily : uint8_t { FAM_SPI = 0, FAM_I2S = 1 };
static uint8_t fast_family = FAM_SPI;                    // set by the device from the wiring (spiAvailable())
static inline bool transportAsync(uint8_t t) { return t == T_SPI_ASYNC || t == T_I2S_ASYNC; }
static inline bool transportI2s(uint8_t t) { return t == T_I2S || t == T_I2S_ASYNC; }
static inline bool transportSpi(uint8_t t) { return t == T_SPI || t == T_SPI_ASYNC; }
// V64ai: a fast transport follows the wiring: SPI on the SPI header, I2S on the I2S pins (the same kind, async or not).
static inline uint8_t transportForFamily(uint8_t t) {
  if (fast_family == FAM_I2S && transportSpi(t)) return (uint8_t)(t + 2);
  if (fast_family == FAM_SPI && transportI2s(t)) return (uint8_t)(t - 2);
  return t;
}
// V64ai: /oled2.cfg (version 15) keeps the transport as the owner's choice, not as a wiring: bit 7 = force I2C,
// bit 6 = async, bits 0..5 = 0. Loading turns it back into SPI or I2S for this board's family; on the default I2C pins
// the session runs I2C but the saved choice stays, so the fast transport comes back with the SPI or I2S wiring.
static const uint8_t TB_FORCE_I2C = 0x80, TB_ASYNC = 0x40;
static inline uint8_t transportToBits(uint8_t t) { return t == T_I2C ? TB_FORCE_I2C : (transportAsync(t) ? TB_ASYNC : 0); }
static inline uint8_t transportFromBits(uint8_t b) {
  if (b & TB_FORCE_I2C) return T_I2C;
  const bool a = (b & TB_ASYNC) != 0;
  return fast_family == FAM_I2S ? (a ? T_I2S_ASYNC : T_I2S) : (a ? T_SPI_ASYNC : T_SPI);
}
// V63eh: slower choices, 400 kHz default (the owner found 2 MHz too fast). A data byte + ACK is 28 phases (one per
// SPI clock in dual mode), so the I2C bit rate is about clock * 9 / 28: 400 kHz -> ~129 kHz, 1.25 MHz -> ~400 kHz.
// V63ff: every clock the ESP8266's SPI can make exactly, 80 MHz / n: the owner asked for all of them (80/2..80/5 and
// up). Index = Settings::spi_clock (settings version 8; version 3..7 files used the 8-entry V63eh list, see OLD_CLOCK).
static const uint8_t SPI_CLOCK_COUNT = 29;
static const uint8_t SPI_DIVS[SPI_CLOCK_COUNT] PROGMEM = {   // V63fh: flash (was 29 B of DRAM)
                                                 200, 160, 100, 80, 64, 50, 40, 32, 25, 20, 19, 18, 17, 16, 15, 14, 13, 12, 11,
                                                  10, 9, 8, 7, 6, 5, 4, 3, 2, 1};
static const uint32_t SPI_CLOCKS[SPI_CLOCK_COUNT] PROGMEM = {   // V63fh: flash; the firmware divides instead (spiClockHz)
  80000000UL / 200, 80000000UL / 160, 80000000UL / 100, 80000000UL / 80, 80000000UL / 64, 80000000UL / 50, 80000000UL / 40,
  80000000UL / 32, 80000000UL / 25, 80000000UL / 20, 80000000UL / 19, 80000000UL / 18, 80000000UL / 17, 80000000UL / 16,
  80000000UL / 15, 80000000UL / 14, 80000000UL / 13, 80000000UL / 12, 80000000UL / 11, 80000000UL / 10, 80000000UL / 9,
  80000000UL / 8, 80000000UL / 7, 80000000UL / 6, 80000000UL / 5, 80000000UL / 4, 80000000UL / 3, 80000000UL / 2, 80000000UL};
static const uint8_t SPI_CLOCK_DEFAULT = 21;             // V63fg: 10 MHz (80/8): the owner's panel received up to 11.43 MHz
static const uint8_t OLD_CLOCK[8] = {0, 2, 3, 4, 6, 9, 19, 24};   // V63eh index -> this list (same frequencies)
static inline uint8_t spiClockDiv(uint8_t i) { return OLED2_RB(&SPI_DIVS[i < SPI_CLOCK_COUNT ? i : SPI_CLOCK_COUNT - 1]); }
static inline uint32_t spiClockHz(uint8_t i) { return 80000000UL / spiClockDiv(i); }
static inline uint32_t spiI2cRate(uint32_t clock) { return (uint32_t)((uint64_t)clock * 9U / 28U); }
static const uint8_t VCOMH_CODES[4] = {0x00, 0x20, 0x30, 0x40};
// V63ew write modes (Settings::write_rev keeps its V63et encoding: 1 was "Reversed"):
// pages forward = page by page 0..7; pages reversed = page by page 7..0.
// V63fw: every write is page by page; 0 ("native", one transaction) is only read from old files and becomes forward.
enum WriteMode : uint8_t { WM_OLD_NATIVE = 0, WM_PAGES_REV = 1, WM_PAGES_FWD = 2 };
struct Settings {
  uint8_t demo, bits, contrast[MAX_PLANES], transport, spi_clock, sda_swap, double_buf;
  uint16_t plane_t10;                                    // V63ei: minimum plane time in 10 us units, 0 = free (was plane_us)
  uint8_t mux_sync, precharge1, precharge2, osc, divider, vcomh;
  // V63ed: mux_sync 0 off, 1 rewrite A8 3F before each plane, 2 pulse: A8 (mux_low - 1), wait mux_hold_us, then A8 3F.
  // V63ek: 3 park: A8 3F + plane, then A8 (mux_low - 1) right after it; the next plane waits mux_hold_us from the park.
  uint8_t mux_low;                                       // rows during the pulse: 1..64 (A8 0..63; V63ex: unlocked, was 2..16)
  // V63en: 1 = COM scan reversed (C8h) with the planes mirrored vertically, so pixels stay put but the beam runs the
  // other way. The owner saw the library's scan (C0h) run bottom-to-top with the low-mux rows at the bottom; with
  // C8h it runs top-to-bottom and ends at those rows. Uses the former padding byte: sizeof(Settings) is unchanged.
  uint8_t scan_flip;
  uint16_t mux_hold_us;
  // V63et: write order (0 = the panel's own: RAM page 0 first, 1 = reversed: page 7 first, sent page by page; the
  // SSD1306 has no decrementing page mode) and, for Park+write, the page count after which the panel is released
  // (0..8, 8 = after the whole plane). Appended: /oled2.cfg version 6 (older files are 22 bytes).
  uint8_t write_rev, release_page;                       // V63ew: write_rev is the write mode, WM_* (0..2)
  // V63ex: Set Display Offset (D3h, 0..63) and the base Display Start Line (40h..7Fh, 0..63), sent with the setup;
  // the C8h low-mux start line is taken relative to start_line. /oled2.cfg version 7 (26 B).
  uint8_t disp_offset, start_line;
  // V63fi: Show plane as a full byte (bit k = plane k shown), saved and used in gameplay too. Only the bits below the
  // bit depth apply (showMaskFor); the row changes only those, so a deeper bit depth gets its old planes back.
  // /oled2.cfg version 9 (28 B; the spare byte keeps the size even).
  // V63fl: i2c_clock (I2C_CLOCKS index) took the spare byte: /oled2.cfg version 10, same 28 B.
  uint8_t show_mask, i2c_clock;
  // V63gs: Mux high = the rows a plane is shown on (A8 mux_high-1 where 64 / A8 3F was fixed), 16..64, 64 default.
  // Below 64 the planes skip the 64 - N rows where Mux low parks (with the owner's setup: the HUD rows); see
  // planeOffset / planeStartLine. /oled2.cfg version 11 (30 B; the spare byte keeps the size even).
  // V63hv: one Mux high per plane (the owner: plane 0 on all 64 rows with the HUD, planes 1..3 on the 48 game rows).
  // /oled2.cfg version 12 (32 B; a version 11 file gives every plane its one Mux high).
  uint8_t mux_high[MAX_PLANES];
  // V63hv: per-plane nudges on top of the worked-out offset and start line (planeOffset / planeStartLine), 0..63 taken
  // mod 64 and shown -32..+31; 0 = as worked out. Set on each plane's page (Plane k rows). /oled2.cfg version 13 (40 B;
  // older files get 0).
  uint8_t offset_adj[MAX_PLANES], start_adj[MAX_PLANES];
  // V63hv: per-plane Plane time in 10 us units like plane_t10 (0 = free), or PT_SAME = follow Plane time. Set on each
  // plane's page (Time). /oled2.cfg version 14 (48 B; older files get "same").
  uint16_t plane_t10k[MAX_PLANES];
};
static_assert(sizeof(Settings) == 48, "Settings layout is saved in /oled2.cfg");
// V63fl: I2C transport speeds (LovyanGFX's I2C on the ESP8266), 400 kHz default as before.
// V64ai: one speed for every transport to an I2C OLED (SDA/SCL only), in SCL units: the I2C transport runs at it,
// the SPI transports pick the nearest 80 MHz / n SPI clock (spiClockIndexFor) and the I2S transports the nearest
// 5 MHz / n (i2sSclHzFor). Each transport has a top (i2cClockTop): the row stops there and a transport change lowers
// the speed to it. 1.25 MHz is the I2S top (5 MHz / 4); 2 MHz stays the I2C transport's top (the old list's end);
// 3.2 MHz is the SPI top = a 10 MHz SPI clock, the owner's safe ceiling (their panel froze above 11.25 MHz SPI).
static const uint8_t I2C_CLOCK_COUNT = 16, I2C_CLOCK_DEFAULT = 3;
static const uint8_t I2C_CLOCK_1250 = 10, I2C_CLOCK_2000 = 12, I2C_CLOCK_3200 = 15;   // V64ai: the I2S, I2C and SPI tops
static const uint16_t I2C_CLOCKS_KHZ[I2C_CLOCK_COUNT] PROGMEM = {100, 200, 300, 400, 500, 600, 700, 800, 1000, 1200, 1250, 1500,
                                                                 2000, 2500, 3000, 3200};
static const uint8_t SPI_CLOCK_SAFE_MAX = 21;            // V64ai: 80 MHz / 8 = 10 MHz, the fastest SPI clock the speed row picks
static inline uint32_t i2cClockHz(uint8_t i) {
  const uint8_t* p = (const uint8_t*)&I2C_CLOCKS_KHZ[i < I2C_CLOCK_COUNT ? i : I2C_CLOCK_DEFAULT];   // two byte reads (no pgm_read_word)
  return (uint32_t)(OLED2_RB(p) | (OLED2_RB(p + 1) << 8)) * 1000UL;
}
// V64ai: the SPI clock (index into SPI_DIVS, at most 10 MHz) whose I2C bit rate (spiI2cRate) is nearest an SCL speed.
static uint8_t spiClockIndexFor(uint32_t sclHz) {
  uint8_t best = 0; uint32_t bestErr = 0xFFFFFFFFUL;
  for (uint8_t i = 0; i <= SPI_CLOCK_SAFE_MAX; ++i) {
    const uint32_t r = spiI2cRate(spiClockHz(i)), e = r > sclHz ? r - sclHz : sclHz - r;
    if (e < bestErr) { bestErr = e; best = i; }
  }
  return best;
}
// V64ai: the SCL the I2S transports reach for a wanted speed: 5 MHz / (d1 * d2), d1, d2 = 1..63, d1 * d2 >= 4
// (oled_2bit_i2s.h dividersFor makes the same choice; the host test checks they agree).
static uint32_t i2sSclHzFor(uint32_t wantHz) {
  uint32_t best = 0, bestErr = 0xFFFFFFFFUL;
  for (uint32_t p = 4; p <= 63U * 63U; ++p) {
    bool ok = false; for (uint32_t i = 1; i <= 63U && !ok; ++i) ok = p % i == 0 && p / i <= 63U;
    if (!ok) continue;
    const uint32_t hz = 5000000UL / p, e = hz > wantHz ? hz - wantHz : wantHz - hz;
    if (e < bestErr) { bestErr = e; best = hz; }
    if (hz < wantHz) break;                             // products only get slower from here
  }
  return best;
}
// V64ai: the fastest I2C speed row entry a transport can carry.
static inline uint8_t i2cClockTop(uint8_t transport) {
  transport = transportForFamily(transport);
  return transportI2s(transport) ? I2C_CLOCK_1250 : transportSpi(transport) ? I2C_CLOCK_3200 : I2C_CLOCK_2000;
}
// V64ai: the SCL a transport really runs at for the I2C speed row's value.
static inline uint32_t transportSclHz(uint8_t transport, uint8_t i2cClock) {
  transport = transportForFamily(transport);
  const uint32_t want = i2cClockHz(i2cClock);
  if (transportSpi(transport)) return spiI2cRate(spiClockHz(spiClockIndexFor(want)));
  if (transportI2s(transport)) return i2sSclHzFor(want);
  return want;
}
static const uint8_t SETTINGS_V13_SIZE = 40;             // V63hv: version 13 files (no per-plane time: same)
static const uint8_t SETTINGS_V12_SIZE = 32;             // V63hv: version 12 files (Mux high per plane, no nudges)
static const uint8_t SETTINGS_V11_SIZE = 30;             // V63hv: version 11 files (one Mux high for every plane)
static const uint8_t SETTINGS_V10_SIZE = 28;             // V63gs: version 9..10 files (no Mux high: 64)
static const uint8_t SETTINGS_V8_SIZE = 26;              // V63fi: version 7..8 files
static const uint8_t SETTINGS_V6_SIZE = 24;              // V63ex: version 6 files
static const uint8_t SETTINGS_V5_SIZE = 22;              // V63et: version 2..5 files
// V63es: PARKW "Park+write": the plane is written while the panel is parked, then contrast + full mux in one go,
// at least one whole scan shown, park again; each scan shows exactly one plane at its own brightness (no bleed).
enum MuxMode : uint8_t { MUX_OFF = 0, MUX_REWRITE, MUX_PULSE, MUX_PARK, MUX_PARKW };   // V63ek: PARK, V63es: PARKW
// V63ek: mux hold up to 20 ms (in Park mode it may need to cover the rest of a frame, ~11.5 ms at 87 Hz):
// 50 us steps to 2 ms, then 500 us; 0 <-> 20 ms wrap.
static const uint16_t MUX_HOLD_MAX = 20000;
// V63gs: Mux high range. 16 is the SSD1306's smallest valid mux ratio (A8 0F); Mux low stays 1..64 for experiments
// but is kept at or below Mux high.
static const uint8_t MUX_HIGH_MIN = 16, MUX_HIGH_MAX = 64;
static inline bool muxLowUsed(const struct Settings& s);
static inline uint16_t muxHoldStep(uint16_t v, int dir) {
  if (dir > 0) {
    if (v >= MUX_HOLD_MAX) return 0;
    const uint16_t st = v < 2000U ? 50U : 500U;
    const uint32_t n = ((uint32_t)v / st + 1U) * st;
    return (uint16_t)(n > MUX_HOLD_MAX ? MUX_HOLD_MAX : n);
  }
  if (dir < 0) {
    if (!v) return MUX_HOLD_MAX;
    const uint16_t st = v <= 2000U ? 50U : 500U;
    return (uint16_t)(v % st ? v - v % st : v - st);
  }
  return v;
}
static Settings settingsDefault() {
  // V63fk: the owner's tuned setup as the default (a better first impression): 2 bits, 10 ms planes (100 planes/s)
  // against a ~105 Hz panel (osc 15, divider 1), the HUD rows as the park area (mux 16, display offset 16, start line
  // 48: the 16 parked rows are the HUD, which is the same in every plane), page writes from the bottom (SH1106-friendly)
  // released at page 4, precharge 2/3, VCOMH 00, beam up (C0h), the Plane bars demo.
  Settings s;
  s.demo = D_PLANE_BARS; s.bits = 2;
  s.contrast[0] = 255; s.contrast[1] = 128; s.contrast[2] = 64; s.contrast[3] = 32;
  s.transport = T_I2C; s.spi_clock = spiClockIndexFor(400000UL); s.sda_swap = 0; s.double_buf = 0; s.plane_t10 = 1000;   // V64ai: spi_clock follows the I2C speed
  s.mux_sync = MUX_PARK; s.precharge1 = 2; s.precharge2 = 3; s.osc = 15; s.divider = 1; s.vcomh = 0;
  s.mux_low = 16; s.mux_hold_us = 400; s.scan_flip = 0;
  s.write_rev = WM_PAGES_FWD; s.release_page = 4;       // "Bottom pages" with the beam up
  s.disp_offset = 16; s.start_line = 48;
  s.show_mask = 0xFF; s.i2c_clock = I2C_CLOCK_DEFAULT;  // V63fi: every plane shown; V63fl: I2C 400 kHz
  for (unsigned k = 0; k < MAX_PLANES; ++k) { s.mux_high[k] = MUX_HIGH_MAX; s.offset_adj[k] = 0; s.start_adj[k] = 0; s.plane_t10k[k] = 0xFFFF; }   // V63gs: the full 64 rows; V63hv: no nudge; V63hv: same time
  return s;
}
// V63eg: "SPI Lines" setting -> which pair bit drives SDA. Normal (0) = low bit on MOSI/SDA, as measured on the ESP8266.
static inline uint8_t sdaHighBitFor(const Settings& s) { return s.sda_swap ? 1 : 0; }
// V63ei: plane time up to 500 ms (slow frame rates, e.g. to watch a plane lock with a low mux). Steps get coarser
// with the value: 0.25 ms below 20 ms, 1 ms below 100 ms, 5 ms above; free <-> 500 ms wrap.
static const uint16_t PLANE_T10_MAX = 50000;            // 500 ms
static inline uint32_t planeUs(const Settings& s) { return (uint32_t)s.plane_t10 * 10UL; }
static inline uint16_t planeTimeStep(uint16_t t10, int dir) {
  if (dir > 0) {
    if (t10 >= PLANE_T10_MAX) return 0;
    const uint16_t st = t10 < 2000U ? 25U : (t10 < 10000U ? 100U : 500U);
    const uint32_t v = ((uint32_t)t10 / st + 1U) * st;   // up to the next step mark
    return (uint16_t)(v > PLANE_T10_MAX ? PLANE_T10_MAX : v);
  }
  if (dir < 0) {
    if (!t10) return PLANE_T10_MAX;
    const uint16_t st = t10 <= 2000U ? 25U : (t10 <= 10000U ? 100U : 500U);
    return (uint16_t)(t10 % st ? t10 - t10 % st : t10 - st);
  }
  return t10;
}
// V63hv: each plane's own Plane time. PT_SAME (the default) follows Plane time; any other value is the plane's own
// (0 = free). "Own" = some plane in use has its own.
static const uint16_t PT_SAME = 0xFFFF;
static inline uint16_t planeT10Of(const Settings& s, unsigned k) {
  const uint16_t t = s.plane_t10k[k < MAX_PLANES ? k : 0];
  return t <= PLANE_T10_MAX ? t : s.plane_t10;
}
static inline uint32_t planeUsOf(const Settings& s, unsigned k) { return (uint32_t)planeT10Of(s, k) * 10UL; }
static inline bool planeTimeOwn(const Settings& s) {
  for (unsigned k = 0; k < s.bits && k < MAX_PLANES; ++k) if (s.plane_t10k[k] != PT_SAME) return true;
  return false;
}
// The page's Time row: from "same" a step starts from Plane time; free (down) and 500 ms (up) go back to "same".
static inline uint16_t planeTimeStepOf(uint16_t t10k, uint16_t t10, int dir) {
  if (t10k == PT_SAME) return planeTimeStep(t10, dir);
  if ((dir < 0 && !t10k) || (dir > 0 && t10k >= PLANE_T10_MAX)) return PT_SAME;
  return planeTimeStep(t10k, dir);
}
// V63hv: Mux high per plane. "Cut" = some plane in use (below the bit depth) has fewer than 64 rows; "mixed" = the
// planes in use differ, so each plane sends its own mux, offset and start line even with Mux sync Off.
static inline uint8_t muxHighOf(const Settings& s, unsigned k) {
  const uint8_t h = s.mux_high[k < MAX_PLANES ? k : 0];
  return h >= MUX_HIGH_MIN && h <= MUX_HIGH_MAX ? h : MUX_HIGH_MAX;
}
static inline bool muxHighCut(const Settings& s) {
  for (unsigned k = 0; k < s.bits && k < MAX_PLANES; ++k) if (muxHighOf(s, k) < MUX_HIGH_MAX) return true;
  return false;
}
static inline bool muxHighMixed(const Settings& s) {
  for (unsigned k = 1; k < s.bits && k < MAX_PLANES; ++k) if (muxHighOf(s, k) != muxHighOf(s, 0)) return true;
  return false;
}
static inline uint8_t muxHighMax(const Settings& s) {    // the slowest frame (timing waits)
  uint8_t m = muxHighOf(s, 0);
  for (unsigned k = 1; k < s.bits && k < MAX_PLANES; ++k) if (muxHighOf(s, k) > m) m = muxHighOf(s, k);
  return m;
}
static inline uint8_t muxHighMin(const Settings& s) {
  uint8_t m = muxHighOf(s, 0);
  for (unsigned k = 1; k < s.bits && k < MAX_PLANES; ++k) if (muxHighOf(s, k) < m) m = muxHighOf(s, k);
  return m;
}
// V63hv: the per-plane nudges. offsetAdjUsed / startAdjUsed: some plane in use has one. planeOffsetMoved: some plane's
// offset differs from the base Disp offset (Mux high below 64 or an offset nudge), so a low-mux phase sends D3 D back.
// planeMapMoved: some plane's offset or start line differs from the full scan's. planeMapPerPlane: the planes' mappings
// differ from each other, so each plane sends its own A8 / D3 / start line, also with Mux sync Off.
static inline int8_t adjSigned(uint8_t a) { return (int8_t)((a & 63U) >= 32U ? (int)(a & 63U) - 64 : (int)(a & 63U)); }
static inline bool offsetAdjUsed(const Settings& s) {
  for (unsigned k = 0; k < s.bits && k < MAX_PLANES; ++k) if (s.offset_adj[k] & 63U) return true;
  return false;
}
static inline bool startAdjUsed(const Settings& s) {
  for (unsigned k = 0; k < s.bits && k < MAX_PLANES; ++k) if (s.start_adj[k] & 63U) return true;
  return false;
}
static inline bool planeOffsetMoved(const Settings& s) { return muxHighCut(s) || offsetAdjUsed(s); }
static inline bool planeMapMoved(const Settings& s) { return planeOffsetMoved(s) || startAdjUsed(s); }
static inline bool planeMapPerPlane(const Settings& s) {
  if (muxHighMixed(s)) return true;
  for (unsigned k = 1; k < s.bits && k < MAX_PLANES; ++k)
    if (((s.offset_adj[k] ^ s.offset_adj[0]) & 63U) || ((s.start_adj[k] ^ s.start_adj[0]) & 63U)) return true;
  return false;
}
static inline bool muxLowUsed(const Settings& s) { return s.mux_sync == MUX_PULSE || s.mux_sync == MUX_PARK || s.mux_sync == MUX_PARKW; }
// lowRestoreNeeded: see planeOffset (V63gs).
static inline bool lowRestoreNeeded(const Settings& s) { return muxLowUsed(s) && (s.scan_flip || planeMapMoved(s)); }   // V63hv: or a nudge
static inline bool lowMapWithPark(const Settings& s) { return muxLowUsed(s) && !s.scan_flip && planeMapMoved(s); }
// V63ep: the low-mux transaction (pulse or park). With the C8h scan, MUX N shows RAM rows N-1..0 on COM0..N-1,
// which (planes mirrored) is the top of the picture: the owner saw the HUD ghosted into the bottom 16 rows at
// Mux low 16. A display start line of 64 - N makes those COMs show RAM rows 63..64-N, the same rows they show at
// full mux, so the parked rows keep their own content. The head restores the base start line (buildHead startLineCmd).
// V63ex: all relative to the base start line (Start line row): low = base + 64 - N.
// With the library's C0h scan the low-mux rows already match (COM k shows RAM row k): no start line is sent.
// V63eq: the start line is no longer in this transaction (see startLineWaitUs).
// V63gs: with Beam Up (C0h) and Mux high below 64 the park's own mapping (D3 D, start line S) goes in the same
// transaction: with C0h a COM's RAM row does not depend on the mux ratio, so changing the mapping before the mux
// applies (at the frame's end) moves nothing on the glass, and no frame wait (or long Mux hold) is needed. Up to 5 B.
static inline uint8_t baseStartLine(const Settings& s) { return (uint8_t)(0x40 | (s.start_line & 63U)); }   // V63ex
static unsigned lowMuxCommands(const Settings& s, uint8_t* out) {
  out[0] = 0xA8; out[1] = (uint8_t)(s.mux_low - 1);
  if (!lowMapWithPark(s)) return 2;
  out[2] = 0xD3; out[3] = (uint8_t)(s.disp_offset & 63U); out[4] = baseStartLine(s);
  return 5;
}
// V63gs: the low-mux start line. C8h: base + 64 - N as before (V63ep); C0h: the base itself (only sent with Mux high
// below 64, when the plane's start line differs from the base).
static inline uint8_t lowStartLine(const Settings& s) {
  return (uint8_t)(0x40 | ((s.start_line + (s.scan_flip ? 64U - s.mux_low : 0U)) & 63U));
}
// V63gs Mux high H. The full scan of 64 rows (Disp offset D, Start line S) is the reference: every COM shows the RAM
// row it shows there. A mux of N lights the COMs c with (c + D) & 63 < N; Mux low parks on the first Mux low of those
// (with the owner's setup, Beam Up, offset 16, start 48: the 16 HUD rows). A plane at Mux high H < 64 is shown with
// offset D + H (= D - (64 - H)) and, Beam Up (C0h), start line S + 64 - H (Beam Down, C8h: S), so it lights the other
// H COMs ((c + D) & 63 >= 64 - H), each showing its full-scan RAM row: with Mux low = 64 - H the planes and the park
// light every row once. Row model (datasheet: D3 D moves COM D to COM 0; ROW r = RAM r + S):
//   C0h: COM c <- ROW (c + D) & 63.  C8h: COM c <- ROW N-1-((c + D) & 63).  Checked in tests/cpp/oled2_stream_test.cpp.
// At H = 64 every value below equals the base one, so nothing changes for saved setups.
static inline uint8_t muxHighCmd(const Settings& s, unsigned k) { return (uint8_t)(muxHighOf(s, k) - 1U); }
// V63hv: plus the plane's own nudges (offset_adj, start_adj), which move it off the full-scan rows on purpose.
static inline uint8_t planeOffset(const Settings& s, unsigned k) {
  const unsigned q = k < MAX_PLANES ? k : 0;
  return (uint8_t)((s.disp_offset + muxHighOf(s, q) + s.offset_adj[q]) & 63U);
}
static inline uint8_t planeStartLine(const Settings& s, unsigned k) {
  const unsigned q = k < MAX_PLANES ? k : 0;
  return (uint8_t)(0x40 | ((s.start_line + (s.scan_flip ? 0U : 64U - muxHighOf(s, q)) + s.start_adj[q]) & 63U));
}
// V63gs: a low-mux phase needs its own row mapping (start line, and the base offset under Mux high): C8h (V63ep) or Mux
// high below 64. With C8h it goes out one frame after the low mux (V63eq: startLineWaitUs, the mid transaction), with
// C0h inside the low-mux transaction (lowMuxCommands); the plane's mapping comes back with the plane.
static inline bool lowRestoreNeeded(const Settings& s);
// C8h low phase (the delayed transaction): [D3 D] (Mux high < 64) + the low start line. Up to 3 bytes.
static unsigned lowRestoreCommands(const Settings& s, uint8_t* out) {
  unsigned n = 0;
  if (planeOffsetMoved(s)) { out[n++] = 0xD3; out[n++] = (uint8_t)(s.disp_offset & 63U); }   // V63hv: or an offset nudge
  out[n++] = lowStartLine(s);
  return n;
}
// Plane k's phase: A8 (H-1), and after a low-mux phase that changed the mapping or when the planes' Mux high differ
// (V63hv), [D3 D+H] (some plane below 64) + the plane's start line. Empty with Mux sync Off and one Mux high for all
// (the setup already holds them). Up to 5 bytes.
// V63hv: "differ" includes the per-plane nudges (planeMapPerPlane), and D3 goes whenever some plane's offset moved.
static unsigned planeMuxCommands(const Settings& s, unsigned k, uint8_t* out) {
  const bool mixed = planeMapPerPlane(s);
  if (s.mux_sync == MUX_OFF && !mixed) return 0;
  unsigned n = 0;
  out[n++] = 0xA8; out[n++] = muxHighCmd(s, k);
  if (lowRestoreNeeded(s) || mixed) {
    if (planeOffsetMoved(s)) { out[n++] = 0xD3; out[n++] = planeOffset(s, k); }
    out[n++] = planeStartLine(s, k);
  }
  return n;
}
static unsigned refreshEstimateHz(const Settings& s);
// V63eq: a start-line change shows at once; a smaller mux ratio only when the scan reaches its end. So the C8h start
// line goes out one (estimated) frame after the low mux, once the beam has wrapped into the parked rows. The frame
// estimate is rough (the datasheet's 370 kHz at oscillator 8, +-10 %), so: x1.25, doubled below oscillator 8, plus
// 200 us. 0 = do not send it: the Mux hold is too short for the beam to wrap (the parked rows then show the HUD
// ghost again, but nothing shakes). Rows the start line affects: lowMuxCommands' note above.
static uint32_t startLineDelayUs(const Settings& s) {    // the wait itself, whatever the hold
  const unsigned hz = refreshEstimateHz(s);
  uint32_t w = (uint32_t)(1250000UL / (hz ? hz : 1U)) + 200U;
  if (s.osc < 8) w *= 2U;
  return w;
}
// V63eu: the release slot in effect: the unpark (contrast + full mux) goes before write slot r (pages already
// written); 8 = after the whole plane (Park+write only). Park unparks right before the write by default (0, "start",
// as before V63et) and parks right after it, so "end" would never show the plane: Park takes 0..7, 8 reads as 0.
static inline uint8_t releasePage(const Settings& s) {
  if (s.mux_sync == MUX_PARK) return s.release_page >= 8 ? 0 : s.release_page;
  return s.release_page > 8 ? 8 : s.release_page;
}
// V63es Park+write: the gap from the park request to the next flush: the beam must have finished its frame (park
// takes effect at its end) before the write starts; Mux hold can only make it longer.
static uint32_t parkwGapUs(const Settings& s) {
  const uint32_t w = startLineDelayUs(s);
  return w > s.mux_hold_us ? w : (uint32_t)s.mux_hold_us;
}
// V63es Park+write: how long a plane stays unparked before the park request. A smaller mux applies at once while
// the beam is above row N (it would cut the frame) and at the frame's end once past it, so the request waits until
// the beam is past row N + 2: every plane then shows whole scans. Plane time, if longer, sets it.
static uint32_t parkwShowUs(const Settings& s, unsigned k) {   // V63hv: plane k's (its own Plane time)
  const unsigned hz = refreshEstimateHz(s);
  uint32_t f = (uint32_t)(1250000UL / (hz ? hz : 1U));   // a frame, x1.25
  if (s.osc < 8) f *= 2U;
  const uint32_t pastN = f * (uint32_t)(s.mux_low + 2U) / muxHighMax(s) + 300U;   // V63gs: a frame is Mux high rows (V63hv: the tallest)
  const uint32_t pt = planeUsOf(s, k);
  return pt > pastN ? pt : pastN;
}
static uint32_t parkwShowUs(const Settings& s) { return parkwShowUs(s, 0); }
static uint32_t startLineWaitUs(const Settings& s) {
  if (!s.scan_flip || !muxLowUsed(s)) return 0;          // V63gs: C0h sends its park mapping with the park itself
  if (s.mux_sync == MUX_PARKW) return parkwGapUs(s);      // V63es: always long enough (see parkwGapUs)
  const uint32_t w = startLineDelayUs(s);
  return w < s.mux_hold_us ? w : 0U;
}
static void settingsClamp(Settings& s) {
  const Settings d = settingsDefault();
  if (s.i2c_clock >= I2C_CLOCK_COUNT) s.i2c_clock = d.i2c_clock;   // V63fl (every show_mask byte is valid)
  if (s.demo >= D_COUNT) s.demo = d.demo;
  if (s.bits < 1 || s.bits > MAX_PLANES) s.bits = d.bits;
  if (s.transport >= T_COUNT) s.transport = d.transport;
  if (s.transport < T_COUNT && s.i2c_clock > i2cClockTop(s.transport)) s.i2c_clock = i2cClockTop(s.transport);   // V64ai
  s.spi_clock = spiClockIndexFor(i2cClockHz(s.i2c_clock));   // V64ai: derived from the I2C speed row, not set on its own
  s.sda_swap &= 1; s.double_buf &= 1; s.scan_flip &= 1; s.vcomh &= 3; s.osc &= 15;
  if (s.mux_sync > MUX_PARKW) s.mux_sync = d.mux_sync;
  for (unsigned k = 0; k < MAX_PLANES; ++k)             // V63gs; V63hv: per plane
    if (s.mux_high[k] < MUX_HIGH_MIN || s.mux_high[k] > MUX_HIGH_MAX) s.mux_high[k] = MUX_HIGH_MAX;
  for (unsigned k = 0; k < MAX_PLANES; ++k) { s.offset_adj[k] &= 63U; s.start_adj[k] &= 63U; }   // V63hv
  if (s.mux_low < 1 || s.mux_low > 64) s.mux_low = d.mux_low;   // V63ex: 1..64 (V63hv: no longer capped at Mux high)
  s.disp_offset &= 63; s.start_line &= 63;
  if (s.mux_hold_us > MUX_HOLD_MAX) s.mux_hold_us = d.mux_hold_us;
  if (s.plane_t10 > PLANE_T10_MAX) s.plane_t10 = PLANE_T10_MAX;
  for (unsigned k = 0; k < MAX_PLANES; ++k) if (s.plane_t10k[k] > PLANE_T10_MAX) s.plane_t10k[k] = PT_SAME;   // V63hv
  if (s.precharge1 < 1 || s.precharge1 > 15) s.precharge1 = d.precharge1;
  if (s.precharge2 < 1 || s.precharge2 > 15) s.precharge2 = d.precharge2;
  if (s.divider < 1 || s.divider > 16) s.divider = d.divider;
  if (s.write_rev != WM_PAGES_REV) s.write_rev = WM_PAGES_FWD;   // V63fw: native and junk -> forward pages
  if (s.release_page > 8) s.release_page = d.release_page;   // V63et
}
// Panel setup commands for these settings (display clock, pre-charge, VCOMH). Returns the count.
static unsigned setupCommands(const Settings& s, uint8_t* out) {
  out[0] = 0xD5; out[1] = (uint8_t)((s.osc << 4) | (s.divider - 1));
  out[2] = 0xD9; out[3] = (uint8_t)((s.precharge2 << 4) | s.precharge1);
  out[4] = 0xDB; out[5] = VCOMH_CODES[s.vcomh & 3];
  out[6] = s.scan_flip ? 0xC8 : 0xC0;                    // V63en: COM scan direction (the library's init uses C0h)
  out[7] = 0xD3; out[8] = planeOffset(s, 0);             // V63ex: display offset (V63gs: for Mux high, = the base at 64)
  out[9] = planeStartLine(s, 0);                         // V63ex: display start line (V63gs: idem; V63hv: plane 0's)
  if (muxHighOf(s, 0) >= MUX_HIGH_MAX) return 10;
  out[10] = 0xA8; out[11] = muxHighCmd(s, 0);            // V63gs: the clean list set 64 rows
  return 12;
}
// V63el: what a grey session sends before its first plane: the clean-state list (fade/zoom/scroll off, 64 MUX, no
// offset, start line 0, A4/A6, timing defaults, display ON), then this session's D5/D9/DB. Returns the count
// (SSD1306_CLEAN_LEN + 10); out must hold SESSION_CMDS_MAX.
static const unsigned SESSION_CMDS_MAX = SSD1306_CLEAN_LEN + 12;
// V63fz: SSD1306 command length (opcode + parameters), so a long command list can be cut between commands.
// (if-chain, not a switch: a switch of constants becomes a lookup table in DRAM on the ESP8266)
static unsigned ssd1306CommandLen(uint8_t op) {
  if (op == 0x26 || op == 0x27) return 7;               // horizontal scroll setup
  if (op == 0x29 || op == 0x2A) return 6;               // vertical + horizontal scroll setup
  if (op == 0x21 || op == 0x22 || op == 0xA3) return 3; // column / page address, vertical scroll area
  if (op == 0x20 || op == 0x23 || op == 0x81 || op == 0x8D || op == 0xA8 || op == 0xD3 || op == 0xD5 || op == 0xD6 ||
      op == 0xD9 || op == 0xDA || op == 0xDB) return 2;
  return 1;
}
// V63fz: how many command bytes from cmds[i] go into the next setup transaction (whole commands, <= SETUP_CHUNK_CMDS).
static unsigned setupChunkLen(const uint8_t* cmds, unsigned n, unsigned i) {
  unsigned m = 0;
  while (i + m < n) {
    const unsigned l = ssd1306CommandLen(cmds[i + m]);
    if (m && m + l > SETUP_CHUNK_CMDS) break;
    m += l;
  }
  return i + m > n ? n - i : m;
}
static unsigned sessionCommands(const Settings& s, uint8_t* out) {
  for (unsigned i = 0; i < SSD1306_CLEAN_LEN; ++i) out[i] = OLED2_RB(SSD1306_CLEAN_CMDS + i);
  return SSD1306_CLEAN_LEN + setupCommands(s, out + SSD1306_CLEAN_LEN);
}
// Panel refresh estimate: Fosc / (divider x (P1 + P2 + 50) x Mux high rows), with the datasheet's typical Fosc of about
// 370 kHz at the default oscillator setting 8 (other settings: the same formula, so only a rough guide).
// V63gs: Mux high rows (was 64): 48 rows scan 4/3 as often. V63hv: per plane; without rows, the tallest plane's
// (the slowest frame, which the timing waits must cover).
static unsigned refreshEstimateHz(const Settings& s, unsigned rows) {
  if (rows < 1 || rows > 64) rows = 64;
  return (unsigned)(370000UL / ((unsigned long)s.divider * (s.precharge1 + s.precharge2 + 50U) * rows));
}
static unsigned refreshEstimateHz(const Settings& s) { return refreshEstimateHz(s, muxHighMax(s)); }

// V63er: tuning-demo "Show plane" mask (bit k = plane k shown, 1..15). Not part of Settings and never saved: it
// starts at 15 (all) with every demo and outside the demo it stays 15.
// V63ev: the mask as it applies at this bit depth: 1 .. 2^bits - 1 (planes beyond the depth dropped; none left = all).
static inline uint8_t showMaskFor(uint8_t m, uint8_t bits) {
  const uint8_t all = (uint8_t)((1U << bits) - 1U);
  m &= all;
  return m ? m : all;
}

}  // namespace oled2
