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
};

static inline void keyCell(OledMenuCanvas& c, int x, int y, int w, const char* label, bool sel) {
  if (sel) c.fillRect(x, y, w, 9, true);
  const int tw = OledMenuCanvas::textWidth(label);
  c.drawText(x + (w - tw) / 2, y + 1, label, !sel);
}

// Shift icon: hollow up-arrow, filled when shift is active (centred in a w x 9 cell).
static inline void shiftIcon(OledMenuCanvas& c, int x, int y, int w, bool active, bool sel) {
  if (sel) c.fillRect(x, y, w, 9, true);
  const bool on = !sel;
  const int cx = x + w / 2, top = y + 1;
  for (int i = 0; i < 4; ++i) {                // head: rows widen downwards
    if (active) c.hline(cx - i, top + i, 2 * i + 1, on);
    else { c.setPixel(cx - i, top + i, on); c.setPixel(cx + i, top + i, on); }
  }
  if (!active) c.hline(cx - 3, top + 3, 7, on);
  c.fillRect(cx - 1, top + 4, 3, 3, on);       // stem
  if (!active) c.fillRect(cx, top + 4, 1, 3, !on);
}

static inline void renderKeyboard(OledMenuCanvas& c, const KeyboardView& k) {
  static const char* alpha[3] = {"qwertyuiop", "asdfghjkl", "zxcvbnm"};
  static const char* nums[3] = {"1234567890", "@#$%&-+()", "_!?.,;="};
  static const char* syms[3] = {"\"'*/:<>", "[\\]^`{|}~", ""};
  c.clear();
  titleBand(c, k.ssid, k.symbols ? "SYM" : k.numbers ? "123" : k.upper ? "ABC" : "abc", 11);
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
  if (!k.numbers && !k.symbols) shiftIcon(c, 3, y0 + 18, 16, k.upper, k.row == 2 && k.col == 0);
  else keyCell(c, 1, y0 + 18, 19, k.numbers ? "sym" : "123", k.row == 2 && k.col == 0);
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
    if (v.alert[r]) c.fillRect(0, y - 1, OLED_MENU_W - 4, 9, true);
    c.drawTextClippedSmall(1, y, v.lines[r], !v.alert[r], OLED_MENU_W - 6);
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
// `rgb565View` is the engine's 128-wide viewport; the centre 48 rows are shown (crop keeps the aspect, no squash).
static inline uint8_t luma565(uint16_t p) {
  const unsigned r = ((p >> 11) & 31) * 255 / 31, g = ((p >> 5) & 63) * 255 / 63, b = (p & 31) * 255 / 31;
  return (uint8_t)((r * 77 + g * 150 + b * 29) >> 8);
}
static inline void ditherView(OledMenuCanvas& c, const uint16_t* view, int srcStride, int srcRowOffset, int rows, int dstY) {
  static const uint8_t bayer[4][4] = {{0, 8, 2, 10}, {12, 4, 14, 6}, {3, 11, 1, 9}, {15, 7, 13, 5}};
  for (int y = 0; y < rows; ++y)
    for (int x = 0; x < OLED_MENU_W; ++x) {
      // 1-2-1 vertical blur: the engine's strip/line pattern would otherwise alias into stripes on a 1-bit panel.
      const int ya = srcRowOffset + y;
      const unsigned l = (luma565(view[(ya > 0 ? ya - 1 : ya) * srcStride + x]) +
                          2u * luma565(view[ya * srcStride + x]) +
                          luma565(view[(ya + 1) * srcStride + x])) >> 2;
      // Mild gamma (average of linear and squared) keeps bright sky/grass from clipping to white while dark trees/dirt stay visible.
      const unsigned t = (l + ((l * l) >> 8)) >> 1;
      c.setPixel(x, dstY + y, (t * 16 / 256) > bayer[(dstY + y) & 3][x & 3]);
    }
}
struct HudView { int fps; int selectedBlock; const char* blockName; int heapKb; bool lowHeap; };
static inline void renderGameplay(OledMenuCanvas& c, const uint16_t* view, int viewStride, int viewRows, const HudView& h) {
  c.clear();
  const int rows = 48;
  ditherView(c, view, viewStride, (viewRows - rows) / 2, rows, BODY_Y);
  // Crosshair with a clear halo so it stays visible over the dither.
  const int cx = OLED_MENU_W / 2, cy = BODY_Y + rows / 2;
  c.fillRect(cx - 3, cy - 3, 7, 7, false);
  c.hline(cx - 3, cy, 7, true); c.fillRect(cx, cy - 3, 1, 7, true);
  // Yellow HUD band: line 1 = block + name (Nx7), line 2 = fps and free heap (heap shown inverted when low).
  char t[32];
  snprintf(t, sizeof(t), "[%d] %s", h.selectedBlock, h.blockName ? h.blockName : "");
  c.drawText(4, 0, t, true, 20);
  snprintf(t, sizeof(t), "%d fps", h.fps);
  c.drawText(4, 7, t, true, 10);
  snprintf(t, sizeof(t), "heap %dK", h.heapKb);
  const int w = OledMenuCanvas::textWidth(t, 12);
  if (h.lowHeap) { c.fillRect(OLED_MENU_W - w - 5, 7, w + 4, 8, true); c.drawText(OLED_MENU_W - w - 3, 7, t, false, 12); }
  else c.drawText(OLED_MENU_W - w - 2, 7, t, true, 12);
  c.hline(0, 15, OLED_MENU_W, true);
}

} // namespace deviceOledScreens
