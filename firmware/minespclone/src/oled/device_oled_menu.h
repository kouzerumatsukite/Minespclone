#pragma once
// Portable 128x64 SSD1306-style 1-bit menu canvas.
// Framebuffer layout matches SSD1306 page addressing: 128 bytes per 8-row page.
#include <stdint.h>
#include <stddef.h>
#include <string.h>

#ifndef CANVAS_WIDTH
#define CANVAS_WIDTH 128
#endif
#ifndef PROGMEM
#define PROGMEM
#endif
#ifndef IRAM_ATTR
#define IRAM_ATTR
#endif
#ifndef pgm_read_byte
#define pgm_read_byte(p) (*(const uint8_t*)(p))
#endif
#ifndef pgm_read_word
#define pgm_read_word(p) (*(const uint16_t*)(p))
#endif
#ifndef pgm_read_word_unaligned
#define pgm_read_word_unaligned(p) (*(const uint16_t*)(p))
#endif
#ifndef pgm_read_dword_unaligned
#define pgm_read_dword_unaligned(p) (*(const uint32_t*)(p))
#endif
#if defined(__GNUC__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wparentheses"
#pragma GCC diagnostic ignored "-Wunused-parameter"
#endif
#define MINESPCLONE_FONT_ASSETS_MINIMAL 1
#include "../ui/fonts.h"
#if defined(__GNUC__)
#pragma GCC diagnostic pop
#endif

// fonts.h keeps a default callback named pixel; all menu draws install a target callback.
inline void pixel(int, int, int, int) {}
class OledMenuCanvas;
static OledMenuCanvas* oledMenuFontCanvas = nullptr;
static bool oledMenuFontOn = true;
static void oledMenuFontPixel(int x, int y, int color, int alpha);

static constexpr int OLED_MENU_W = 128;
static constexpr int OLED_MENU_H = 64;
static constexpr size_t OLED_MENU_FB_SIZE = OLED_MENU_W * OLED_MENU_H / 8;

struct OledMenuItem {
  const char* label;
  const char* value;
};

class OledMenuCanvas {
public:
  // Either a portable SSD1306 page framebuffer or a graphics-library pixel
  // sink. The physical OLED uses the sink so LovyanGFX owns rotation.
  uint8_t* pixels;
  void* pixelContext;
  void (*drawPixelFn)(void*, int, int, bool);
  void (*clearFn)(void*);
  // Page framebuffer rotated 180 degrees (the physical SSD1306 is mounted with setRotation(2)). Logical (x,y)
  // then lives at physical (W-1-x, H-1-y). Only meaningful together with `pixels`.
  bool flip180 = false;
  // V63fx: buffer pages page_lo..page_hi exist (the grey planes 1..3 hold only the game pages, the HUD pages are
  // plane 0's). `pixels` points at page page_lo; writes outside the window are dropped, reads give black.
  uint8_t page_lo = 0, page_hi = (uint8_t)(OLED_MENU_H / 8 - 1);

  OledMenuCanvas()
      : pixels(nullptr), pixelContext(nullptr), drawPixelFn(nullptr), clearFn(nullptr) {}
  explicit OledMenuCanvas(uint8_t* framebuffer)
      : pixels(framebuffer), pixelContext(nullptr), drawPixelFn(nullptr), clearFn(nullptr) {}
  void bind(uint8_t* framebuffer) { bindDirect(framebuffer, false); }
  // Draw straight into an SSD1306 page buffer (byte = 8 vertically stacked pixels, LSB on top). flip=true when
  // the buffer is the rotation-2 panel buffer of the physical display.
  void bindDirect(uint8_t* framebuffer, bool flip) { bindPages(framebuffer, flip, 0, (uint8_t)(OLED_MENU_H / 8 - 1)); }
  // V63fx: a buffer holding only buffer pages lo..hi (128 B each, page lo first).
  void bindPages(uint8_t* framebuffer, bool flip, uint8_t lo, uint8_t hi) {
    flip180 = flip;
    page_lo = lo; page_hi = hi;
    pixels = framebuffer;
    pixelContext = nullptr;
    drawPixelFn = nullptr;
    clearFn = nullptr;
  }
  void bindPixelSink(void* context,
                     void (*drawPixel)(void*, int, int, bool),
                     void (*clearDisplay)(void*)) {
    flip180 = false;
    pixels = nullptr;
    pixelContext = context;
    drawPixelFn = drawPixel;
    clearFn = clearDisplay;
  }
  bool hasTarget() const { return pixels || (pixelContext && drawPixelFn); }
  inline bool pageIn(int page) const { return (unsigned)(page - page_lo) <= (unsigned)(page_hi - page_lo); }
  inline uint8_t* pageRow(int page) const { return pixels + (size_t)(page - page_lo) * OLED_MENU_W; }
  size_t bytes() const { return (size_t)(page_hi - page_lo + 1) * OLED_MENU_W; }

  void clear() {
    if (pixels) memset(pixels, 0, bytes());
    else if (pixelContext && clearFn) clearFn(pixelContext);
  }

  bool pixel(int x, int y) const {
    if (!pixels || (unsigned)x >= OLED_MENU_W || (unsigned)y >= OLED_MENU_H) return false;
    if (flip180) { x = OLED_MENU_W - 1 - x; y = OLED_MENU_H - 1 - y; }
    if (!pageIn(y >> 3)) return false;
    return (pageRow(y >> 3)[x] & (uint8_t)(1U << (y & 7))) != 0;
  }

  void setPixel(int x, int y, bool on = true) {
    if ((unsigned)x >= OLED_MENU_W || (unsigned)y >= OLED_MENU_H) return;
    if (pixels) {
      int px = x, py = y;
      if (flip180) { px = OLED_MENU_W - 1 - x; py = OLED_MENU_H - 1 - y; }
      if (!pageIn(py >> 3)) return;
      uint8_t& b = pageRow(py >> 3)[px];
      const uint8_t mask = (uint8_t)(1U << (py & 7));
      if (on) b |= mask;
      else b &= (uint8_t)~mask;
    } else if (pixelContext && drawPixelFn) {
      drawPixelFn(pixelContext, x, y, on);
    }
  }

  void fillRect(int x, int y, int w, int h, bool on = true) {
    if (w <= 0 || h <= 0) return;
    const int x0 = x < 0 ? 0 : x;
    const int y0 = y < 0 ? 0 : y;
    const int x1 = x + w > OLED_MENU_W ? OLED_MENU_W : x + w;
    const int y1 = y + h > OLED_MENU_H ? OLED_MENU_H : y + h;
    if (x0 >= x1 || y0 >= y1) return;
    if (pixels) {
      // Whole page columns at once: one mask per 8-row page instead of one read-modify-write per pixel.
      int px0 = x0, px1 = x1, py0 = y0, py1 = y1;
      if (flip180) { px0 = OLED_MENU_W - x1; px1 = OLED_MENU_W - x0; py0 = OLED_MENU_H - y1; py1 = OLED_MENU_H - y0; }
      const int pFirst = (py0 >> 3) > page_lo ? (py0 >> 3) : page_lo;
      const int pLast = ((py1 - 1) >> 3) < page_hi ? ((py1 - 1) >> 3) : page_hi;
      for (int page = pFirst; page <= pLast; ++page) {
        const int top = py0 > page * 8 ? py0 : page * 8;
        const int bot = py1 < page * 8 + 8 ? py1 : page * 8 + 8;
        const uint8_t mask = (uint8_t)(((1U << (bot - top)) - 1U) << (top & 7));
        uint8_t* row = pageRow(page);
        if (on) for (int px = px0; px < px1; ++px) row[px] |= mask;
        else for (int px = px0; px < px1; ++px) row[px] &= (uint8_t)~mask;
      }
      return;
    }
    for (int py = y0; py < y1; ++py)
      for (int px = x0; px < x1; ++px) setPixel(px, py, on);
  }

  void hline(int x, int y, int w, bool on = true) {
    if (w <= 0 || (unsigned)y >= OLED_MENU_H) return;
    fillRect(x, y, w, 1, on);
  }

  // ---- Glyph blitter -------------------------------------------------------------------------------------
  // The 1-bit fonts store one byte per column, LSB = top row: exactly the SSD1306 page layout. When the canvas
  // owns a page buffer a glyph column is shifted by (y & 7) and OR-ed into at most two page bytes, instead of
  // calling a pixel callback for every set bit. Same output as font_draw() with an integer origin.
  static inline uint8_t rev8(uint8_t b) {
    b = (uint8_t)((b >> 4) | (b << 4));
    b = (uint8_t)(((b & 0xCC) >> 2) | ((b & 0x33) << 2));
    return (uint8_t)(((b & 0xAA) >> 1) | ((b & 0x55) << 1));
  }
  bool canBlit() const { return pixels && font_bytesize == 1 && font_bitdepth == 1 && font_xstrip == 1; }
  inline void pageOr(int page, int col, uint8_t m, bool on) {
    if (!m || !pageIn(page)) return;
    uint8_t& b = pageRow(page)[col];
    if (on) b |= m; else b &= (uint8_t)~m;
  }
  // Draws one glyph at integer (ox, oy) inside the font clip window; returns its advance like font_draw().
  int blitGlyph(char ch, int ox, int oy, bool on) {
    if (ch < 32 || ch >= 127) return 0;
    const int o = fontReadWord(&font_current.pos[ch - 32]);
    const int l = fontReadWord(&font_current.pos[ch - 31]) - o;
    if (ox + l < font_clipMinX) return l;
    if (ox >= font_clipMaxX) return l;
    const int cmin = font_clipMinX > 0 ? font_clipMinX : 0;
    const int cmax = font_clipMaxX < OLED_MENU_W ? font_clipMaxX : OLED_MENU_W;
    for (int j = 0; j < l; ++j) {
      const int xl = ox + j;
      if (xl < cmin) continue;
      if (xl >= cmax) break;
      const uint8_t b = pgm_read_byte(&font_current.data[o + j]);
      if (!b) continue;
      if (!flip180) {
        const uint16_t v = (uint16_t)((uint16_t)b << (oy & 7));
        pageOr(oy >> 3, xl, (uint8_t)v, on);
        pageOr((oy >> 3) + 1, xl, (uint8_t)(v >> 8), on);
      } else {
        const int r0 = (OLED_MENU_H - 1 - oy) - 7;
        const uint16_t v = (uint16_t)((uint16_t)rev8(b) << (r0 & 7));
        const int col = OLED_MENU_W - 1 - xl;
        pageOr(r0 >> 3, col, (uint8_t)v, on);
        pageOr((r0 >> 3) + 1, col, (uint8_t)(v >> 8), on);
      }
    }
    return l;
  }
  // font_text() equivalent; the font and clip window are already set up by the caller.
  int blitString(const char* text, int x, int y, bool on) {
    int adv = 0;
    const bool inflash = isPointerInFlash(text);
    for (int i = 0, ch; (ch = inflash ? pgm_read_byte(&text[i]) : text[i]); ++i) {
      adv += blitGlyph((char)ch, x + adv, y, on);
      if (x + adv >= font_clipMaxX) break;
    }
    return adv;
  }

  // Draw through the shared project font engine. Nx7 is variable-width and
  // keeps the OLED's 8-row line rhythm while fitting more text than 6px cells.
  int drawText(int x, int y, const char* text, bool on = true, int maxChars = 21) {
    if (!text || maxChars <= 0) return x;
    font_load(&font_kouzuNx7, 1);
    font_setClip(0, OLED_MENU_W);
    if (canBlit()) {
      for (int i = 0; text[i] && i < maxChars; ++i) x += blitGlyph(text[i], x, y, on);
      font_resetClip();
      return x;
    }
    oledMenuFontCanvas = this;
    oledMenuFontOn = on;
    font_drawfunc(oledMenuFontPixel);
    for (int i = 0; text[i] && i < maxChars; ++i)
      x += font_draw(text[i], (float)x, (float)y, 0xFFFF, 255);
    font_resetClip();
    return x;
  }
  int drawTextBig(int x, int y, const char* text, bool on = true, int maxChars = 21) {
    if (!text || maxChars <= 0) return x;
    font_load(&font_kouzuNx8, 1);
    font_setClip(0, OLED_MENU_W);
    if (canBlit()) {
      for (int i = 0; text[i] && i < maxChars; ++i) x += blitGlyph(text[i], x, y, on);
      font_resetClip();
      return x;
    }
    oledMenuFontCanvas = this;
    oledMenuFontOn = on;
    font_drawfunc(oledMenuFontPixel);
    for (int i = 0; text[i] && i < maxChars; ++i)
      x += font_draw(text[i], (float)x, (float)y, 0xFFFF, 255);
    font_resetClip();
    return x;
  }

  int drawTextClipped(int x, int y, const char* text, bool on, int maxWidth) {
    if (!text || maxWidth <= 0) return x;
    font_load(&font_kouzuNx7, 1);
    font_setClip(x, x + maxWidth);
    oledMenuFontCanvas = this;
    oledMenuFontOn = on;
    font_drawfunc(oledMenuFontPixel);
    const int width = canBlit() ? blitString(text, x, y, on) : font_text(text, (float)x, (float)y, 0xFFFF, 255);
    font_resetClip();
    return x + width;
  }

  int drawTextClippedSmall(int x, int y, const char* text, bool on, int maxWidth) {
    if (!text || maxWidth <= 0) return x;
    font_load(&font_kouzuNx6, 1);
    font_setClip(x, x + maxWidth);
    oledMenuFontCanvas = this;
    oledMenuFontOn = on;
    font_drawfunc(oledMenuFontPixel);
    const int width = canBlit() ? blitString(text, x, y, on) : font_text(text, (float)x, (float)y, 0xFFFF, 255);
    font_resetClip();
    return x + width;
  }

  // Draw a moving description line while keeping the viewport fixed to the
  // two-row information area. The text origin may begin beyond the right edge.
  int drawTextMarqueeSmall(int x, int y, const char* text, bool on = true) {
    if (!text || !text[0]) return x;
    font_load(&font_kouzuNx6, 1);
    font_setClip(2, OLED_MENU_W - 2);
    oledMenuFontCanvas = this;
    oledMenuFontOn = on;
    font_drawfunc(oledMenuFontPixel);
    const int width = canBlit() ? blitString(text, x, y, on) : font_text(text, (float)x, (float)y, 0xFFFF, 255);
    font_resetClip();
    return x + width;
  }

  static int textWidthSmall(const char* text) {
    if (!text || !text[0]) return 0;
    font_load(&font_kouzuNx6, 1);
    return font_width(text);
  }

  static int textWidthBig(const char* text) {   // V63bq: for centring drawTextBig
    if (!text || !text[0]) return 0;
    font_load(&font_kouzuNx8, 1);
    return font_width(text);
  }
  static int textWidth(const char* text, int maxChars = 21) {
    if (!text || maxChars <= 0) return 0;
    char limited[64];
    int n = 0;
    while (text[n] && n < maxChars && n < (int)sizeof(limited) - 1) {
      limited[n] = text[n];
      ++n;
    }
    limited[n] = '\0';
    font_load(&font_kouzuNx7, 1);
    return font_width(limited);
  }

};

static void oledMenuFontPixel(int x, int y, int, int alpha) {
  if (oledMenuFontCanvas && alpha >= 128)
    oledMenuFontCanvas->setPixel(x, y, oledMenuFontOn);
}

// Compact 128x64 layout: 16-row yellow title band, two menu rows,
// then the selected item's one-line description (marquee) and a one-line HUD (STA/AP slideshow).

static inline int renderOledMenu(OledMenuCanvas& canvas,
                                 const char* title, const char* pageText,
                                 const OledMenuItem* items, int itemCount,
                                 int cursor,
                                 const char* description1, const char* description2,
                                 const char* hud1, const char* hud2,
                                 int scrollDirection = 1,
                                 bool showDescription = true,
                                 bool showHud = true,
                                 int descriptionScrollPx1 = 0,
                                 int descriptionScrollPx2 = 0) {
  canvas.clear();
  if (!canvas.hasTarget()) return 0;
  if (itemCount < 0) itemCount = 0;
  if (itemCount > 8) itemCount = 8;
  if (cursor < 0) cursor = 0;
  if (itemCount && cursor >= itemCount) cursor = itemCount - 1;
  // The yellow title panel is exactly 16 pixels high. Its separator is
  // deliberately fixed at y=15 to match the physical two-colour OLED.
  canvas.drawTextBig(4, 4, title, true);
  if (pageText && pageText[0]) {
    const int pageWidth = OledMenuCanvas::textWidth(pageText, 8);
    canvas.drawText(OLED_MENU_W - pageWidth - 2, 4, pageText, true, 8);
  }
  canvas.hline(0, 15, OLED_MENU_W, true);

  // Three rows. scrollDirection 0 (a page just opened or returned to) or +1 (moving down): the highlight sits in the
  // middle row; -1 (moving up): on the top row. The list ends clamp it either way.
  int top = 0;
  if (itemCount > 3) {
    top = cursor - (scrollDirection >= 0 ? 1 : 0);
    if (top < 0) top = 0;
    if (top > itemCount - 3) top = itemCount - 3;
  }
  for (int row = 0; row < 3; ++row) {
    const int index = top + row;
    if (index >= itemCount) continue;
    const int y = 18 + row*10;
    const bool selected = index == cursor;
    if (selected) canvas.fillRect(0, y - 1, OLED_MENU_W, 10, true);
    const bool textOn = !selected;
    canvas.drawText(2, y, selected ? ">" : " ", textOn, 1);
    const char* label = items[index].label ? items[index].label : "";
    const char* value = items[index].value;
    const int valueWidth = OledMenuCanvas::textWidth(value, 10);
    const int valueX = value && value[0] ? OLED_MENU_W - 2 - valueWidth : OLED_MENU_W - 2;
    const int labelWidth = (value && value[0]) ? valueX - 11 : OLED_MENU_W - 12;
    canvas.drawTextClipped(9, y, label, textOn, labelWidth);
    if (value && value[0]) canvas.drawTextClipped(valueX, y, value, textOn, OLED_MENU_W - 2 - valueX);
  }

  // V63ao: one description line (marquee) at y=48 with the one-line HUD under it at y=56, on every page.
  if (showDescription) {
    canvas.drawTextMarqueeSmall(OLED_MENU_W - descriptionScrollPx1, 48,
                                description1 ? description1 : "", true);
  }
  if (showHud) {
    canvas.drawTextClippedSmall(2, 56, hud1 ? hud1 : "", true, OLED_MENU_W - 4);
  }
  (void)description2; (void)hud2; (void)descriptionScrollPx2;
  return top;
}

// ---------------------------------------------------------------------------------------------
// Description marquee for the shared menu table (V63w).
// The OLED shows the SAME description text as the TFT menu (menu_tft_descriptions.h, colour codes
// stripped). The text is split at a word boundary into two rows, because the OLED has two 6-px rows.
// A row that fits the 124-px viewport stays put; a longer row scrolls left until its end is visible.
// Timeline for the pair: hold (start) -> scroll 1 px per 30 ms -> hold (end) -> restart.
// ---------------------------------------------------------------------------------------------
static constexpr int OLED_MARQUEE_VIEW_PX = OLED_MENU_W - 4;   // viewport used by drawTextMarqueeSmall (x 2..125)
static constexpr int OLED_MARQUEE_HOME_PX = OLED_MENU_W - 2;   // scroll argument that places the text origin at x=2
static constexpr uint32_t OLED_MARQUEE_STEP_MS = 30;
static constexpr uint32_t OLED_MARQUEE_HOLD_START_MS = 1200;
static constexpr uint32_t OLED_MARQUEE_HOLD_END_MS = 1500;

// Pixels a row of width widthPx must travel before its last character is visible (0 if it fits).
static inline int oledMarqueeOverflowPx(int widthPx) {
  return widthPx > OLED_MARQUEE_VIEW_PX ? widthPx - OLED_MARQUEE_VIEW_PX : 0;
}
// Scroll argument for renderOledMenu(): progress t (0..overflow) -> description scroll px.
static inline int oledMarqueeScrollPx(int t, int widthPx) {
  const int overflow = oledMarqueeOverflowPx(widthPx);
  return OLED_MARQUEE_HOME_PX + (t < overflow ? t : overflow);
}

struct OledMarqueeState {
  uint8_t phase;      // 0 hold at start, 1 scrolling, 2 hold at end
  int t;              // shared progress in pixels
  int maxT;           // longest overflow of the two rows; 0 = nothing moves
  uint32_t phaseMs;   // time the current phase (or last step) began
};
static inline void oledMarqueeReset(OledMarqueeState& s, uint32_t now, int maxT) {
  s.phase = 0; s.t = 0; s.maxT = maxT < 0 ? 0 : maxT; s.phaseMs = now;
}
// Returns true when the visible position changed (the caller redraws).
static inline bool oledMarqueeTick(OledMarqueeState& s, uint32_t now) {
  if (s.maxT <= 0) { s.phaseMs = now; return false; }
  const uint32_t elapsed = (uint32_t)(now - s.phaseMs);
  if (s.phase == 0) {
    if (elapsed < OLED_MARQUEE_HOLD_START_MS) return false;
    s.phase = 1; s.phaseMs = now; return false;
  }
  if (s.phase == 1) {
    const uint32_t steps = elapsed / OLED_MARQUEE_STEP_MS;
    if (!steps) return false;
    s.phaseMs += steps * OLED_MARQUEE_STEP_MS;
    const uint32_t next = (uint32_t)s.t + steps;
    if (next >= (uint32_t)s.maxT) { s.t = s.maxT; s.phase = 2; s.phaseMs = now; }
    else s.t = (int)next;
    return true;
  }
  if (elapsed < OLED_MARQUEE_HOLD_END_MS) return false;
  s.t = 0; s.phase = 0; s.phaseMs = now; return true;
}

// Split plain text into two rows at the space nearest half the total width. Text that fits one row goes
// entirely into row1. Rows are always NUL-terminated (long text is truncated at the buffer size).
static inline void oledMenuSplitDescription(const char* text, char* row1, size_t cap1, char* row2, size_t cap2) {
  if (cap1) row1[0] = 0;
  if (cap2) row2[0] = 0;
  if (!text || !text[0] || cap1 < 2 || cap2 < 2) return;
  const int total = OledMenuCanvas::textWidthSmall(text);
  const size_t len = strlen(text);
  if (total <= OLED_MARQUEE_VIEW_PX) { strncpy(row1, text, cap1 - 1); row1[cap1 - 1] = 0; return; }
  size_t best = 0; int bestDist = 1 << 30;
  char prefix[160];
  for (size_t i = 1; i < len && i < sizeof(prefix); ++i) {
    if (text[i] != ' ') continue;
    memcpy(prefix, text, i); prefix[i] = 0;
    const int w = OledMenuCanvas::textWidthSmall(prefix);
    const int d = w * 2 > total ? w * 2 - total : total - w * 2;
    if (d < bestDist) { bestDist = d; best = i; }
  }
  if (!best) { strncpy(row1, text, cap1 - 1); row1[cap1 - 1] = 0; return; }   // one long word: single row
  size_t n1 = best < cap1 - 1 ? best : cap1 - 1;
  memcpy(row1, text, n1); row1[n1] = 0;
  const char* rest = text + best; while (*rest == ' ') ++rest;
  strncpy(row2, rest, cap2 - 1); row2[cap2 - 1] = 0;
}
