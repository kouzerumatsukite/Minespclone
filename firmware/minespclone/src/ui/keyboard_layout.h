#pragma once
// V63bw: the Wi-Fi password keyboard layout, defined once. Each key has an x position and width, a line (row band),
// a kind, the pages it is on and, for character keys, which character of the page it shows. Both displays are
// 128 px wide, so they share x and width; each display only says where its lines are (y, height). Rendering (TFT
// and OLED), navigation and the action handler all read this table: to redesign the keyboard, edit KEYS (and LINES
// if a band moves) and nothing else. Navigation is spatial (next line, nearest x), so it follows any layout.
// History: spatial navigation first came from a V63k-era branch; V63bv ported it; V63bw made the table the layout;
// V63bx added the password cursor keys (<- -> del on SYM), the backspace icon and per-page keys; V63ca |<- ->|;
// V63cb CLR.
#include <stdint.h>
#include <string.h>
#ifndef PROGMEM
#define PROGMEM
#endif
#ifndef pgm_read_byte
#define pgm_read_byte(p) (*(const uint8_t*)(p))
#endif

namespace kb {
// BKSP = backspace (deletes before the cursor), FDEL = "del" (deletes after it), LEFT/RIGHT move the cursor,
// HOME/END jump to the start/end of the password, CLR empties it (two presses: the first arms it as "OK?").
enum Kind : uint8_t { CHAR = 0, SHIFT, BKSP, MODE, SPACE, BACK, DONE, SHOW, LEFT, RIGHT, FDEL, HOME, END, CLR };
enum Page : uint8_t { PAGE_ABC = 0, PAGE_NUM, PAGE_SYM };
enum PageMask : uint8_t { ON_ABC = 1, ON_NUM = 2, ON_SYM = 4, ON_ALL = 7 };
struct Key { uint8_t x, w, line, kind, index, pages; };   // CHAR: index = character row << 4 | column
static constexpr uint8_t C(uint8_t row, uint8_t col) { return (uint8_t)(row << 4 | col); }

// Line 0 = beside the password field, lines 1..4 = the key block. Order = selection index (0 = 'q', the default).
// `pages` says on which pages a key exists; keys of different pages may share a place (on SYM the third line holds
// the cursor keys |<- <- -> ->| where abc/123 have characters, and "del" sits above backspace where they have l / )).
static const Key KEYS[] PROGMEM = {
  // line 1: first character row
  {4,11,1,CHAR,C(0,0),ON_ALL}, {16,11,1,CHAR,C(0,1),ON_ALL}, {28,11,1,CHAR,C(0,2),ON_ALL}, {40,11,1,CHAR,C(0,3),ON_ALL},
  {52,11,1,CHAR,C(0,4),ON_ALL}, {64,11,1,CHAR,C(0,5),ON_ALL}, {76,11,1,CHAR,C(0,6),ON_ALL}, {88,11,1,CHAR,C(0,7),ON_ALL},
  {100,11,1,CHAR,C(0,8),ON_ALL}, {112,11,1,CHAR,C(0,9),ON_ALL},
  // line 2: second character row (SYM has 6, then CLR and "del" above backspace)
  {10,11,2,CHAR,C(1,0),ON_ALL}, {22,11,2,CHAR,C(1,1),ON_ALL}, {34,11,2,CHAR,C(1,2),ON_ALL}, {46,11,2,CHAR,C(1,3),ON_ALL},
  {58,11,2,CHAR,C(1,4),ON_ALL}, {70,11,2,CHAR,C(1,5),ON_ALL}, {82,11,2,CHAR,C(1,6),ON_ABC|ON_NUM},
  {94,11,2,CHAR,C(1,7),ON_ABC|ON_NUM}, {106,11,2,CHAR,C(1,8),ON_ABC|ON_NUM}, {84,19,2,CLR,0,ON_SYM}, {106,19,2,FDEL,0,ON_SYM},
  // line 3: shift, third character row (abc/123) or the cursor keys (SYM), backspace
  {2,19,3,SHIFT,0,ON_ALL},
  {22,11,3,CHAR,C(2,0),ON_ABC|ON_NUM}, {34,11,3,CHAR,C(2,1),ON_ABC|ON_NUM}, {46,11,3,CHAR,C(2,2),ON_ABC|ON_NUM},
  {58,11,3,CHAR,C(2,3),ON_ABC|ON_NUM}, {70,11,3,CHAR,C(2,4),ON_ABC|ON_NUM}, {82,11,3,CHAR,C(2,5),ON_ABC|ON_NUM},
  {94,11,3,CHAR,C(2,6),ON_ABC|ON_NUM},
  {24,19,3,HOME,0,ON_SYM}, {44,19,3,LEFT,0,ON_SYM}, {64,19,3,RIGHT,0,ON_SYM}, {84,19,3,END,0,ON_SYM},   // 1 px apart, 3 px from shift/backspace
  {106,19,3,BKSP,0,ON_ALL},
  // line 4: actions
  {2,28,4,MODE,0,ON_ALL}, {32,38,4,SPACE,0,ON_ALL}, {72,28,4,BACK,0,ON_ALL}, {102,24,4,DONE,0,ON_ALL},
  // line 0: beside the password
  {98,26,0,SHOW,0,ON_ALL}};
static constexpr uint8_t KEY_COUNT = sizeof(KEYS) / sizeof(KEYS[0]);

struct Lines { uint8_t y[5], h[5]; };
static const Lines TFT_LINES = {{30, 48, 64, 80, 98}, {14, 14, 14, 14, 14}};   // ST7735 128x128
static const Lines OLED_LINES = {{16, 27, 36, 45, 54}, {9, 9, 9, 9, 10}};     // SSD1306 128x64, last band to y=63

// Characters per page. 123 and SYM split the printable punctuation with no duplicates.
static const char* const ROWS[3][3] = {
  {"qwertyuiop", "asdfghjkl", "zxcvbnm"},
  {"1234567890", "@#$%&-+()", "_!?.,;="},
  {"\"'*/:<>[\\]", "^`{|}~", ""}};   // V63bx: [\] moved up to fill SYM's first row

// 16-bit flash read as two byte reads. Never pgm_read_word on the ESP8266 here: it faulted at boot in V63aq and
// again in V63bx (Exception 9 drawing the backspace icon). See menuDatabaseReadU16.
static inline uint16_t readU16(const uint16_t* p) {
  const uint8_t* b = (const uint8_t*)p;
  return (uint16_t)(pgm_read_byte(b) | (pgm_read_byte(b + 1) << 8));
}
static inline Key keyAt(uint8_t i) {
  Key k; const uint8_t* s = (const uint8_t*)&KEYS[i]; uint8_t* d = (uint8_t*)&k;
  for (uint8_t n = 0; n < sizeof(Key); ++n) d[n] = pgm_read_byte(s + n);
  return k;
}
static inline uint8_t page(bool numbers, bool symbols) { return symbols ? PAGE_SYM : numbers ? PAGE_NUM : PAGE_ABC; }
// Character shown on a CHAR key (0 if the page has none there); `upper` capitalises the abc page.
static inline char charOf(const Key& k, uint8_t pg, bool upper) {
  if (k.kind != CHAR) return 0;
  const char* row = ROWS[pg][k.index >> 4]; const uint8_t col = k.index & 15;
  if (col >= strlen(row)) return 0;
  char ch = row[col];
  if (pg == PAGE_ABC && upper && ch >= 'a' && ch <= 'z') ch = (char)(ch - 'a' + 'A');
  return ch;
}
static inline bool present(const Key& k, uint8_t pg) {
  return (k.pages & (1u << pg)) && (k.kind != CHAR || charOf(k, pg, false) != 0);
}
static inline int find(uint8_t kind, uint8_t index = 0) {
  for (uint8_t i = 0; i < KEY_COUNT; ++i) { const Key k = keyAt(i); if (k.kind == kind && k.index == index) return i; }
  return -1;
}
static inline int findChar(uint8_t row, uint8_t col) { return find(CHAR, C(row, col)); }

// One step in direction (dx, dy), each -1/0/+1 (dy > 0 = down), on the given display's lines.
// Up/down: the next line that way with a key on this page, then the key whose centre is nearest in x (a tie keeps the
// character column). Left/right: the nearest key that way on the same line. Keys missing on this page are skipped.
// Only x and the order of the lines matter, so both displays navigate the same way. Returns true if the selection moved.
static inline bool navigate(const Lines& L, uint8_t pg, uint8_t& sel, int dx, int dy) {
  if (sel >= KEY_COUNT) { sel = 0; return true; }
  const Key f = keyAt(sel);
  const int fx = 2 * f.x + f.w, fy = L.y[f.line];   // doubled x centres keep integer maths exact
  int targetY = -1;                                  // vertical: y of the nearest line in that direction with a key
  if (dy) {
    for (uint8_t i = 0; i < KEY_COUNT; ++i) {
      const Key k = keyAt(i);
      const int ky = L.y[k.line];
      if (!present(k, pg) || (ky - fy) * dy <= 0) continue;
      if (targetY < 0 || (ky - targetY) * dy < 0) targetY = ky;
    }
    if (targetY < 0) return false;
  }
  int best = -1, bestCost = 0x7fff;
  for (uint8_t i = 0; i < KEY_COUNT; ++i) {
    if (i == sel) continue;
    const Key k = keyAt(i);
    if (!present(k, pg)) continue;
    const int vx = 2 * k.x + k.w - fx;
    int cost;
    if (dy) { if (L.y[k.line] != targetY) continue; cost = vx < 0 ? -vx : vx; }
    else { if (k.line != f.line || vx * dx <= 0) continue; cost = vx * dx; }
    const bool sameCol = k.kind == CHAR && f.kind == CHAR && (k.index & 15) == (f.index & 15);
    if (cost < bestCost || (cost == bestCost && sameCol)) { bestCost = cost; best = i; }
  }
  if (best < 0) return false;
  sel = (uint8_t)best;
  return true;
}
// After a page switch: if the selected key is not on the new page, select the nearest key (by x) on the same line
// (ties go left); if that line is empty, the default key.
static inline void snap(uint8_t pg, uint8_t& sel) {
  if (sel >= KEY_COUNT) { sel = 0; return; }
  const Key f = keyAt(sel);
  if (present(f, pg)) return;
  const int fx = 2 * f.x + f.w;
  int best = 0, bestCost = 0x7fff;
  for (uint8_t i = 0; i < KEY_COUNT; ++i) {
    const Key k = keyAt(i);
    if (k.line != f.line || !present(k, pg)) continue;
    const int vx = 2 * k.x + k.w - fx, cost = 2 * (vx < 0 ? -vx : vx) + (vx > 0);
    if (cost < bestCost) { bestCost = cost; best = i; }
  }
  sel = (uint8_t)best;
}

// Icons for BKSP, LEFT, RIGHT, HOME and END: 7 rows, bit (w-1-col) set = foreground. Drawn through the same span callback.
static const uint16_t ICON_BKSP[7] PROGMEM = {0x07F, 0x081, 0x129, 0x211, 0x129, 0x081, 0x07F};   // 10 wide
static const uint16_t ICON_LEFT[7] PROGMEM = {0x08, 0x10, 0x20, 0x7F, 0x20, 0x10, 0x08};          // 7 wide
static const uint16_t ICON_RIGHT[7] PROGMEM = {0x08, 0x04, 0x02, 0x7F, 0x02, 0x04, 0x08};         // 7 wide
static const uint16_t ICON_HOME[7] PROGMEM = {0x108, 0x110, 0x120, 0x17F, 0x120, 0x110, 0x108};  // 9 wide: bar, gap, <-
static const uint16_t ICON_END[7] PROGMEM = {0x021, 0x011, 0x009, 0x1FD, 0x009, 0x011, 0x021};   // 9 wide: ->, gap, bar
static inline bool hasIcon(uint8_t kind) { return kind == BKSP || kind == LEFT || kind == RIGHT || kind == HOME || kind == END; }
template <class Span>
static inline void drawIcon(Span span, uint8_t kind, int cx, int top) {
  const uint16_t* rows = kind == BKSP ? ICON_BKSP : kind == LEFT ? ICON_LEFT : kind == RIGHT ? ICON_RIGHT
                       : kind == HOME ? ICON_HOME : ICON_END;
  const int w = kind == BKSP ? 10 : (kind == HOME || kind == END) ? 9 : 7, x0 = cx - w / 2;
  for (int r = 0; r < 7; ++r) {
    const uint16_t bits = readU16(&rows[r]);
    for (int c = 0; c < w;) {
      if (!((bits >> (w - 1 - c)) & 1)) { ++c; continue; }
      int e = c; while (e < w && ((bits >> (w - 1 - e)) & 1)) ++e;
      span(x0 + c, top + r, e - c, true); c = e;
    }
  }
}

// Password editing with a cursor (0..len). Returns false when nothing changed.
static inline bool insertAt(char* buf, size_t cap, uint8_t& cursor, char ch) {
  const size_t n = strlen(buf); if (n + 1 >= cap) return false;
  if (cursor > n) cursor = (uint8_t)n;
  memmove(buf + cursor + 1, buf + cursor, n - cursor + 1); buf[cursor++] = ch; return true;
}
static inline bool eraseAt(char* buf, uint8_t& cursor, bool before) {
  const size_t n = strlen(buf); if (cursor > n) cursor = (uint8_t)n;
  if (before) { if (!cursor) return false; --cursor; } else if (cursor >= n) return false;
  memmove(buf + cursor, buf + cursor + 1, n - cursor); return true;
}
// First character to show so that the text up to the cursor fits `avail` pixels (keeps the tail when the cursor is
// at the end). width(s, n) = pixel width of the first n characters of s.
template <class Width>
static inline int windowStart(const char* s, int cursor, int avail, Width width) {
  int start = 0;
  while (start < cursor && width(s + start, cursor - start) > avail) ++start;
  return start;
}

// Shift icon (both displays): hollow up-arrow, filled when active, a bar underneath when locked. span(x, y, w, on)
// draws a 1-pixel-high run in the foreground (on) or key colour (off). About 7x8 px, centred on cx, from `top`.
template <class Span>
static inline void shiftIcon(Span span, int cx, int top, bool active, bool lock) {
  for (int i = 0; i < 4; ++i) {                 // head: rows widen downwards
    if (active) span(cx - i, top + i, 2 * i + 1, true);
    else { span(cx - i, top + i, 1, true); span(cx + i, top + i, 1, true); }
  }
  if (!active) span(cx - 3, top + 3, 7, true);
  const int stemH = lock ? 2 : 3;               // locked: shorter stem leaves a gap above the bar
  for (int r = 0; r < stemH; ++r) {
    span(cx - 1, top + 4 + r, 3, true);
    if (!active) span(cx, top + 4 + r, 1, false);
  }
  if (lock) span(cx - 3, top + 7, 7, true);
}
}  // namespace kb
