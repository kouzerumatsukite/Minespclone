#pragma once
// 128x64 1-bit adaptations of the Wi-Fi manager, log viewer and gameplay frame.
// Pure draw functions over OledMenuCanvas: no globals, so the host preview tool and tests drive them directly.
// Input semantics stay with the existing handlers (wifiManagerHandleInput, menu log scroll); only drawing lives here.
#include "device_oled_menu.h"

namespace deviceOledScreens {

static inline void invertBand(OledMenuCanvas& c, int y, int h) { c.fillRect(0, y, OLED_MENU_W, h, true); }

// Title band: inverted 9 px strip with small text, optional right-aligned text.
static inline void header(OledMenuCanvas& c, const char* left, const char* right) {
  invertBand(c, 0, 9);
  c.drawTextClippedSmall(2, 2, left, false, right ? 80 : 124);
  if (right && right[0]) {
    const int w = OledMenuCanvas::textWidthSmall(right);
    c.drawTextClippedSmall(OLED_MENU_W - 2 - w, 2, right, false, w + 1);
  }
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

// ---- Wi-Fi scan list: 5 rows of 9 px under the header, hint line at the bottom.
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
  header(c, "WI-FI SCAN", right);
  if (v.state == 1) {
    char dots[5] = "....";
    dots[(v.tick / 4) % 4 + 0] = 0;
    char line[24]; snprintf(line, sizeof(line), "Scanning%s", dots);
    c.drawText(8, 22, line, true);
    c.drawTextClippedSmall(8, 34, "Please wait", true, 110);
    c.hline(0, 55, OLED_MENU_W, true);
    c.drawTextClippedSmall(2, 57, "OK: cancel", true, 124);
    return;
  }
  if (v.state == 3 || !v.count) {
    c.drawTextClippedSmall(2, 11, v.state == 3 ? "Scan failed / timed out" : "No networks found", true, 124);
  }
  const int total = (int)v.count + 2, visible = (v.state == 3 || !v.count) ? 4 : 5;
  const int y0 = (v.state == 3 || !v.count) ? 19 : 10;
  int top = v.cursor - visible + 1; if (top < 0) top = 0;
  const int maxTop = total > visible ? total - visible : 0; if (top > maxTop) top = maxTop;
  for (int r = 0; r < visible && top + r < total; ++r) {
    const int i = top + r, y = y0 + r * 9;
    const bool sel = i == v.cursor;
    if (sel) c.fillRect(0, y, OLED_MENU_W - 4, 9, true);
    const bool fg = !sel;
    if ((unsigned)i < v.count) {
      c.drawTextClipped(2, y + 1, v.ssids[i], fg, 88);
      if (v.locked[i]) lockIcon(c, 93, y + 1, fg);
      rssiBars(c, 104, y + 7, v.rssi[i], fg);
    } else {
      c.drawTextClipped(2, y + 1, (unsigned)i == v.count ? "Scan Again" : "Back", fg, 100);
    }
  }
  if (total > visible) {   // right-edge scroll thumb
    const int trackH = visible * 9, thumbH = trackH * visible / total < 4 ? 4 : trackH * visible / total;
    const int ty = y0 + (trackH - thumbH) * top / maxTop;
    c.fillRect(126, y0, 1, trackH, true); c.fillRect(125, ty, 3, thumbH, true);
  }
}

// ---- Wi-Fi password keyboard. Same grid/columns as deviceUiKeyboard so wifiManagerKeyboardAction is untouched.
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

static inline void renderKeyboard(OledMenuCanvas& c, const KeyboardView& k) {
  static const char* alpha[3] = {"qwertyuiop", "asdfghjkl", "zxcvbnm"};
  static const char* nums[3] = {"1234567890", "@#$%&-+()", "_!?.,;="};
  static const char* syms[3] = {"\"'*/:<>", "[\\]^`{|}~", ""};
  c.clear();
  // Header: network name; right side shows the active page.
  header(c, k.ssid, k.symbols ? "SYM" : k.numbers ? "123" : k.upper ? "ABC" : "abc");
  // Password field (inverted outline box), keeps the tail so the cursor end stays visible.
  c.fillRect(0, 10, OLED_MENU_W, 10, true); c.fillRect(1, 11, OLED_MENU_W - 2, 8, false);
  char shown[40]; const size_t n = strlen(k.password);
  if (k.visible) snprintf(shown, sizeof(shown), "%s", k.password);
  else { const size_t m = n < sizeof(shown) - 1 ? n : sizeof(shown) - 2; memset(shown, '*', m); shown[m] = 0; }
  int start = 0; while (start < (int)strlen(shown) && OledMenuCanvas::textWidth(shown + start, 40) > 112) ++start;
  const int endX = c.drawTextClipped(3, 12, shown + start, true, 118);
  c.fillRect(endX + 1, 12, 1, 6, true);          // caret
  // Key grid: 10 columns x 11 px, rows 9 px apart.
  const int pitch = 11, x0 = 9, y0 = 22;
  const char* rows[3] = {
    k.symbols ? syms[0] : k.numbers ? nums[0] : alpha[0],
    k.symbols ? syms[1] : k.numbers ? nums[1] : alpha[1],
    k.symbols ? syms[2] : k.numbers ? nums[2] : alpha[2]};
  for (int r = 0; r < 2; ++r) {
    const int len = (int)strlen(rows[r]);
    for (int i = 0; i < len; ++i) {
      char ch[2] = {rows[r][i], 0};
      if (!k.symbols && !k.numbers && k.upper) ch[0] = (char)(ch[0] - 'a' + 'A');
      keyCell(c, x0 + i * pitch, y0 + r * 9, pitch - 1, ch, k.row == r && k.col == i);
    }
  }
  // Row 1 ends with DEL at col 9; row 2 has left/right mode keys around up to 7 characters.
  keyCell(c, x0 + 9 * pitch - 1, y0 + 9, pitch + 1, "<", k.row == 1 && k.col == 9);
  const char* leftKey = (!k.numbers && !k.symbols) ? "^" : k.numbers ? "#+" : "12";
  const char* rightKey = (k.numbers || k.symbols) ? "ab" : "12";
  keyCell(c, 0, y0 + 18, 17, leftKey, k.row == 2 && k.col == 0);
  const int len2 = (int)strlen(rows[2]);
  for (int i = 0; i < len2; ++i) {
    char ch[2] = {rows[2][i], 0};
    if (!k.symbols && !k.numbers && k.upper) ch[0] = (char)(ch[0] - 'a' + 'A');
    keyCell(c, 18 + i * 10, y0 + 18, 9, ch, k.row == 2 && k.col == i + 1);
  }
  keyCell(c, 110, y0 + 18, 17, rightKey, k.row == 2 && k.col == 8);
  // Action row: BACK / SPACE / SHOW|HIDE / JOIN.
  static const char* acts[4] = {"BACK", "SPACE", nullptr, "JOIN"};
  static const int ax[4] = {0, 32, 66, 100}, aw[4] = {30, 32, 32, 28};
  for (int i = 0; i < 4; ++i)
    keyCell(c, ax[i], y0 + 27 - 0, aw[i], i == 2 ? (k.visible ? "HIDE" : "SHOW") : acts[i], k.row == 3 && k.col == i);
}

// ---- Wi-Fi connect status page.
static inline void renderConnect(OledMenuCanvas& c, int state, const char* ssid) {
  c.clear();
  header(c, "WI-FI CONNECT", nullptr);
  c.drawText(4, 16, state == 1 ? "Connecting..." : state == 2 ? "Connected!" : "Failed", true);
  c.drawTextClippedSmall(4, 28, ssid, true, 120);
  c.drawTextClippedSmall(4, 38, state == 1 ? "Waiting for DHCP" : state == 2 ? "Credentials saved" : "Settings unchanged", true, 120);
  c.hline(0, 55, OLED_MENU_W, true);
  c.drawTextClippedSmall(2, 57, "OK: return", true, 124);
}

// ---- Log viewer: 6 lines of up to 24 console columns. Alert lines are drawn inverted.
// A window of already-fetched rows (what MenuConsole::windowChar gives the device): lines[r] is row r, alert[r] marks red rows.
struct LogWindow {
  const char* title;       // "LIVE" or a file name
  unsigned scroll;         // lines above the newest (0 = following)
  unsigned maxScroll;      // largest scroll value (history rows - visible rows)
  unsigned rows;           // normally 6
  const char (*lines)[28];
  const bool* alert;
};

static inline void renderLogWindow(OledMenuCanvas& c, const LogWindow& v) {
  c.clear();
  char right[16];
  if (v.scroll == 0) snprintf(right, sizeof(right), "END"); else snprintf(right, sizeof(right), "-%u", v.scroll);
  header(c, v.title, right);
  for (unsigned r = 0; r < v.rows && r < 6; ++r) {
    const int y = 11 + (int)r * 9;
    if (v.alert[r]) c.fillRect(0, y - 2, OLED_MENU_W - 4, 9, true);
    c.drawTextClippedSmall(1, y, v.lines[r], !v.alert[r], OLED_MENU_W - 6);
  }
  if (v.maxScroll) {               // thumb: bottom = newest
    const int trackY = 10, trackH = 54;
    const int thumbH = trackH / (int)(v.maxScroll + 1) < 4 ? 4 : trackH / (int)(v.maxScroll + 1);
    const int pos = (int)(v.maxScroll - v.scroll);
    c.fillRect(127, trackY, 1, trackH, true);
    c.fillRect(126, trackY + (trackH - thumbH) * pos / (int)v.maxScroll, 2, thumbH, true);
  }
}

// ---- Gameplay: 128x56 dithered view + 8 px HUD strip.
// `rgb565View` is the engine's 128-wide viewport; `srcRowOffset` picks which 56 rows are shown (centre crop keeps aspect).
static inline uint8_t luma565(uint16_t p) {
  const unsigned r = ((p >> 11) & 31) * 255 / 31, g = ((p >> 5) & 63) * 255 / 63, b = (p & 31) * 255 / 31;
  return (uint8_t)((r * 77 + g * 150 + b * 29) >> 8);
}
static inline void ditherView(OledMenuCanvas& c, const uint16_t* rgb565View, int srcStride, int srcRowOffset, int rows) {
  static const uint8_t bayer[4][4] = {{0, 8, 2, 10}, {12, 4, 14, 6}, {3, 11, 1, 9}, {15, 7, 13, 5}};
  for (int y = 0; y < rows; ++y)
    for (int x = 0; x < OLED_MENU_W; ++x) {
      // 1-2-1 vertical blur: the engine's strip/line pattern would otherwise alias into stripes on a 1-bit panel.
      const int ya = srcRowOffset + y;
      const unsigned l = (luma565(rgb565View[(ya > 0 ? ya - 1 : ya) * srcStride + x]) +
                          2u * luma565(rgb565View[ya * srcStride + x]) +
                          luma565(rgb565View[(ya + 1) * srcStride + x])) >> 2;
      // Mild gamma (average of linear and squared) keeps bright sky/grass from clipping to white while keeping dark trees and dirt visible.
      const unsigned t = (l + ((l * l) >> 8)) >> 1;
      c.setPixel(x, y, (t * 16 / 256) > bayer[y & 3][x & 3]);
    }
}
struct HudView { int fps; int selectedBlock; const char* blockName; int heapKb; bool lowHeap; };
static inline void renderGameplay(OledMenuCanvas& c, const uint16_t* view, int viewStride, int viewRows, const HudView& h) {
  c.clear();
  const int rows = 56;
  ditherView(c, view, viewStride, (viewRows - rows) / 2, rows);
  // Crosshair with a 1 px clear halo so it stays visible over dither.
  const int cx = OLED_MENU_W / 2, cy = rows / 2;
  c.fillRect(cx - 3, cy - 3, 7, 7, false);
  c.hline(cx - 3, cy, 7, true); c.fillRect(cx, cy - 3, 1, 7, true);
  // HUD strip.
  c.fillRect(0, rows, OLED_MENU_W, 8, false);
  c.hline(0, rows, OLED_MENU_W, true);
  char t[32]; snprintf(t, sizeof(t), "%dfps", h.fps);
  c.drawTextClippedSmall(1, rows + 2, t, true, 34);
  snprintf(t, sizeof(t), "[%d] %s", h.selectedBlock, h.blockName ? h.blockName : "");
  c.drawTextClippedSmall(36, rows + 2, t, true, 60);
  snprintf(t, sizeof(t), "%dK", h.heapKb);
  const int w = OledMenuCanvas::textWidthSmall(t);
  if (h.lowHeap) { c.fillRect(OLED_MENU_W - w - 4, rows + 1, w + 4, 7, true); c.drawTextClippedSmall(OLED_MENU_W - w - 2, rows + 2, t, false, w + 1); }
  else c.drawTextClippedSmall(OLED_MENU_W - w - 1, rows + 2, t, true, w + 1);
}

} // namespace deviceOledScreens
