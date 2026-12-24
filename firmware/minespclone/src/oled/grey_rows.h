#pragma once
// Settings rows and row text (split from oled_2bit_core.h, Refactor v2 Phase 4).
// Not a stand-alone header: include oled_2bit_core.h, which pulls the pieces in this order (code order is unchanged).
namespace oled2 {
// HUD rows. Plane brightness rows exist only for planes in use; SPI rows say n/a on the I2C transport.
enum Row : uint8_t { R_DEMO = 0, R_BITS, R_PLANE0, R_PLANE1, R_PLANE2, R_PLANE3, R_SHOW, R_TRANSPORT, R_I2C_CLOCK, R_SPI_CLOCK, R_LINES,
                     R_BUFFER, R_PLANE_TIME, R_MUX, R_PSUB0, R_PSUB1, R_PSUB2, R_PSUB3, R_MUX_LOW, R_MUX_HOLD, R_PRE1,
                     R_PRE2, R_OSC, R_DIVIDER, R_VCOMH,
                     R_SCAN, R_OFFSET, R_START, R_WORDER, R_RELEASE, R_RESET,
                     R_PAGE, R_COUNT = R_PAGE + 20 };   // V63gs: Mux high; V63ex: R_OFFSET, R_START; V63en: R_SCAN, V63et: R_WORDER, R_RELEASE
// V63hv: one page per plane. The main list has "Plane k rows" (R_PSUBk, a summary of the plane's A8 / D3 / start line);
// opening it shows the plane's own rows: Mux high, Offset and Start nudges, Time (V63hv), Back. Page rows are
// R_PAGE + PG_ROWS * k + item, so
// a row knows its page: rowStep stays on the page the row is on, and a menu lists a page with rowVisible(r, s, k).
// The demo HUD opens a page with Up/Down on "Plane k rows" and leaves it with Up/Down on Back; another menu can use
// rowOpenTarget for its Select.
enum PageItem : uint8_t { PG_MUX_HIGH = 0, PG_OFFSET, PG_START, PG_TIME, PG_BACK, PG_ROWS };   // V63hv: Time
static const uint8_t PAGE_MAIN = 0xFF;
static inline uint8_t pageRow(unsigned k, unsigned item) { return (uint8_t)(R_PAGE + (k & 3U) * PG_ROWS + item); }
static inline uint8_t rowMuxHigh(unsigned k) { return pageRow(k, PG_MUX_HIGH); }
static inline uint8_t rowPage(uint8_t r) { return r >= R_PAGE && r < R_COUNT ? (uint8_t)((r - R_PAGE) / PG_ROWS) : PAGE_MAIN; }
static inline uint8_t rowPageItem(uint8_t r) { return r >= R_PAGE && r < R_COUNT ? (uint8_t)((r - R_PAGE) % PG_ROWS) : PG_ROWS; }
static inline uint8_t rowOpensPage(uint8_t r) { return r >= R_PSUB0 && r <= R_PSUB3 ? (uint8_t)(r - R_PSUB0) : PAGE_MAIN; }
// Where Open / Back on this row goes: the page's first row from "Plane k rows", "Plane k rows" from Back; R_COUNT if
// the row opens nothing.
static inline uint8_t rowOpenTarget(uint8_t r) {
  const uint8_t k = rowOpensPage(r);
  if (k != PAGE_MAIN) return pageRow(k, PG_MUX_HIGH);
  if (rowPageItem(r) == PG_BACK) return (uint8_t)(R_PSUB0 + rowPage(r));
  return R_COUNT;
}
// page: PAGE_MAIN for the main list, k for plane k's page (V63hv).
static inline bool rowVisible(uint8_t r, const Settings& s, uint8_t page = PAGE_MAIN) {
  if (r >= R_COUNT) return false;
  if (rowPage(r) != page) return false;                 // V63hv: a page row only on its page, a main row only on the main list
  if (page != PAGE_MAIN) return page < s.bits;
  if (r >= R_PLANE0 && r <= R_PLANE3) return (unsigned)(r - R_PLANE0) < s.bits;
  if (r >= R_PSUB0 && r <= R_PSUB3) return (unsigned)(r - R_PSUB0) < s.bits;   // V63hv
  if (r == R_MUX_LOW || r == R_MUX_HOLD) return muxLowUsed(s);
  if (r == R_RELEASE) return s.mux_sync == MUX_PARKW || s.mux_sync == MUX_PARK;   // V63et, V63eu: Park too
  if (r == R_SPI_CLOCK) return false;                   // V64ai: the I2C speed row sets every transport's speed
  return true;
}
static uint8_t rowStep(uint8_t r, int dir, const Settings& s) {   // next visible row, wrapping (V63hv: on r's page)
  const uint8_t page = rowPage(r);
  for (int i = 0; i < R_COUNT; ++i) { r = (uint8_t)((r + (dir < 0 ? R_COUNT - 1 : 1)) % R_COUNT); if (rowVisible(r, s, page)) return r; }
  return r;
}
// "free", "11.50 ms", "250.0 ms" (V63hv: shared by Plane time and the pages' Time)
static void planeTimeText(uint16_t t10, char* value, size_t vn) {
  if (!t10) copyP(value, vn, PSTR("free"));
  else if (t10 < 10000U) snprintf_P(value, vn, PSTR("%u.%02u ms"), (unsigned)(t10 / 100U), (unsigned)(t10 % 100U));
  else snprintf_P(value, vn, PSTR("%u.%u ms"), (unsigned)(t10 / 100U), (unsigned)(t10 % 100U / 10U));
}
// V64ai: "385k", "1.25M", "4M" for the I2C speed row's asked ~ reached form.
static void hzShort(char* out, size_t n, uint32_t hz) {
  if (hz < 1000000UL) { snprintf_P(out, n, PSTR("%luk"), (unsigned long)((hz + 500UL) / 1000UL)); return; }
  const uint32_t c = (hz + 5000UL) / 10000UL;           // hundredths of a MHz
  if (c % 100U == 0) snprintf_P(out, n, PSTR("%luM"), (unsigned long)(c / 100U));
  else if (c % 10U == 0) snprintf_P(out, n, PSTR("%lu.%luM"), (unsigned long)(c / 100U), (unsigned long)(c % 100U / 10U));
  else snprintf_P(out, n, PSTR("%lu.%02luM"), (unsigned long)(c / 100U), (unsigned long)(c % 100U));
}
static void rowText(uint8_t r, const Settings& s, bool spiOk, char* label, size_t ln, char* value, size_t vn) {
  static const char LABELS[R_COUNT][15] PROGMEM = {"Demo", "Bit depth", "Plane 0", "Plane 1", "Plane 2", "Plane 3", "Show plane", "Transport", "I2C speed",
                                                   "SPI speed", "SPI lines", "Buffering", "Plane time", "Mux sync",
                                                   "Plane 0 rows", "Plane 1 rows", "Plane 2 rows", "Plane 3 rows", "Mux low", "Mux hold", "Precharge 1", "Precharge 2", "Osc freq",
                                                   "Divider", "VCOMH", "Beam", "Disp offset", "Start line", "Write order", "Release at", "Reset defaults",
                                                   "P0 Mux high", "P0 Offset", "P0 Start", "P0 Time", "P0 Back", "P1 Mux high", "P1 Offset", "P1 Start", "P1 Time", "P1 Back",
                                                   "P2 Mux high", "P2 Offset", "P2 Start", "P2 Time", "P2 Back", "P3 Mux high", "P3 Offset", "P3 Start", "P3 Time", "P3 Back"};
  if (r < R_COUNT) copyP(label, ln, LABELS[r]); else copyP(label, ln, PSTR("?"));
  // V63fh: every text and format below lives in flash (PSTR); %s arguments are RAM copies.
  if (rowPage(r) != PAGE_MAIN) {                        // V63hv: plane k's page
    const unsigned k = rowPage(r);
    switch (rowPageItem(r)) {
      case PG_MUX_HIGH: snprintf_P(value, vn, PSTR("%u rows A8 %02X"), (unsigned)muxHighOf(s, k), (unsigned)muxHighCmd(s, k)); break;
      case PG_OFFSET: snprintf_P(value, vn, PSTR("%+d (D3 %02X)"), (int)adjSigned(s.offset_adj[k]), (unsigned)planeOffset(s, k)); break;
      case PG_START: snprintf_P(value, vn, PSTR("%+d (%02X)"), (int)adjSigned(s.start_adj[k]), (unsigned)planeStartLine(s, k)); break;
      case PG_TIME:                                     // V63hv: "same 10.00 ms" or its own "8.00 ms" / "free"
        if (s.plane_t10k[k] == PT_SAME) { copyP(value, vn, PSTR("same ")); const size_t at = strlen(value); planeTimeText(s.plane_t10, value + at, vn - at); }
        else planeTimeText(s.plane_t10k[k], value, vn);
        break;
      default: copyP(value, vn, PSTR("to the list")); break;
    }
    return;
  }
  switch (r) {
    case R_DEMO: { char nm[14]; copyP(nm, sizeof nm, DEMO_NAMES[s.demo % D_COUNT]); snprintf_P(value, vn, PSTR("%u %s"), (unsigned)s.demo, nm); break; }
    case R_BITS: snprintf_P(value, vn, PSTR("%u bit"), (unsigned)s.bits); break;
    case R_PLANE0: case R_PLANE1: case R_PLANE2: case R_PLANE3: snprintf_P(value, vn, PSTR("%u"), (unsigned)s.contrast[r - R_PLANE0]); break;
    case R_TRANSPORT: {                                 // V64ai: the fast transport as this wiring runs it; "I2C only" on the I2C pins
      const uint8_t t = transportForFamily(s.transport);
      copyP(value, vn, !spiOk ? PSTR("I2C only") : t == T_SPI ? PSTR("SPI") : t == T_SPI_ASYNC ? PSTR("SPI async") : t == T_I2S ? PSTR("I2S") : t == T_I2S_ASYNC ? PSTR("I2S async") : PSTR("I2C"));
      break;
    }
    case R_SPI_CLOCK:
      if (!transportSpi(s.transport)) { copyP(value, vn, PSTR("n/a")); break; }   // V64ab: I2S uses the I2C speed row
      { const uint32_t hz = spiClockHz(s.spi_clock);   // "400 kHz", "1.25 MHz", "3.2 MHz", "26.67 MHz", "40 MHz"
        if (hz < 1000000UL) { snprintf_P(value, vn, PSTR("%lu kHz"), (unsigned long)(hz / 1000UL)); break; }
        const uint32_t c = (hz + 5000UL) / 10000UL;      // hundredths of a MHz, rounded
        if (c % 100U == 0) snprintf_P(value, vn, PSTR("%lu MHz"), (unsigned long)(c / 100U));
        else if (c % 10U == 0) snprintf_P(value, vn, PSTR("%lu.%lu MHz"), (unsigned long)(c / 100U), (unsigned long)(c % 100U / 10U));
        else snprintf_P(value, vn, PSTR("%lu.%02lu MHz"), (unsigned long)(c / 100U), (unsigned long)(c % 100U)); }
      break;
    case R_I2C_CLOCK: {                                 // V63fl; V64ai: every transport, with what it reaches
      const uint32_t want = i2cClockHz(s.i2c_clock), got = transportSclHz(s.transport, s.i2c_clock);
      const uint32_t err = got > want ? got - want : want - got;
      if (err * 200UL <= want) {                        // within 0.5 %: the speed as asked
        const uint32_t k = want / 1000UL;
        if (k < 1000UL) snprintf_P(value, vn, PSTR("%lu kHz"), (unsigned long)k);
        else if (k % 100UL) snprintf_P(value, vn, PSTR("%lu.%02lu MHz"), (unsigned long)(k / 1000UL), (unsigned long)(k % 1000UL / 10UL));   // 1.25 MHz
        else if (k % 1000UL) snprintf_P(value, vn, PSTR("%lu.%lu MHz"), (unsigned long)(k / 1000UL), (unsigned long)(k % 1000UL / 100UL));
        else snprintf_P(value, vn, PSTR("%lu MHz"), (unsigned long)(k / 1000UL));
      } else {                                          // "400k~385k", "4M~4.29M": asked ~ reached
        char a[8], b[8];
        hzShort(a, sizeof a, want); hzShort(b, sizeof b, got);
        snprintf_P(value, vn, PSTR("%s~%s"), a, b);
      }
      break;
    }
    case R_LINES: copyP(value, vn, transportSpi(s.transport) ? (s.sda_swap ? PSTR("Swapped") : PSTR("Normal")) : PSTR("n/a")); break;
    case R_BUFFER: copyP(value, vn, transportAsync(s.transport) ? (s.double_buf ? PSTR("Double") : PSTR("Single")) : PSTR("n/a")); break;
    case R_PLANE_TIME: planeTimeText(s.plane_t10, value, vn); if (planeTimeOwn(s)) appendP(value, vn, PSTR(" *")); break;   // V63hv: * = a plane has its own
    case R_SCAN: copyP(value, vn, s.scan_flip ? PSTR("Down (C8)") : PSTR("Up (C0)")); break;   // V63en
    case R_OFFSET: snprintf_P(value, vn, PSTR("%u (D3 %02X)"), (unsigned)s.disp_offset, (unsigned)s.disp_offset); break;   // V63ex
    case R_START: snprintf_P(value, vn, PSTR("%u (%02X)"), (unsigned)s.start_line, (unsigned)baseStartLine(s)); break;
    case R_WORDER: {                                    // V63ew: named by where the write starts on the glass
      // Beam Down: RAM page 0 is at the top; Beam Up: at the bottom. Forward pages start there.
      const bool startTop = s.scan_flip ? s.write_rev != WM_PAGES_REV : s.write_rev == WM_PAGES_REV;
      copyP(value, vn, startTop ? PSTR("Top ") : PSTR("Bottom "));
      appendP(value, vn, PSTR("pages"));
      break;
    }
    case R_RELEASE: {                                   // V63eu: in Park, "start" (0) .. page 7; "end" only in Park+write
      const uint8_t r = releasePage(s);
      if (r >= 8) copyP(value, vn, PSTR("end"));
      else if (r == 0) copyP(value, vn, PSTR("start"));   // V63ey: this one faulted (Exception 9) as a RAM literal
      else snprintf_P(value, vn, PSTR("page %u"), (unsigned)r);
      break;
    }
    case R_SHOW: {                                                   // V63er: "5 (0,2)" = planes 0 and 2 shown
      const uint8_t m = showMaskFor(s.show_mask, s.bits);            // V63ev: only planes of this bit depth
      int at = snprintf_P(value, vn, PSTR("%u ("), (unsigned)m);
      bool first = true;
      for (unsigned k = 0; k < MAX_PLANES && at > 0 && at < (int)vn; ++k)
        if ((m >> k) & 1) {
          at += first ? snprintf_P(value + at, vn - at, PSTR("%u"), k) : snprintf_P(value + at, vn - at, PSTR(",%u"), k);
          first = false;
        }
      if (at > 0 && at < (int)vn) copyP(value + at, vn - at, PSTR(")"));
      break;
    }
    case R_MUX: copyP(value, vn, s.mux_sync == MUX_PARKW ? PSTR("Park+write") : s.mux_sync == MUX_PARK ? PSTR("Park") : s.mux_sync == MUX_PULSE ? PSTR("Pulse") :
                                 s.mux_sync == MUX_REWRITE ? PSTR("Rewrite") : PSTR("Off")); break;
    case R_PSUB0: case R_PSUB1: case R_PSUB2: case R_PSUB3: {   // V63hv: "48 D3 00 40": rows, offset, start line
      const unsigned k = r - R_PSUB0;
      snprintf_P(value, vn, PSTR("%u D3 %02X %02X"), (unsigned)muxHighOf(s, k), (unsigned)planeOffset(s, k), (unsigned)planeStartLine(s, k));
      break;
    }
    case R_MUX_LOW: snprintf_P(value, vn, PSTR("%u rows A8 %02X"), (unsigned)s.mux_low, (unsigned)(s.mux_low - 1)); break;
    case R_MUX_HOLD: {
      // V63eq: "!" = too short for the C8h start line (the beam cannot wrap within the hold): the parked rows ghost.
      const bool warn = s.scan_flip && muxLowUsed(s) && !startLineWaitUs(s);
      if (s.mux_hold_us < 10000U) snprintf_P(value, vn, PSTR("%u us"), (unsigned)s.mux_hold_us);
      else snprintf_P(value, vn, PSTR("%u.%u ms"), (unsigned)(s.mux_hold_us / 1000U), (unsigned)(s.mux_hold_us % 1000U / 100U));
      if (warn) appendP(value, vn, PSTR(" !"));
      break;
    }
    case R_PRE1: snprintf_P(value, vn, PSTR("%u"), (unsigned)s.precharge1); break;
    case R_PRE2: snprintf_P(value, vn, PSTR("%u"), (unsigned)s.precharge2); break;
    case R_OSC: snprintf_P(value, vn, PSTR("%u"), (unsigned)s.osc); break;
    case R_DIVIDER:                                     // V63hv: "1/1 ~105-140Hz" when the planes' Mux high differ
      if (muxHighMixed(s)) snprintf_P(value, vn, PSTR("1/%u ~%u-%uHz"), (unsigned)s.divider, refreshEstimateHz(s), refreshEstimateHz(s, muxHighMin(s)));
      else snprintf_P(value, vn, PSTR("1/%u ~%uHz"), (unsigned)s.divider, refreshEstimateHz(s));
      break;
    case R_VCOMH: snprintf_P(value, vn, PSTR("%02X"), (unsigned)VCOMH_CODES[s.vcomh & 3]); break;
    default: copyP(value, vn, PSTR("L/R")); break;
  }
}
// What a change needs from the session.
enum Change : uint8_t { CH_NONE = 0, CH_DRAW = 1, CH_HEADS = 2, CH_SETUP = 4, CH_RESTART = 8, CH_REINIT = 16 };   // V63ff: REINIT = full panel init too
// V63ej: rows that may auto-repeat while Left/Right is held (cheap to apply; no panel restart, demo world or toggle).
static inline bool rowRepeats(uint8_t r) {
  return (r >= R_PLANE0 && r <= R_PLANE3) || r == R_SHOW || r == R_RELEASE || r == R_OFFSET || r == R_START || r == R_PLANE_TIME || (rowPage(r) != PAGE_MAIN && rowPageItem(r) != PG_BACK) || r == R_MUX_LOW || r == R_MUX_HOLD ||
         r == R_PRE1 || r == R_PRE2 || r == R_OSC || r == R_DIVIDER || r == R_SPI_CLOCK || r == R_I2C_CLOCK;
}
// V63ej: plane brightness steps by 1 per press; while held it speeds up (repeat = how many repeats so far).
static inline unsigned contrastStep(uint16_t repeat) { return repeat < 8U ? 1U : (repeat < 20U ? 4U : 16U); }
static uint8_t rowAdjust(uint8_t r, int dir, Settings& s, bool spiOk, uint16_t repeat = 0) {
  const int d = dir < 0 ? -1 : 1;
  auto wrap = [](int v, int lo, int hi) { return v < lo ? hi : v > hi ? lo : v; };
  if (rowPage(r) != PAGE_MAIN) {                        // V63hv: plane k's page
    const unsigned k = rowPage(r);
    switch (rowPageItem(r)) {
      case PG_MUX_HIGH: s.mux_high[k] = (uint8_t)wrap(s.mux_high[k] + d, MUX_HIGH_MIN, MUX_HIGH_MAX); return CH_SETUP | CH_HEADS;   // V63gs: 16..64
      case PG_OFFSET: s.offset_adj[k] = (uint8_t)((s.offset_adj[k] + d) & 63); return CH_SETUP | CH_HEADS;
      case PG_START: s.start_adj[k] = (uint8_t)((s.start_adj[k] + d) & 63); return CH_SETUP | CH_HEADS;
      case PG_TIME: s.plane_t10k[k] = planeTimeStepOf(s.plane_t10k[k], s.plane_t10, d); return CH_HEADS;   // V63hv
      default: return CH_NONE;
    }
  }
  switch (r) {
    case R_DEMO: s.demo = (uint8_t)wrap(s.demo + d, 0, D_COUNT - 1); return CH_DRAW;
    case R_BITS:
      s.bits = (uint8_t)wrap(s.bits + d, 1, MAX_PLANES);
      return CH_RESTART;
    case R_PLANE0: case R_PLANE1: case R_PLANE2: case R_PLANE3: {
      int v = s.contrast[r - R_PLANE0] + d * (int)contrastStep(repeat);   // V63ej: was 8 per press
      if (v > 255) v = 255; if (v < 0) v = 0;
      s.contrast[r - R_PLANE0] = (uint8_t)v; return CH_HEADS;
    }
    case R_TRANSPORT: {                                 // V64ab: I2C, then the board's fast pair (SPI, SPI async or I2S, I2S async)
      static const uint8_t SEQ[2][3] = {{T_I2C, T_SPI, T_SPI_ASYNC}, {T_I2C, T_I2S, T_I2S_ASYNC}};
      if (!spiOk) return CH_NONE;                       // V64ai: the I2C pins: nothing to pick, keep the saved choice
      const uint8_t* q = SEQ[fast_family == FAM_I2S ? 1 : 0];
      const uint8_t cur = transportForFamily(s.transport);   // V64ai: SPI <-> I2S follows the wiring
      int at = 0; for (int i = 0; i < 3; ++i) if (q[i] == cur) at = i;
      s.transport = q[wrap(at + d, 0, 2)];
      if (s.i2c_clock > i2cClockTop(s.transport)) {      // V64ai: down to what the new transport can carry
        s.i2c_clock = i2cClockTop(s.transport); s.spi_clock = spiClockIndexFor(i2cClockHz(s.i2c_clock));
      }
      return CH_RESTART;
    }
    case R_I2C_CLOCK:                                   // V63fl; V64ai: the speed of every transport
      s.i2c_clock = (uint8_t)wrap(s.i2c_clock + d, 0, i2cClockTop(s.transport));
      s.spi_clock = spiClockIndexFor(i2cClockHz(s.i2c_clock));
      return CH_RESTART | CH_REINIT;
    case R_SPI_CLOCK: s.spi_clock = (uint8_t)wrap(s.spi_clock + d, 0, SPI_CLOCK_COUNT - 1); return transportSpi(s.transport) ? (CH_RESTART | CH_REINIT) : CH_NONE;   // V63ff: re-init the panel at each clock
    case R_SCAN: s.scan_flip ^= 1; return CH_SETUP | CH_DRAW;   // V63en: C0h/C8h, planes mirrored to match
    case R_WORDER:                                      // V63fw: pages forward <-> pages reversed
      s.write_rev = s.write_rev == WM_PAGES_REV ? WM_PAGES_FWD : WM_PAGES_REV; (void)d;
      return CH_HEADS;
    case R_RELEASE: s.release_page = (uint8_t)wrap(releasePage(s) + d, 0, s.mux_sync == MUX_PARK ? 7 : 8); return CH_HEADS;
    case R_SHOW: {                                      // V63er/V63ev; V63fi: only the bits of this depth change
      const uint8_t all = (uint8_t)((1U << s.bits) - 1U);
      s.show_mask = (uint8_t)((s.show_mask & ~all) | wrap(showMaskFor(s.show_mask, s.bits) + d, 1, all));
      return CH_HEADS;
    }
    case R_LINES: s.sda_swap ^= 1; return transportSpi(s.transport) ? CH_RESTART : CH_NONE;
    case R_BUFFER: s.double_buf ^= 1; return transportAsync(s.transport) ? CH_RESTART : CH_NONE;
    case R_PLANE_TIME: s.plane_t10 = planeTimeStep(s.plane_t10, d); return CH_HEADS;
    case R_MUX: s.mux_sync = (uint8_t)wrap(s.mux_sync + d, MUX_OFF, MUX_PARKW); return CH_HEADS;
    case R_PSUB0: case R_PSUB1: case R_PSUB2: case R_PSUB3: return CH_NONE;   // V63hv: opened, not changed
    case R_MUX_LOW: s.mux_low = (uint8_t)wrap(s.mux_low + d, 1, 64); return CH_HEADS;   // V63ex: 1..64 (V63hv: not capped)
    case R_OFFSET: s.disp_offset = (uint8_t)wrap(s.disp_offset + d, 0, 63); return CH_SETUP | CH_HEADS;   // V63ex
    case R_START: s.start_line = (uint8_t)wrap(s.start_line + d, 0, 63); return CH_SETUP | CH_HEADS;
    case R_MUX_HOLD: s.mux_hold_us = muxHoldStep(s.mux_hold_us, d); return CH_HEADS;
    case R_PRE1: s.precharge1 = (uint8_t)wrap(s.precharge1 + d, 1, 15); return CH_SETUP;
    case R_PRE2: s.precharge2 = (uint8_t)wrap(s.precharge2 + d, 1, 15); return CH_SETUP;
    case R_OSC: s.osc = (uint8_t)wrap(s.osc + d, 0, 15); return CH_SETUP;
    case R_DIVIDER: s.divider = (uint8_t)wrap(s.divider + d, 1, 16); return CH_SETUP;
    case R_VCOMH: s.vcomh = (uint8_t)wrap(s.vcomh + d, 0, 3); return CH_SETUP;
    case R_RESET: { const uint8_t demo = s.demo; s = settingsDefault(); s.demo = demo; return CH_RESTART; }
    default: return CH_NONE;
  }
}

}  // namespace oled2
