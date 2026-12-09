#pragma once
// 128x64 1-bit adaptations of the Wi-Fi manager, log viewer and gameplay frame for the two-colour panel:
// rows 0..15 are the yellow band (title in menus, HUD in gameplay, separator at y=15), rows 16..63 are the blue body.
// Pure draw functions over OledMenuCanvas: no globals, so the host preview tool and tests drive them directly.
// Input semantics stay with the existing handlers (wifiManagerHandleInput, menu log scroll); only drawing lives here.
#include "device_oled_menu.h"

namespace deviceOledScreens {

static constexpr int BODY_Y = 16;   // first blue row

// Yellow title band: big title at the left, optional small text right-aligned, separator on y=15.
static inline void titleBand(OledMenuCanvas& c, const char* title, const char* right, int titleChars = 21) {
  c.drawTextBig(4, 4, title, true, titleChars);
  if (right && right[0]) {
    const int w = OledMenuCanvas::textWidth(right, 8);
    c.drawText(OLED_MENU_W - w - 2, 4, right, true, 8);
  }
  c.hline(0, 15, OLED_MENU_W, true);
}

// Signal bars from RSSI: 1..4 bars, 2 px wide, rising.
static inline void rssiBars(OledMenuCanvas& c, int x, int yBottom, int rssi, bool on) {
  const int bars = rssi >= -55 ? 4 : rssi >= -67 ? 3 : rssi >= -78 ? 2 : 1;
  for (int i = 0; i < 4; ++i) {
    const int h = 2 + i * 2;
    if (i < bars) c.fillRect(x + i * 3, yBottom - h + 1, 2, h, on);
    else c.setPixel(x + i * 3, yBottom, on);
  }
}

static inline void lockIcon(OledMenuCanvas& c, int x, int y, bool on) {
  c.hline(x + 1, y, 3, on);
  c.setPixel(x, y + 1, on); c.setPixel(x + 4, y + 1, on);
  c.fillRect(x, y + 3, 5, 4, on);
}

// ---- Wi-Fi scan list: title band + 4 body rows of 12 px (Scan Again / Back are the last two entries).
struct ScanView {
  uint8_t state;           // 0 idle, 1 scanning, 2 done, 3 failed
  unsigned count;          // networks found
  int cursor;              // 0..count+1 (count = Scan Again, count+1 = Back)
  const char (*ssids)[32];
  const int8_t* rssi;
  const bool* locked;
  unsigned tick;           // animation phase for the scanning dots
};

static inline void renderScan(OledMenuCanvas& c, const ScanView& v) {
  c.clear();
  char right[12];
  if (v.state == 2 && v.count) snprintf(right, sizeof(right), "%u found", v.count); else right[0] = 0;
  titleBand(c, "WI-FI SCAN", right, 10);
  if (v.state == 1) {
    char line[24] = "Scanning";
    const unsigned dots = (v.tick / 4) % 4;
    for (unsigned i = 0; i < dots; ++i) strcat(line, ".");
    c.drawText(8, 24, line, true);
    c.drawTextClippedSmall(8, 36, "Please wait", true, 110);
    c.drawTextClippedSmall(8, 53, "OK: cancel", true, 110);
    return;
  }
  const bool empty = v.state == 3 || !v.count;
  if (empty) c.drawTextClippedSmall(2, 18, v.state == 3 ? "Scan failed / timed out" : "No networks found", true, 124);
  const int total = (int)v.count + 2, visible = empty ? 3 : 4;
  const int y0 = empty ? 28 : BODY_Y;
  int top = v.cursor - visible + 1; if (top < 0) top = 0;
  const int maxTop = total > visible ? total - visible : 0; if (top > maxTop) top = maxTop;
  for (int r = 0; r < visible && top + r < total; ++r) {
    const int i = top + r, y = y0 + r * 12;
    const bool sel = i == v.cursor;
    if (sel) c.fillRect(0, y, OLED_MENU_W - 4, 12, true);
    const bool fg = !sel;
    if ((unsigned)i < v.count) {
      c.drawTextClipped(2, y + 2, v.ssids[i], fg, 86);
      if (v.locked[i]) lockIcon(c, 91, y + 3, fg);
      rssiBars(c, 102, y + 9, v.rssi[i], fg);
    } else {
      c.drawTextClipped(2, y + 2, (unsigned)i == v.count ? "Scan Again" : "Back", fg, 100);
    }
  }
  if (total > visible) {   // right-edge scroll thumb
    const int trackH = visible * 12, th = trackH * visible / total, thumbH = th < 4 ? 4 : th;
    const int ty = y0 + (trackH - thumbH) * top / maxTop;
    c.fillRect(126, y0, 1, trackH, true); c.fillRect(125, ty, 3, thumbH, true);
  }
}

// ---- Wi-Fi password keyboard (OLED layout; the handler uses the same rows/cols under WIFI_KB_OLED).
//   row 0: 10 keys   row 1: 9 keys   row 2: shift(col0) + 7 letters + del(col8)
//   row 3: ?123(col0) SPACE BACK JOIN      row 4: SHOW/HIDE, right end of the password field (reached by moving up from row 0)
// Title band = network name (page tag on the right). The password field has no outline so the text stays legible.
struct KeyboardView {
  bool upper, numbers, symbols, visible;
  uint8_t row, col;
  const char* ssid;
  const char* password;
  bool lock = false;   // caps lock (ABC) or symbol-layer lock (SYM)
};

static inline void keyCell(OledMenuCanvas& c, int x, int y, int w, const char* label, bool sel) {
  if (sel) c.fillRect(x, y, w, 9, true);
  const int tw = OledMenuCanvas::textWidth(label);
  c.drawText(x + (w - tw) / 2, y + 1, label, !sel);
}

// Shift icon: hollow up-arrow, filled when shift is active (centred in a w x 9 cell).
static inline void shiftIcon(OledMenuCanvas& c, int x, int y, int w, bool active, bool sel, bool lock = false) {
  if (sel) c.fillRect(x, y, w, 9, true);
  const bool on = !sel;
  const int cx = x + w / 2, top = y + 1;
  for (int i = 0; i < 4; ++i) {                // head: rows widen downwards
    if (active) c.hline(cx - i, top + i, 2 * i + 1, on);
    else { c.setPixel(cx - i, top + i, on); c.setPixel(cx + i, top + i, on); }
  }
  if (!active) c.hline(cx - 3, top + 3, 7, on);
  const int stemH = lock ? 2 : 3;                // locked: a shorter stem leaves a gap above the lock bar
  c.fillRect(cx - 1, top + 4, 3, stemH, on);   // stem
  if (!active) c.fillRect(cx, top + 4, 1, stemH, !on);
  if (lock) c.hline(cx - 3, y + 8, 7, on);     // lock bar under the arrow
}

static inline void renderKeyboard(OledMenuCanvas& c, const KeyboardView& k) {
  static const char* alpha[3] = {"qwertyuiop", "asdfghjkl", "zxcvbnm"};
  static const char* nums[3] = {"1234567890", "@#$%&-+()", "_!?.,;="};
  static const char* syms[3] = {"\"'*/:<>", "[\\]^`{|}~", ""};
  c.clear();
  titleBand(c, k.ssid, k.symbols ? "SYM" : k.numbers ? "123" : (k.upper && k.lock) ? "CAPS" : k.upper ? "ABC" : "abc", 11);
  // Password text: no box. Keeps the tail so the end being typed stays visible; SHOW/HIDE sits at the right end.
  char shown[40]; const size_t n = strlen(k.password);
  if (k.visible) snprintf(shown, sizeof(shown), "%s", k.password);
  else { const size_t m = n < sizeof(shown) - 1 ? n : sizeof(shown) - 2; memset(shown, '*', m); shown[m] = 0; }
  int start = 0; while (start < (int)strlen(shown) && OledMenuCanvas::textWidth(shown + start, 40) > 88) ++start;
  const int endX = c.drawTextClipped(2, 17, shown + start, true, 92);
  c.fillRect(endX + 1, 18, 1, 7, true);        // caret
  keyCell(c, 98, 16, 30, k.visible ? "HIDE" : "SHOW", k.row == 4);
  // Key grid: rows at y=27,36,45; action row at y=54 touches the last pixel row (y=63).
  const int y0 = 27;
  const char* rows[3] = {
    k.symbols ? syms[0] : k.numbers ? nums[0] : alpha[0],
    k.symbols ? syms[1] : k.numbers ? nums[1] : alpha[1],
    k.symbols ? syms[2] : k.numbers ? nums[2] : alpha[2]};
  const bool up = !k.symbols && !k.numbers && k.upper;
  for (int r = 0; r < 2; ++r) {
    const int len = (int)strlen(rows[r]), x0 = r == 0 ? 9 : 14;
    for (int i = 0; i < len; ++i) {
      char ch[2] = {rows[r][i], 0};
      if (up) ch[0] = (char)(ch[0] - 'a' + 'A');
      keyCell(c, x0 + i * 11, y0 + r * 9, 10, ch, k.row == r && k.col == i);
    }
  }
  // The left key is a shift icon on every page: ABC = capitals, 123 = symbol layer (filled on SYM); bar = locked.
  if (!k.numbers && !k.symbols) shiftIcon(c, 3, y0 + 18, 16, k.upper, k.row == 2 && k.col == 0, k.upper && k.lock);
  else shiftIcon(c, 3, y0 + 18, 16, k.symbols, k.row == 2 && k.col == 0, k.symbols && k.lock);
  const int len2 = (int)strlen(rows[2]);
  for (int i = 0; i < len2; ++i) {
    char ch[2] = {rows[2][i], 0};
    if (up) ch[0] = (char)(ch[0] - 'a' + 'A');
    keyCell(c, 21 + i * 11, y0 + 18, 10, ch, k.row == 2 && k.col == i + 1);
  }
  keyCell(c, 100, y0 + 18, 22, "del", k.row == 2 && k.col == 8);
  static const int ax[4] = {0, 30, 68, 98}, aw[4] = {29, 37, 29, 29};
  const char* lab[4] = {(k.numbers || k.symbols) ? "abc" : "?123", "SPACE", "BACK", "JOIN"};
  for (int i = 0; i < 4; ++i) keyCell(c, ax[i], 54, aw[i], lab[i], k.row == 3 && k.col == i);
}

// ---- Wi-Fi connect status page.
static inline void renderConnect(OledMenuCanvas& c, int state, const char* ssid) {
  c.clear();
  titleBand(c, "WI-FI CONNECT", nullptr, 14);
  c.drawText(4, 21, state == 1 ? "Connecting..." : state == 2 ? "Connected!" : "Failed", true);
  c.drawTextClippedSmall(4, 32, ssid, true, 120);
  c.drawTextClippedSmall(4, 42, state == 1 ? "Waiting for DHCP" : state == 2 ? "Credentials saved" : "Settings unchanged", true, 120);
  c.drawTextClippedSmall(4, 55, "OK: return", true, 120);
}

// ---- Log viewer: 5 body rows of 9 px, up to 24 console columns. Alert rows are drawn inverted.
// Title band = "LIVE LOG" / file name, right side = END or -N lines back.
struct LogWindow {
  const char* title;
  unsigned scroll;         // lines above the newest (0 = following)
  unsigned maxScroll;      // largest scroll value (history rows - visible rows)
  unsigned rows;           // normally 5
  const char (*lines)[28]; // rows already fetched from MenuConsole::windowChar
  const bool* alert;
};
static constexpr unsigned LOG_ROWS = 5;

static inline void renderLogWindow(OledMenuCanvas& c, const LogWindow& v) {
  c.clear();
  char right[16];
  if (v.scroll == 0) snprintf(right, sizeof(right), "END"); else snprintf(right, sizeof(right), "-%u", v.scroll);
  titleBand(c, v.title, right, 12);
  for (unsigned r = 0; r < v.rows && r < LOG_ROWS; ++r) {
    const int y = 18 + (int)r * 9;
    c.drawTextClippedSmall(1, y, v.lines[r], true, OLED_MENU_W - 6);   // no row highlight; the scrollbar is the only decoration
  }
  if (v.maxScroll) {               // thumb: bottom = newest
    const int trackY = BODY_Y, trackH = 48;
    const int th = trackH / (int)(v.maxScroll + 1), thumbH = th < 4 ? 4 : th;
    const int pos = (int)(v.maxScroll - v.scroll);
    c.fillRect(127, trackY, 1, trackH, true);
    c.fillRect(126, trackY + (trackH - thumbH) * pos / (int)v.maxScroll, 2, thumbH, true);
  }
}

// ---- Gameplay: HUD in the yellow band (rows 0..15), dithered 128x48 view in the blue body.
// Integer luma (about 0.30 R + 0.59 G + 0.11 B from the RGB565 fields), 0..255.
static inline unsigned luma565(uint16_t p) {
  const unsigned l = (5U * ((p >> 11) & 31U) + 5U * ((p >> 5) & 63U) + 2U * (p & 31U)) >> 1;
  return l > 255U ? 255U : l;
}
// 16x16 blue-noise threshold map (void-and-cluster, ranks 0..255), flash-resident on the device.
static const uint8_t blueNoise16[256] PROGMEM = {
  143,15,159,103,67,7,237,172,125,196,253,140,208,4,41,247,
  202,113,217,35,198,151,80,48,96,161,17,86,222,115,163,79,
  21,66,177,138,240,116,219,29,242,60,183,44,155,57,231,184,
  100,254,3,84,51,19,182,129,203,107,227,132,194,94,25,134,
  207,154,121,221,192,97,158,69,0,146,32,78,8,244,175,50,
  235,38,173,68,145,30,251,216,88,174,249,123,213,148,110,75,
  142,93,18,243,106,204,55,120,40,195,64,166,37,58,199,14,
  118,188,214,45,133,6,170,141,234,98,20,108,238,85,169,226,
  56,152,77,165,233,91,190,73,11,160,209,137,185,2,130,33,
  89,241,24,114,63,215,34,246,112,223,46,71,220,101,252,206,
  10,136,200,179,16,127,150,53,168,82,144,27,156,42,65,162,
  105,228,39,95,255,186,99,205,22,189,250,111,201,180,124,191,
  49,72,167,147,47,76,9,239,122,62,5,90,236,23,81,245,
  117,211,1,218,119,225,164,139,87,178,210,131,54,149,12,157,
  31,176,128,83,26,193,59,36,232,153,43,229,171,102,224,197,
  92,230,52,248,181,135,104,212,13,70,109,28,74,187,126,61
};
// Ordered-dither value for an n-bit Bayer matrix (n=1: 2x2, 2: 4x4, 3: 8x8): interleave (x^y, y) bits, low bits most significant.
static inline unsigned bayerValue(int x, int y, int bits) {
  unsigned v = 0;
  for (int k = 0; k < bits; ++k) {
    const unsigned xb = ((unsigned)x >> k) & 1U, yb = ((unsigned)y >> k) & 1U;
    v = (v << 2) | (((xb ^ yb) << 1) | yb);
  }
  return v;
}
// mode: 0 blue noise, 1 Bayer 8x8, 2 Bayer 4x4, 3 Bayer 2x2, 4 threshold (matches OledDither in render_output.h).
// bias: brightness steps of 16 luma levels; invert flips the result. Mild gamma (average of linear and squared)
// keeps bright sky/grass from clipping to white; threshold mode compares the raw luma.
static inline bool ditherPixelMode(uint16_t p, int x, int y, uint8_t mode, int bias, bool invert) {
  const unsigned l = luma565(p);
  int t = (int)(mode == 4 ? l : (l + ((l * l) >> 8)) >> 1) + bias * 16;
  if (t < 0) t = 0;
  if (t > 255) t = 255;
  bool on;
  switch (mode) {
    case 0: on = (unsigned)t > platformReadByte(blueNoise16 + ((y & 15) << 4) + (x & 15)); break;
    case 1: on = (((unsigned)t + 1U) >> 2) > bayerValue(x, y, 3); break;
    case 3: on = (((unsigned)t + 1U) >> 6) > bayerValue(x, y, 1); break;
    case 4: on = t >= 128; break;
    default: on = (((unsigned)t + 1U) >> 4) > bayerValue(x, y, 2); break;
  }
  return on != invert;
}
// Tone (0..255, mild gamma) plus brightness bias, shared by the error-diffusion path.
static inline int ditherTone(uint16_t p, int bias) {
  const unsigned l = luma565(p);
  int t = (int)((l + ((l * l) >> 8)) >> 1) + bias * 16;
  return t < 0 ? 0 : t > 255 ? 255 : t;
}
// Floyd-Steinberg for one full 128-pixel row. err holds [2][130] int16: row being processed, row below (offset +1 so x-1 is valid).
// Strips arrive top to bottom; a row at or above the previous one starts a new frame and clears the carry.
static inline void fsDiffuseRow(OledMenuCanvas& c, const uint16_t* px, int y, int* lastY, int16_t* err, int bias, bool invert) {
  int16_t* cur = err; int16_t* next = err + 130;
  if (y <= *lastY) { for (int i = 0; i < 260; ++i) err[i] = 0; }
  else for (int i = 0; i < 130; ++i) { cur[i] = next[i]; next[i] = 0; }   // interlaced skips carry two rows down
  *lastY = y;
  for (int x = 0; x < OLED_MENU_W; ++x) {
    const int v = ditherTone(px[x], bias) + cur[x + 1];
    const bool on = v >= 128;
    const int e = v - (on ? 255 : 0);
    cur[x + 2] += (int16_t)(e * 7 / 16);
    next[x] += (int16_t)(e * 3 / 16);
    next[x + 1] += (int16_t)(e * 5 / 16);
    next[x + 2] += (int16_t)(e / 16);
    c.setPixel(x, y, on != invert);
  }
}
static inline bool ditherPixel565(uint16_t p, int x, int y) { return ditherPixelMode(p, x, y, 2, 0, false); }
// Gameplay maps engine rows [crop, crop+48) to canvas rows 16..63 (centre crop keeps the aspect, no squash).
static constexpr int GAME_ROWS = 48;
static inline int gameCropTop(int viewRows) { return (viewRows - GAME_ROWS) / 2; }
static inline void ditherView(OledMenuCanvas& c, const uint16_t* view, int srcStride, int srcRowOffset, int rows, int dstY) {
  for (int y = 0; y < rows; ++y)
    for (int x = 0; x < OLED_MENU_W; ++x)
      c.setPixel(x, dstY + y, ditherPixel565(view[(srcRowOffset + y) * srcStride + x], x, dstY + y));
}
// net = pre-formatted "STA <ip>" or "AP <ip>" (caller alternates every 4 s); slots = slab pool used/total.
// alert (V63be): when set, replaces the network line with an inverted warning, e.g. "FLASH FULL".
struct HudView { int fps; const char* net; int slotsUsed; int slotsTotal; int selectedBlock; const char* blockName; int heapKb; bool lowHeap; const char* alert = nullptr; };
static inline void gameCrosshair(OledMenuCanvas& c) {
  // 9x9 sprite: '.' = leave the scene untouched, '#' = black, 'o' = white.
  static const char* const SPR[9] = {
    "...###...",
    "...#o#...",
    "...#o#...",
    "####o####",
    "#ooooooo#",
    "####o####",
    "...#o#...",
    "...#o#...",
    "...###...",
  };
  const int x0 = OLED_MENU_W / 2 - 4, y0 = BODY_Y + GAME_ROWS / 2 - 4;
  for (int y = 0; y < 9; y++)
    for (int x = 0; x < 9; x++) {
      const char k = SPR[y][x];
      if (k == '#') c.fillRect(x0 + x, y0 + y, 1, 1, false);
      else if (k == 'o') c.fillRect(x0 + x, y0 + y, 1, 1, true);
    }
}
// Yellow HUD band (rows 0..15), Nx6 font, two lines at y=1 and y=9, no separator line (V63bg).
// Inverted boxes (alert rows 0..7, low heap rows 8..15) sit one row above their text and end one row below it.
// Left: network line (STA/AP alternating) and slab slot usage + selected block. Right: fps and heap (heap inverted when low).
static inline void gameHud(OledMenuCanvas& c, const HudView& h) {
  c.fillRect(0, 0, OLED_MENU_W, 16, false);
  char t[32];
  const int RIGHT_W = 40;
  if (h.alert) {
    const int aw = OledMenuCanvas::textWidthSmall(h.alert);
    c.fillRect(0, 0, aw + 4, 8, true);
    c.drawTextClippedSmall(2, 1, h.alert, false, OLED_MENU_W - RIGHT_W - 4);
  } else c.drawTextClippedSmall(2, 1, h.net ? h.net : "", true, OLED_MENU_W - RIGHT_W - 4);
  snprintf(t, sizeof(t), "heap %dK", h.heapKb);
  const int w = OledMenuCanvas::textWidthSmall(t);
  snprintf(t, sizeof(t), "Slot %d/%d [%d] %s", h.slotsUsed, h.slotsTotal, h.selectedBlock, h.blockName ? h.blockName : "");
  c.drawTextClippedSmall(2, 9, t, true, OLED_MENU_W - w - 8);
  snprintf(t, sizeof(t), "%d fps", h.fps);
  c.drawTextClippedSmall(OLED_MENU_W - OledMenuCanvas::textWidthSmall(t) - 2, 1, t, true, RIGHT_W);
  snprintf(t, sizeof(t), "heap %dK", h.heapKb);
  if (h.lowHeap) { c.fillRect(OLED_MENU_W - w - 4, 8, w + 3, 8, true); c.drawTextClippedSmall(OLED_MENU_W - w - 2, 9, t, false, RIGHT_W); }
  else c.drawTextClippedSmall(OLED_MENU_W - w - 2, 9, t, true, RIGHT_W);
}
static inline void renderGameplay(OledMenuCanvas& c, const uint16_t* view, int viewStride, int viewRows, const HudView& h, bool crosshair = true) {
  c.clear();
  ditherView(c, view, viewStride, gameCropTop(viewRows), GAME_ROWS, BODY_Y);
  if (crosshair) gameCrosshair(c);
  gameHud(c, h);
}

// ---- boot splash (V63bq) -------------------------------------------------------------------------------------
// Yellow band: a small isometric grass block and the title; version right-aligned. Body: subtitle, free heap,
// and a blocky terrain skyline along the bottom (grass line on top, dithered dirt below).
struct SplashView { const char* version; int heapKb; const char* target; };
// 15x14 isometric block, one 16-bit mask per row and face (bit 14 = leftmost pixel). Top face solid (brightest),
// left face 50% dither, right face 25% dither (V63br).
static const uint16_t SPLASH_TOP[14] PROGMEM = {0x0080, 0x03E0, 0x0FF8, 0x3FFE, 0x3FFE, 0x0FF8, 0x03E0, 0x0080, 0, 0, 0, 0, 0, 0};
static const uint16_t SPLASH_LEFT[14] PROGMEM = {0, 0, 0, 0, 0x4000, 0x7000, 0x7C00, 0x7F00, 0x7F80, 0x7F80, 0x7F80, 0x1F80, 0x0780, 0x0180};
static const uint16_t SPLASH_RIGHT[14] PROGMEM = {0, 0, 0, 0, 0x0001, 0x0007, 0x001F, 0x007F, 0x007F, 0x007F, 0x007F, 0x007C, 0x0070, 0x0040};
static inline bool splashBit(const uint16_t* t, int x, int y) {
  return x >= 0 && x < 15 && y >= 0 && y < 14 && ((pgm_read_word(&t[y]) >> (14 - x)) & 1U);
}
static void splashBlock(OledMenuCanvas& c, int ox, int oy) {
  for (int y = 0; y < 14; ++y) for (int x = 0; x < 15; ++x) {
    bool on = false;
    // V63br shading: top brightest (solid), left face 50% dither, right face 25% dither.
    if (splashBit(SPLASH_TOP, x, y)) on = true;
    else if (splashBit(SPLASH_LEFT, x, y)) on = ((x + y) & 1) == 0;
    else if (splashBit(SPLASH_RIGHT, x, y)) on = (x & 1) == 0 && (y & 1) == 0;
    if (on) c.setPixel(ox + x, oy + y, true);
  }
}
static void renderSplash(OledMenuCanvas& c, const SplashView& v) {
  c.clear();
  // band (rows 0..15)
  splashBlock(c, 3, 1);
  c.drawTextBig(22, 4, "MINESPCLONE");
  if (v.version) c.drawTextClippedSmall(OLED_MENU_W - OledMenuCanvas::textWidthSmall(v.version) - 2, 5, v.version, true, 40);
  // body
  static const char sub[] = "ESP voxel engine";
  c.drawText((OLED_MENU_W - OledMenuCanvas::textWidth(sub)) / 2, 19, sub);
  char info[32];
  snprintf(info, sizeof info, "%s  %d KB free", v.target ? v.target : "", v.heapKb);
  c.drawTextClippedSmall((OLED_MENU_W - OledMenuCanvas::textWidthSmall(info)) / 2, 30, info, true, OLED_MENU_W);
  // terrain: 16 columns of 8 px, heights in 4 px steps
  static const uint8_t h[16] = {3, 3, 4, 4, 3, 2, 2, 3, 4, 5, 5, 4, 3, 3, 4, 3};
  for (int col = 0; col < 16; ++col) {
    const int top = 63 - h[col] * 4;
    for (int y = top; y < 64; ++y) for (int x = col * 8; x < col * 8 + 8; ++x) {
      const bool grass = y <= top + 1;
      const bool edge = (col > 0 && x == col * 8 && h[col - 1] * 4 < 63 - y + 1 && h[col - 1] < h[col]) ||
                        (col < 15 && x == col * 8 + 7 && h[col + 1] < h[col] && 63 - y + 1 > h[col + 1] * 4);
      c.setPixel(x, y, grass || edge || (y > top + 2 && ((x + y) & 1) == 0));
    }
  }
}

} // namespace deviceOledScreens
