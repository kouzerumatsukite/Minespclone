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
#include "fonts.h"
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

  OledMenuCanvas()
      : pixels(nullptr), pixelContext(nullptr), drawPixelFn(nullptr), clearFn(nullptr) {}
  explicit OledMenuCanvas(uint8_t* framebuffer)
      : pixels(framebuffer), pixelContext(nullptr), drawPixelFn(nullptr), clearFn(nullptr) {}
  void bind(uint8_t* framebuffer) {
    pixels = framebuffer;
    pixelContext = nullptr;
    drawPixelFn = nullptr;
    clearFn = nullptr;
  }
  void bindPixelSink(void* context,
                     void (*drawPixel)(void*, int, int, bool),
                     void (*clearDisplay)(void*)) {
    pixels = nullptr;
    pixelContext = context;
    drawPixelFn = drawPixel;
    clearFn = clearDisplay;
  }
  bool hasTarget() const { return pixels || (pixelContext && drawPixelFn); }

  void clear() {
    if (pixels) memset(pixels, 0, OLED_MENU_FB_SIZE);
    else if (pixelContext && clearFn) clearFn(pixelContext);
  }

  bool pixel(int x, int y) const {
    if (!pixels || (unsigned)x >= OLED_MENU_W || (unsigned)y >= OLED_MENU_H) return false;
    const size_t i = (size_t)(y >> 3) * OLED_MENU_W + (unsigned)x;
    return (pixels[i] & (uint8_t)(1U << (y & 7))) != 0;
  }

  void setPixel(int x, int y, bool on = true) {
    if ((unsigned)x >= OLED_MENU_W || (unsigned)y >= OLED_MENU_H) return;
    if (pixels) {
      const size_t i = (size_t)(y >> 3) * OLED_MENU_W + (unsigned)x;
      const uint8_t mask = (uint8_t)(1U << (y & 7));
      if (on) pixels[i] |= mask;
      else pixels[i] &= (uint8_t)~mask;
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
    for (int py = y0; py < y1; ++py)
      for (int px = x0; px < x1; ++px) setPixel(px, py, on);
  }

  void hline(int x, int y, int w, bool on = true) {
    if (w <= 0 || (unsigned)y >= OLED_MENU_H) return;
    const int x0 = x < 0 ? 0 : x;
    const int x1 = x + w > OLED_MENU_W ? OLED_MENU_W : x + w;
    for (int px = x0; px < x1; ++px) setPixel(px, y, on);
  }

  // Draw through the shared project font engine. Nx7 is variable-width and
  // keeps the OLED's 8-row line rhythm while fitting more text than 6px cells.
  int drawText(int x, int y, const char* text, bool on = true, int maxChars = 21) {
    if (!text || maxChars <= 0) return x;
    font_load(&font_kouzuNx7, 1);
    font_setClip(0, OLED_MENU_W);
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
    const int width = font_text(text, (float)x, (float)y, 0xFFFF, 255);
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
    const int width = font_text(text, (float)x, (float)y, 0xFFFF, 255);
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
    const int width = font_text(text, (float)x, (float)y, 0xFFFF, 255);
    font_resetClip();
    return x + width;
  }

  static int textWidthSmall(const char* text) {
    if (!text || !text[0]) return 0;
    font_load(&font_kouzuNx6, 1);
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
// then either the main-menu HUD or the selected item's two-line description.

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

  if (showDescription) {
    // Description occupies the lower area inside submenus. No HUD is drawn.
    //canvas.hline(0, 39, OLED_MENU_W, true);
    canvas.drawTextMarqueeSmall(OLED_MENU_W - descriptionScrollPx1, 48,
                                description1 ? description1 : "", true);
    canvas.drawTextMarqueeSmall(OLED_MENU_W - descriptionScrollPx2, 56,
                                description2 ? description2 : "", true);
  } else if (showHud) {
    // Main-menu HUD is pinned to the bottom edge; intentionally no divider.
    canvas.drawTextClippedSmall(2, 48, hud1 ? hud1 : "", true, OLED_MENU_W - 4);
    canvas.drawTextClippedSmall(2, 56, hud2 ? hud2 : "", true, OLED_MENU_W - 4);
  }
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
