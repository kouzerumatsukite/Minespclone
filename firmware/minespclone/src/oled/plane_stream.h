#pragma once
// Plane stream, prefetch, levels, demo drawing, HUD, SPI probe (split from oled_2bit_core.h, Refactor v2 Phase 4).
// Not a stand-alone header: include oled_2bit_core.h, which pulls the pieces in this order (code order is unchanged).
namespace oled2 {
// ---------------------------------------------------------------- plane stream ----------------------------------------
// [pre][wait][head k][1024 data bytes of plane k][tail] for k = 0..nplanes-1, then again: either a fixed number of planes
// (blocking sends) or until stopped (asynchronous refresh). Two plane sets: at the end of a full cycle the stream
// switches to the other set if swap_req is set (double buffering). hold_cycles > 0 holds each plane until that many
// clock cycles have passed since it started (the "plane time" / vsync setting). pre (optional, V63ed) is the mux pulse:
// a command transaction setting a tiny mux ratio, then pre_hold_cycles of waiting before the head (which restores
// A8 3F), so the panel's row counter wraps and the frame restarts with the plane. next() fills a chunk of up to max bytes
// (max >= 7) and returns 0 both when finished and while holding; check `finished`.
static const uint16_t PLANE_BYTES = 1024;
// V63fx: grey planes 1..3 hold only the 6 game pages (the HUD is white or black, the same in every plane, so all planes
// send plane 0's HUD pages).
static const uint16_t GAME_PAGES = 6, GAME_PLANE_BYTES = GAME_PAGES * 128;
// V64ab: the firmware always streams page by page (buildStreams sets paged); the one-transaction path is kept for the host
// stream tests only. On the device (OLED2_PAGED_ONLY, defined with OLED2_ISR) it is compiled out of the interrupt code:
// IRAM was down to ~700 B free.
#ifdef OLED2_PAGED_ONLY
#define OLED2_IS_PAGED true
#else
#define OLED2_IS_PAGED paged
#endif
struct PlaneStream {
  const uint8_t* head[MAX_PLANES] = {}; uint16_t headLen[MAX_PLANES] = {};
  const uint8_t* plane[2][MAX_PLANES] = {};
  const uint8_t* tail = nullptr; uint16_t tailLen = 0;
  const uint8_t* pre = nullptr; uint16_t preLen = 0; uint32_t pre_hold_cycles = 0, pre_t0 = 0; bool pre_done = false;
  // V63ek "Park": the mux-low transaction goes right AFTER each plane (pre_after). The panel keeps scanning that
  // plane to the end of its frame, then wraps into the tiny mux and waits there. The next plane starts once
  // pre_hold_cycles have passed since the park. `parked` survives begin() (blocking sends park between frames too);
  // resetPark() at session start.
  bool pre_after = false, parked = false;
  bool vflip = false;                                    // V63en: send each plane mirrored vertically (C8h scan)
  // V63eq: a second low-mux transaction (the C8h start line), sent mid_wait_cycles after the low-mux one: a start
  // line takes effect at once, a mux ratio only when the scan wraps, so it must wait until the beam has finished the
  // frame (sent with the mux, it shifted the rest of that frame: the owner saw the picture shake up and down).
  const uint8_t* mid = nullptr; uint16_t midLen = 0, mp = 0; uint32_t mid_wait_cycles = 0; bool mid_done = false;
  // V63er "Show plane": bit k set = plane k shown; a hidden plane is sent black except its HUD pages (hud_pages: bit p
  // = buffer page p holds HUD rows), so the HUD stays readable while one plane is isolated.
  uint8_t show_mask = 15, hud_pages = 0;
  // V63fx: bit k set = plane[*][k] holds only the game pages (buffer pages game_lo.., GAME_PLANE_BYTES); its HUD pages
  // are read from plane[set][0]. 0 = every plane is a full 1,024 B buffer.
  uint8_t sliced = 0, game_lo = 0;
  // V63fy: hud_skip = the HUD pages (hud_pages, buffer coordinates) are written only when asked: the HUD is white or
  // black, the same in every plane, so the panel RAM keeps it while the planes cycle their game pages. hud_req: send
  // them with the next plane; hud_on_swap: send them with the first plane after the next set swap (double buffering).
  bool hud_skip = false, hud_now = false;
  volatile bool hud_req = false, hud_on_swap = false;
  OLED2_ISR inline uint8_t byteAt(uint16_t i) const {
    const uint8_t* buf = plane[set][cur];
    const bool shown = ((show_mask >> cur) & 1) != 0;
    if (!((sliced >> cur) & 1)) return planeByte(buf, i, vflip, shown, hud_pages);
    const uint16_t src = vflip ? (uint16_t)(((7U - (i >> 7)) << 7) | (i & 127U)) : i;
    const uint8_t pg = (uint8_t)(src >> 7);
    uint8_t b;
    if ((hud_pages >> pg) & 1) b = plane[set][0][src];               // shared HUD
    else if (!shown) return 0;
    else b = buf[src - (uint16_t)game_lo * 128U];
    return vflip ? rev8(b) : b;
  }
  // V63es Park+write: after each plane's data, its unpark transaction (contrast, full mux, start line 0), then
  // show_cycles of display before the park (pre_after) transaction.
  const uint8_t* unpark[MAX_PLANES] = {}; uint16_t unparkLen[MAX_PLANES] = {}, up = 0;
  uint32_t show_cycles = 0, show_t0 = 0; bool show_done = false;
  // V63hv: per-plane times. With per_plane_time, plane k holds hold_k[k] (from its start) and Park+write shows it
  // show_k[k], in place of hold_cycles / show_cycles.
  uint32_t hold_k[MAX_PLANES] = {}, show_k[MAX_PLANES] = {}, hold_now = 0; bool per_plane_time = false;
  // V63et page-by-page: paged = 8 page transactions per plane (pageHdr[p] + 128 data bytes + tail) in the order
  // RAM page 0..7, or 7..0 with page_rev; the unpark (if any) goes before write slot release_page (8 = after all).
  bool paged = false, page_rev = false; uint8_t release_page = 8;
  const uint8_t* pageHdr[8] = {}; uint16_t pageHdrLen[8] = {};
  uint8_t pj = 0, pphase = 0; uint16_t ph = 0, px = 0;
  uint8_t nplanes = 2, cur = 0, set = 0;
  uint16_t hp = 0, dp = 0, tp = 0, pp = 0;
  volatile bool swap_req = false;
  volatile bool loop = false;
  volatile uint8_t planes_left = 0;
  volatile uint32_t planes_done = 0, cycles_done = 0;
  uint32_t hold_cycles = 0, plane_t0 = 0;
  bool started = false, holding = false, finished = false;
  void begin(bool looping, uint8_t planes) {
    hud_now = hud_req; hud_req = false;                  // V63fy
    up = 0; show_done = false; pj = 0; pphase = 0; ph = 0; px = 0;
    cur = 0; hp = dp = tp = pp = 0; pre_done = false; planes_left = planes; loop = looping; finished = false; started = false; holding = false;
    if (!pre_after) { mp = 0; mid_done = false; }        // a park's pending start line survives between sends
  }
  void resetPark() { parked = false; pre_t0 = 0; mp = 0; mid_done = false; }
  void requestStop() { planes_left = 1; loop = false; }   // ends after the plane in progress (a whole transaction)
  OLED2_ISR size_t next(uint8_t* out, size_t max, uint32_t now) {
    max -= max % BLOCK;                                  // V63fb: chunks end only between blocks
    size_t n = 0;
    while (n < max && !finished) {
      if (holding) { if ((uint32_t)(now - plane_t0) < hold_now) break; holding = false; }   // V63hv: the finished plane's hold
      if (!started) { started = true; plane_t0 = now; }
      if (!pre_after && pp < preLen) { out[n++] = pre[pp++]; if (pp == preLen) pre_t0 = now; }
      else if (midLen && !mid_done && !pre_done && (pre_after ? parked : pp == preLen)) {
        if (mp == 0 && (uint32_t)(now - pre_t0) < mid_wait_cycles) break;   // beam still finishing the frame
        out[n++] = mid[mp++]; if (mp == midLen) mid_done = true;
      }
      else if (preLen && !pre_done && (!pre_after || parked)) { if ((uint32_t)(now - pre_t0) < pre_hold_cycles) break; pre_done = true; }
      else if (hp < headLen[cur]) out[n++] = head[cur][hp++];
      else if (OLED2_IS_PAGED && pj < 8) {                       // V63et: page by page
        const uint8_t pg = page_rev ? (uint8_t)(7 - pj) : pj;
        if (pphase == 0 && pj == release_page && up < unparkLen[cur]) { out[n++] = unpark[cur][up++]; if (up == unparkLen[cur]) show_t0 = now; }
        else if (pphase == 0 && hud_skip && !hud_now && ((hud_pages >> (vflip ? 7 - pg : pg)) & 1)) { ++pj; continue; }   // V63fy: HUD page kept in the panel RAM
        else if (pphase == 0) {                         // V63ev: a missing header is skipped, never read past
          if (ph < pageHdrLen[pg]) out[n++] = pageHdr[pg][ph++];
          if (ph >= pageHdrLen[pg]) { pphase = 1; ph = 0; }
        }
        else if (pphase == 1) {
          if (max - n < 7) break;
          const uint16_t i = (uint16_t)(pg * 128U + px);
          expandByte(byteAt(i), out + n); n += 7;
          if (++px == 128) { pphase = 2; px = 0; }
        }
        else { if (ph < tailLen) out[n++] = tail[ph++]; if (ph >= tailLen) { pphase = 0; ph = 0; ++pj; } }
      }
      else if (!OLED2_IS_PAGED && dp < PLANE_BYTES) {
        if (max - n < 7) break;
        expandByte(byteAt(dp), out + n); n += 7; ++dp;
      }
      else if (!OLED2_IS_PAGED && tp < tailLen) out[n++] = tail[tp++];
      else if (up < unparkLen[cur]) { out[n++] = unpark[cur][up++]; if (up == unparkLen[cur]) show_t0 = now; }
      else if (unparkLen[cur] && !show_done) { if ((uint32_t)(now - show_t0) < (per_plane_time ? show_k[cur] : show_cycles)) break; show_done = true; }
      else if (pre_after && pp < preLen) { out[n++] = pre[pp++]; if (pp == preLen) { pre_t0 = now; parked = true; mp = 0; mid_done = false; } }
      else {
        const uint32_t hold = per_plane_time ? hold_k[cur] : hold_cycles;   // V63hv: this plane's own time
        ++planes_done;
        hp = dp = tp = pp = 0; pre_done = false; started = false; up = 0; show_done = false; pj = 0; pphase = 0; ph = 0; px = 0;
        if (!pre_after) { mp = 0; mid_done = false; }
        if (++cur >= nplanes) { cur = 0; ++cycles_done; if (swap_req) { set ^= 1; swap_req = false; if (hud_on_swap) { hud_on_swap = false; hud_req = true; } } }
        hud_now = hud_req; hud_req = false;              // V63fy: the HUD pages go out at most once per request
        if (!loop) { if (planes_left) --planes_left; if (!planes_left) { finished = true; break; } }
        if (hold) { hold_now = hold; holding = true; break; }
      }
    }
    return n;
  }
};

// V63ef: the next FIFO chunk, built while the current one is still clocking out, so the SPI is reloaded within a few
// cycles of going idle (the logic analyzer showed ~130 us dead time after every 128 us chunk at 2 MHz without it).
// `startsAt` is when the chunk will begin to send, so mux/plane holds keep counting from the wire, not from the build.
struct ChunkPrefetch {
  uint8_t buf[64]; uint8_t n = 0;
  void reset() { n = 0; }
  OLED2_ISR void fill(PlaneStream& s, uint32_t startsAt) { if (!n) n = (uint8_t)s.next(buf, sizeof buf, startsAt); }
};

// ---------------------------------------------------------------- levels and drawing ----------------------------------
static const uint8_t BAYER4[16] = {0, 8, 2, 10, 12, 4, 14, 6, 3, 11, 1, 9, 15, 7, 13, 5};
// N-bit level 0..2^N-1 of a tone 0..255, with a 4x4 ordered dither between neighbouring levels.
static inline unsigned levelOf(unsigned tone, unsigned bits, int x, int y) {
  const unsigned top = (1U << bits) - 1U;
  const unsigned v = (tone > 255U ? 255U : tone) * top;
  unsigned lv = v / 255U; const unsigned frac = (v % 255U) * 256U / 255U;
  if (lv < top && frac > (unsigned)BAYER4[((y & 3) << 2) | (x & 3)] * 16U + 8U) ++lv;
  return lv;
}
// The planes being drawn: plane k gets bit (n-1-k) of a level (plane 0 = top bit).
struct Planes {
  OledMenuCanvas* c[MAX_PLANES] = {};
  uint8_t n = 0;
  void set(int x, int y, unsigned lv) const { for (int k = 0; k < n; ++k) c[k]->setPixel(x, y, ((lv >> (n - 1 - k)) & 1U) != 0); }
  void white(int x, int y, bool on) const { for (int k = 0; k < n; ++k) c[k]->setPixel(x, y, on); }
  void clear() const { for (int k = 0; k < n; ++k) c[k]->clear(); }
  unsigned top() const { return (1U << n) - 1U; }
};
static void clearRows(const Planes& p, int y0, int y1) { for (int y = y0; y < y1; ++y) for (int x = 0; x < 128; ++x) p.white(x, y, false); }

// Test pictures in rows HUD_ROWS..63. frame = frames drawn so far (motion moves 1 px per frame).
// V63ec: D_GAME_LIVE / D_GAME_SHOT are drawn by the device (the game renderer); drawDemoBody leaves them black.
enum Demo : uint8_t { D_BANDS = 0, D_GRADIENT, D_GRADIENT_LEFT, D_GRADIENT_RIGHT, D_MOTION_LEFT, D_MOTION_RIGHT,
                      D_MOTION_GRADIENT, D_PLANE_BARS, D_GAME_LIVE, D_GAME_SHOT, D_CHECKER, D_COUNT };   // V63gp: Checker
static const char DEMO_NAMES[D_COUNT][14] PROGMEM = {"Shade bands", "Gradient", "Grad left", "Grad right", "Motion left",
                                                     "Motion right", "Motion+grad", "Plane bars", "Live game",
                                                     "Screenshot", "Checker"};
static inline bool demoIsGame(uint8_t d) { return d == D_GAME_LIVE || d == D_GAME_SHOT; }
static inline bool demoMoves(uint8_t d) { return (d >= D_GRADIENT_LEFT && d <= D_MOTION_GRADIENT) || d == D_GAME_LIVE; }
static void drawDemoBody(const Planes& p, uint8_t demo, uint32_t frame) {
  if (demoIsGame(demo)) { clearRows(p, HUD_ROWS, 64); return; }
  const unsigned top = p.top();
  const int y0 = HUD_ROWS, H = 64 - HUD_ROWS;
  for (int y = y0; y < 64; ++y)
    for (int x = 0; x < 128; ++x) {
      unsigned lv = 0;
      switch (demo) {
        case D_BANDS: {                                  // 2^N solid bands, 1 px white frame
          const unsigned bands = top + 1U;
          lv = (unsigned)x * bands / 128U;
          if (y == y0 || y == 63 || x == 0 || x == 127) lv = top;
          break;
        }
        case D_GRADIENT: lv = levelOf((unsigned)(x * 255 / 127), p.n, x, y); break;
        case D_GRADIENT_LEFT: case D_GRADIENT_RIGHT: {
          const int s = demo == D_GRADIENT_LEFT ? (int)(frame & 127U) : -(int)(frame & 127U);
          const int u = ((x + s) % 128 + 128) % 128;
          lv = levelOf((unsigned)(u * 255 / 127), p.n, x, y);
          break;
        }
        case D_MOTION_LEFT: case D_MOTION_RIGHT: case D_MOTION_GRADIENT: {
          // Background: mid grey (or the gradient); every 32 px a strip of a black column next to a white column.
          lv = demo == D_MOTION_GRADIENT ? levelOf((unsigned)(x * 255 / 127), p.n, x, y) : (top + 1U) / 2U;
          const int s = demo == D_MOTION_RIGHT ? (int)(frame & 31U) : -(int)(frame & 31U);
          const int u = ((x - s) % 32 + 32) % 32;
          if (u == 0) lv = 0; else if (u == 1) lv = top;
          break;
        }
        case D_CHECKER: {
          // V63gp: gamma / linearity chart. One column per inner level L (1..top-1): a 1-px checkerboard of levels L-1
          // and L+1 (its light is exactly halfway between them) with a solid L box in the middle. Tune the plane
          // contrasts until each box disappears into its checkerboard: then every level sits halfway between its
          // neighbours, i.e. the steps are even in light. At 1 bit there is no inner level: a plain 0 / 1 checkerboard.
          const bool odd = ((x ^ y) & 1) != 0;
          if (top < 2) { lv = odd ? top : 0U; break; }
          const unsigned cols = top - 1U;
          const unsigned c = (unsigned)x * cols / 128U, L = c + 1U;
          const int cx0 = (int)(c * 128U / cols), cx1 = (int)((c + 1U) * 128U / cols);
          const int bw = (cx1 - cx0) / 2, bx0 = cx0 + (cx1 - cx0 - bw) / 2;
          const bool box = x >= bx0 && x < bx0 + bw && y >= y0 + H / 4 && y < y0 + H - H / 4;
          lv = box ? L : (odd ? L + 1U : L - 1U);
          break;
        }
        default: {                                       // plane bars: bar k lit in plane k only, then all planes
          const int bar = x * (p.n + 1) / 128;
          lv = bar < p.n ? (1U << (p.n - 1 - bar)) : top;
          if (y < y0 + H / 4) lv = (unsigned)x * (top + 1U) / 128U;   // a band strip on top for reference
          break;
        }
      }
      p.set(x, y, lv);
    }
}

// HUD (rows 0..15), white in every plane: line 1 = "label   <value>" (arrows off for the Apply dialog), line 2 = status.
// V63ia: the "<" ">" bracket the value (Left/Right change it); the up/down hint under it means Up/Down pick the row.
static void drawHud(const Planes& p, const char* label, const char* value, const char* status, bool arrows = true) {
  clearRows(p, 0, HUD_ROWS);
  const int vw = OledMenuCanvas::textWidthSmall(value);
  const int vx = 122 - vw;                              // value right-aligned before the ">"
  int lw = arrows ? vx - 7 : 128;                       // label stops short of the "<"
  if (arrows && lw > 76) lw = 76;
  if (lw < 0) lw = 0;
  for (int k = 0; k < p.n; ++k) {
    OledMenuCanvas& c = *p.c[k];
    c.drawTextClippedSmall(0, 1, label, true, lw);
    if (arrows && vx >= 6) c.drawTextClippedSmall(vx - 5, 1, "<", true, 5);
    if (value[0]) c.drawTextClippedSmall(vx, 1, value, true, vw + 1);
    if (arrows) c.drawTextClippedSmall(124, 1, ">", true, 4);
    if (status) c.drawTextClippedSmall(0, 9, status, true, arrows ? 114 : 128);
    if (arrows) {                                       // V63fj: up/down hint under the value (V63ia: Up/Down = row)
      for (int r = 0; r < 3; ++r)
        for (int dx = -r; dx <= r; ++dx) { c.setPixel(118 + dx, 11 + r, true); c.setPixel(125 + dx, 13 - r, true); }
    }
  }
}

// ---------------------------------------------------------------- SPI probe (V63ee) -----------------------------------
// Raw bursts for a logic analyzer on D5 (SCK), D7 (MOSI = SDA) and D6 (MISO = SCL), repeated every PROBE_PERIOD_US:
//   A  dual mode, 4 x 0xE4 = pairs 11 10 01 00 per byte. 16 SCK pulses if the length register counts bits as 2 per
//      clock in dual mode (32 if it counts clocks). The line that toggles on every clock carries the low bit of each
//      pair; the one that toggles every second clock carries the high bit (measured, V63eg: high bit on MISO/SCL = "SPI Lines: Normal").
//      If MISO never moves, dual mode does not drive it.
//   B  dual mode, 1 x 0x1B = pairs 00 01 10 11: ends with both lines high; watch them in the gap that follows (do they
//      hold, float or drop?). A ended with both low, so the gap after A shows the low hold.
//   C  single mode (dual off), 1 x 0xA5: 8 clocks, MOSI 1 0 1 0 0 1 0 1, MISO not driven. The reference.
static const uint32_t PROBE_CLOCK = 1000000UL, PROBE_PERIOD_US = 1000UL, PROBE_GAP_US = 50UL, PROBE_MAX_MS = 60000UL;
static const uint8_t PROBE_A[4] = {0xE4, 0xE4, 0xE4, 0xE4}, PROBE_B[1] = {0x1B}, PROBE_C[1] = {0xA5};

}  // namespace oled2
