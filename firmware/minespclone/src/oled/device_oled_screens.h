#pragma once
#include "../core/text_copy.h"   // V63ey: literal copies without unaligned loads
// 128x64 1-bit adaptations of the Wi-Fi manager, log viewer and gameplay frame for the two-colour panel:
// rows 0..15 are the yellow band (title in menus, HUD in gameplay, separator at y=15), rows 16..63 are the blue body.
// Pure draw functions over OledMenuCanvas: no globals, so the host preview tool and tests drive them directly.
// Input semantics stay with the existing handlers (wifiManagerHandleInput, menu log scroll); only drawing lives here.
#include "../ui/keyboard_layout.h"
#include "device_oled_menu.h"
#include "../core/platform_flash.h"   // V63dv: fixed texts in flash

namespace deviceOledScreens {
// V63dv: a fixed text kept in flash, copied into one shared buffer right before it is drawn. Use one OLED_P per call
// (a second one in the same expression would overwrite the first).
static char oled_txt[26];
#define OLED_P(s) (platformFlashCopy(oled_txt, sizeof oled_txt, platformFlashP(s)), (const char*)oled_txt)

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
  if (v.state == 2 && v.count) platformSnprintf(right, sizeof(right), "%u found", v.count); else right[0] = 0;
  titleBand(c, OLED_P("WI-FI SCAN"), right, 10);
  if (v.state == 1) {
    char line[24]; platformFlashCopy(line, sizeof line, platformFlashP("Scanning"));
    const unsigned dots = (v.tick / 4) % 4;
    for (unsigned i = 0; i < dots; ++i) textAppend(line, sizeof line, ".");
    c.drawText(8, 24, line, true);
    c.drawTextClippedSmall(8, 36, OLED_P("Please wait"), true, 110);
    c.drawTextClippedSmall(8, 53, OLED_P("OK: cancel"), true, 110);
    return;
  }
  const bool empty = v.state == 3 || !v.count;
  if (empty) c.drawTextClippedSmall(2, 18, v.state == 3 ? OLED_P("Scan failed / timed out") : OLED_P("No networks found"), true, 124);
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
      c.drawTextClipped(2, y + 2, (unsigned)i == v.count ? OLED_P("Scan Again") : OLED_P("Back"), fg, 100);
    }
  }
  if (total > visible) {   // right-edge scroll thumb
    const int trackH = visible * 12, th = trackH * visible / total, thumbH = th < 4 ? 4 : th;
    const int ty = y0 + (trackH - thumbH) * top / maxTop;
    c.fillRect(126, y0, 1, trackH, true); c.fillRect(125, ty, 3, thumbH, true);
  }
}

// ---- Wi-Fi password keyboard. Layout = keyboard_layout.h (V63bw: the TFT arrangement, shared by both displays);
// this function only draws it in 1 bit: title band = network name + page tag, password text with caret, keys.
struct KeyboardView {
  bool upper, numbers, symbols, visible;
  uint8_t sel;         // index into kb::KEYS
  const char* ssid;
  const char* password;
  bool lock = false;   // caps lock (ABC) or symbol-layer lock (SYM)
  uint8_t cursor = 0xFF;   // V63bx: caret position in the password (0xFF or past the end = after the last character)
  bool caretOn = true;     // V63by: blink phase
  bool clearArmed = false; // V63cb: CLR pressed once, shows "OK?"
};

static inline void keyCell(OledMenuCanvas& c, int x, int y, int w, int h, const char* label, bool sel) {
  if (sel) c.fillRect(x, y, w, h, true);
  const int tw = OledMenuCanvas::textWidth(label);
  c.drawText(x + (w - tw) / 2, y + 1, label, !sel);
}

static inline void renderKeyboard(OledMenuCanvas& c, const KeyboardView& k) {
  const uint8_t pg = kb::page(k.numbers, k.symbols);
  c.clear();
  titleBand(c, k.ssid, pg == kb::PAGE_SYM ? OLED_P("SYM") : pg == kb::PAGE_NUM ? OLED_P("123") : (k.upper && k.lock) ? OLED_P("CAPS") : k.upper ? OLED_P("ABC") : OLED_P("abc"), 11);
  const int showIdx = kb::find(kb::SHOW);
  const int textEnd = showIdx >= 0 ? kb::keyAt((uint8_t)showIdx).x - 4 : 124;
  // Password text: no box. Scrolled so the cursor stays visible (the tail while typing at the end).
  char shown[40]; const size_t n = strlen(k.password);
  if (k.visible) snprintf(shown, sizeof(shown), "%s", k.password);
  else { const size_t m = n < sizeof(shown) - 1 ? n : sizeof(shown) - 2; memset(shown, '*', m); shown[m] = 0; }
  const int len = (int)strlen(shown), cur = k.cursor > len ? len : k.cursor, avail = textEnd - 6;
  const int start = kb::windowStart(shown, cur, avail, [](const char* t, int cnt) { return OledMenuCanvas::textWidth(t, cnt); });
  const int ty = kb::OLED_LINES.y[0] + 1;
  // Characters never move for the caret: it sits in the 1 px gap before the character at the cursor, 2 px taller than
  // the text (upwards) so it is not mistaken for '|'.
  c.drawTextClipped(2, ty, shown + start, true, textEnd - 2);
  if (k.caretOn) c.fillRect(1 + OledMenuCanvas::textWidth(shown + start, cur - start), ty - 1, 1, 9, true);
  for (uint8_t i = 0; i < kb::KEY_COUNT; ++i) {
    const kb::Key key = kb::keyAt(i);
    if (!kb::present(key, pg)) continue;
    const int x = key.x, y = kb::OLED_LINES.y[key.line], w = key.w, h = kb::OLED_LINES.h[key.line];
    const bool sel = i == k.sel;
    if (kb::hasIcon(key.kind)) {   // backspace, <- and ->
      if (sel) c.fillRect(x, y, w, h, true);
      kb::drawIcon([&](int sx, int sy, int sw, bool) { c.hline(sx, sy, sw, !sel); }, key.kind, x + w / 2, y + (h - 7) / 2);
      continue;
    }
    if (key.kind == kb::SHIFT) {   // ABC = capitals, 123 = symbol layer (filled on SYM); bar = locked
      const bool active = pg == kb::PAGE_ABC ? k.upper : pg == kb::PAGE_SYM;
      if (sel) c.fillRect(x, y, w, h, true);
      kb::shiftIcon([&](int sx, int sy, int sw, bool on) { c.hline(sx, sy, sw, on ? !sel : sel); }, x + w / 2, y + 1, active, active && k.lock);
      continue;
    }
    char one[2] = {0, 0};
    const char* label = one;
    switch (key.kind) {
      case kb::CHAR: one[0] = kb::charOf(key, pg, k.upper); break;
      case kb::FDEL: label = OLED_P("del"); break;
      case kb::CLR: label = k.clearArmed ? OLED_P("OK?") : OLED_P("CLR"); break;
      case kb::MODE: label = pg == kb::PAGE_ABC ? OLED_P("?123") : OLED_P("abc"); break;
      case kb::SPACE: label = OLED_P("SPACE"); break;
      case kb::BACK: label = OLED_P("BACK"); break;
      case kb::DONE: label = OLED_P("DONE"); break;
      case kb::SHOW: label = k.visible ? OLED_P("HIDE") : OLED_P("SHOW"); break;
    }
    keyCell(c, x, y, w, h, label, sel);
  }
}

// ---- Wi-Fi connect status page.
static inline void renderConnect(OledMenuCanvas& c, int state, const char* ssid) {
  c.clear();
  titleBand(c, OLED_P("WI-FI CONNECT"), nullptr, 14);
  c.drawText(4, 21, state == 1 ? OLED_P("Connecting...") : state == 2 ? OLED_P("Connected!") : OLED_P("Failed"), true);
  c.drawTextClippedSmall(4, 32, ssid, true, 120);
  c.drawTextClippedSmall(4, 42, state == 1 ? OLED_P("Waiting for DHCP") : state == 2 ? OLED_P("Credentials saved") : OLED_P("Settings unchanged"), true, 120);
  c.drawTextClippedSmall(4, 55, OLED_P("OK: return"), true, 120);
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
  if (v.scroll == 0) platformSnprintf(right, sizeof(right), "END"); else platformSnprintf(right, sizeof(right), "-%u", v.scroll);
  titleBand(c, v.title, right, 20);   // V63eo: "Minespclone Vxxyy" in About (was 12)
  for (unsigned r = 0; r < v.rows && r < LOG_ROWS; ++r) {
    const int y = 18 + (int)r * 9;
    c.drawTextClipped(1, y, v.lines[r], true, OLED_MENU_W - 4);   // V63de: Nx7, the TFT viewer's font; no row highlight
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
// V63dx: 4x2 ordered dither, owner's order (V63dy: revised). Each number is a threshold in eighths of the tone range:
// a cell turns on once the tone passes rank/8, so 1s light at 1/8, 3s at 3/8, 5s at 5/8, 7s at 7/8.
//   1 5 7 3        for HDDA / plane (4 wide, 2 tall)
//   7 3 1 5
// Each rank appears twice, so a tile shows 0, 2, 4, 6 or 8 dots (5 levels, switch points centred between them).
// Packed one rank per nibble, cell (col, row) at bit 4 * (row * 4 + col): 1,5,7,3 / 7,3,1,5 -> 0x51373751.
// Vertical sweep uses the transpose (2 wide, 4 tall): rows 1 7 / 5 3 / 7 1 / 3 5.
// Why the transpose (V63gq, owner's design): interlace. HDDA and the plane renderers interlace by row (even rows one
// frame, odd rows the next); V-Sweep draws columns and interlaces by column. Each row of 1 5 7 3 / 7 3 1 5 holds all
// four thresholds, so each row field is a complete 5-level dither on its own and a field drawn at another moment
// (camera turning) still shows the right tone. Read by columns the same matrix splits into {1, 7} and {5, 3}: one
// field would get only the extreme thresholds, the other only the middle ones, and mid tones would comb / shimmer
// between fields. So the matrix's 2-long side always runs along the interlace direction: 4x2 for rows, 2x4 for columns.
static inline unsigned bayer42Value(int col, int row) {
  return (0x51373751U >> ((((unsigned)row & 1U) * 4U + ((unsigned)col & 3U)) * 4U)) & 15U;
}
// mode: 0 blue noise, 2 Bayer 4x4, 3 Bayer 2x2, 4 threshold, 6 Bayer 4x2, 7 Bayer 2x4 (the 4x2 transposed)
// (matches OledDither in render_output.h; V63fj: 1, the 8x8 Bayer, is gone).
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
    case 3: on = (((unsigned)t + 1U) >> 6) > bayerValue(x, y, 1); break;
    case 4: on = t >= 128; break;
    // on once t / 255 passes rank / 8 (rank 7 turns on at tone 224, below the gamma's top tone 254, so white is solid)
    case 6: on = (unsigned)t * 8U > bayer42Value(x, y) * 255U; break;
    case 7: on = (unsigned)t * 8U > bayer42Value(y, x) * 255U; break;   // transposed: x picks the row
    default: on = (((unsigned)t + 1U) >> 4) > bayerValue(x, y, 2); break;
  }
  return on != invert;
}
// V63fj: grey (OLED Special Mode) with the output mode's own dither. A tone falls between two of the 2^bits levels;
// the fraction past the lower one is compared with the mode's threshold at (x, y), so each mode puts its pattern
// between every pair of neighbouring levels: threshold = 4 plain bands at 2 bits, 2x2 Bayer = 4 thresholds between
// levels, 4x4 = 16, 4x2 / 2x4 = 4 (ranks 1, 3, 5, 7 in eighths), blue noise = 256. Threshold compares the raw luma,
// the others the mild gamma, as in ditherPixelMode. (Error diffusion has its own row function.)
static inline unsigned greyThreshold(uint8_t mode, int x, int y) {
  switch (mode) {
    case 0: return platformReadByte(blueNoise16 + ((y & 15) << 4) + (x & 15));
    case 3: return bayerValue(x, y, 1) * 64U + 32U;
    case 4: return 127U;
    case 6: return bayer42Value(x, y) * 32U;
    case 7: return bayer42Value(y, x) * 32U;
    default: return bayerValue(x, y, 2) * 16U + 8U;
  }
}
static inline unsigned greyLevelMode(uint16_t p, int x, int y, uint8_t mode, int bias, unsigned bits) {
  const unsigned l = luma565(p);
  int t = (int)(mode == 4 ? l : (l + ((l * l) >> 8)) >> 1) + bias * 16;
  if (t < 0) t = 0;
  if (t > 255) t = 255;
  const unsigned top = (1U << bits) - 1U, v = (unsigned)t * top;
  unsigned lv = v / 255U;
  if (lv < top && (v % 255U) * 256U / 255U > greyThreshold(mode, x, y)) ++lv;
  return lv;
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
  static const char SPR[9][10] PROGMEM = {   // V63dv: in flash (was 9 RAM strings + a pointer table)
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
      const char k = (char)pgm_read_byte(&SPR[y][x]);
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
  platformSnprintf(t, sizeof(t), "heap %dK", h.heapKb);
  const int w = OledMenuCanvas::textWidthSmall(t);
  platformSnprintf(t, sizeof(t), "Slot %d/%d [%d] %s", h.slotsUsed, h.slotsTotal, h.selectedBlock, h.blockName ? h.blockName : "");
  c.drawTextClippedSmall(2, 9, t, true, OLED_MENU_W - w - 8);
  platformSnprintf(t, sizeof(t), "%d fps", h.fps);
  c.drawTextClippedSmall(OLED_MENU_W - OledMenuCanvas::textWidthSmall(t) - 2, 1, t, true, RIGHT_W);
  platformSnprintf(t, sizeof(t), "heap %dK", h.heapKb);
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
  if (x < 0 || x >= 15 || y < 0 || y >= 14) return false;
  const uint8_t* p = (const uint8_t*)&t[y];   // two byte reads: pgm_read_word faults on the ESP8266 (V63aq, V63cd)
  const uint16_t row = (uint16_t)(pgm_read_byte(p) | (pgm_read_byte(p + 1) << 8));
  return (row >> (14 - x)) & 1U;
}
// V63dd: drawn `scale` times bigger (the About logo uses 2), only rows in [yMin, yMax). The dither is taken on the
// output pixel, so a scaled face keeps the fine 50% / 25% texture instead of growing 2x2 blocks.
static void splashBlockScaled(OledMenuCanvas& c, int ox, int oy, int scale, int yMin, int yMax) {
  for (int Y = 0; Y < 14 * scale; ++Y) {
    const int py = oy + Y;
    if (py < yMin || py >= yMax) continue;
    for (int X = 0; X < 15 * scale; ++X) {
      const int x = X / scale, y = Y / scale, px = ox + X;
      bool on = false;
      // V63br shading: top brightest (solid), left face 50% dither, right face 25% dither.
      if (splashBit(SPLASH_TOP, x, y)) on = true;
      else if (splashBit(SPLASH_LEFT, x, y)) on = ((px + py) & 1) == ((ox + oy) & 1);
      else if (splashBit(SPLASH_RIGHT, x, y)) on = ((px - ox) & 1) == 0 && ((py - oy) & 1) == 0;
      if (on) c.setPixel(px, py, true);
    }
  }
}
static void splashBlock(OledMenuCanvas& c, int ox, int oy) { splashBlockScaled(c, ox, oy, 1, 0, OLED_MENU_H); }
static void renderSplash(OledMenuCanvas& c, const SplashView& v) {
  c.clear();
  // band (rows 0..15)
  splashBlock(c, 3, 1);
  c.drawTextBig(22, 4, OLED_P("MINESPCLONE"));
  if (v.version) c.drawTextClippedSmall(OLED_MENU_W - OledMenuCanvas::textWidthSmall(v.version) - 2, 5, v.version, true, 40);
  // body
  const char* sub = OLED_P("ESP voxel engine");
  c.drawText((OLED_MENU_W - OledMenuCanvas::textWidth(sub)) / 2, 19, sub);
  char info[32];
  platformSnprintf(info, sizeof info, "%s  %d KB free", v.target ? v.target : "", v.heapKb);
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
