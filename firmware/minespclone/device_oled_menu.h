#pragma once
// Portable 128x64 SSD1306-style 1-bit menu canvas.
// Framebuffer layout matches SSD1306 page addressing: 128 bytes per 8-row page.
#include <stdint.h>
#include <stddef.h>
#include <string.h>

// fonts.h expects these Arduino helpers; provide host equivalents for native UI tests.
#ifndef max
template <typename T> static inline T max(T a, T b) { return a > b ? a : b; }
#endif
#ifndef min
template <typename T> static inline T min(T a, T b) { return a < b ? a : b; }
#endif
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
  uint8_t* pixels;

  OledMenuCanvas() : pixels(nullptr) {}
  explicit OledMenuCanvas(uint8_t* framebuffer) : pixels(framebuffer) {}
  void bind(uint8_t* framebuffer) { pixels = framebuffer; }

  void clear() { if (pixels) memset(pixels, 0, OLED_MENU_FB_SIZE); }

  bool pixel(int x, int y) const {
    if (!pixels || (unsigned)x >= OLED_MENU_W || (unsigned)y >= OLED_MENU_H) return false;
    const size_t i = (size_t)(y >> 3) * OLED_MENU_W + (unsigned)x;
    return (pixels[i] & (uint8_t)(1U << (y & 7))) != 0;
  }

  void setPixel(int x, int y, bool on = true) {
    if (!pixels || (unsigned)x >= OLED_MENU_W || (unsigned)y >= OLED_MENU_H) return;
    const size_t i = (size_t)(y >> 3) * OLED_MENU_W + (unsigned)x;
    const uint8_t mask = (uint8_t)(1U << (y & 7));
    if (on) pixels[i] |= mask;
    else pixels[i] &= (uint8_t)~mask;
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

// Renders the fixed OLED menu contract:
// rows 0-14 title HUD, row 15 separator, two menu rows, separator,
// then two contextual information rows.
// Returns the first visible item index (useful for scrollbar/host tests).
static inline int renderOledMenu(OledMenuCanvas& canvas,
                                 const char* title,
                                 const OledMenuItem* items, int itemCount,
                                 int cursor,
                                 const char* info1, const char* info2) {
  canvas.clear();
  if (!canvas.pixels) return 0;
  if (itemCount < 0) itemCount = 0;
  if (itemCount > 8) itemCount = 8;
  if (cursor < 0) cursor = 0;
  if (itemCount && cursor >= itemCount) cursor = itemCount - 1;

  // The physical OLED's yellow band occupies rows 0-15; only its title and divider light here.
  const int titleWidth = OledMenuCanvas::textWidth(title, 20);
  canvas.drawText((OLED_MENU_W - titleWidth) / 2, 4, title, true, 20);
  canvas.hline(0, 15, OLED_MENU_W, true);

  int top = 0;
  if (itemCount > 2) {
    top = cursor > 0 ? cursor - 1 : 0;
    if (top > itemCount - 2) top = itemCount - 2;
  }

  for (int row = 0; row < 2; ++row) {
    const int index = top + row;
    if (index >= itemCount) continue;
    const int y = row == 0 ? 18 : 29;
    const bool selected = index == cursor;
    if (selected) canvas.fillRect(0, y - 1, OLED_MENU_W, 10, true);

    const bool textOn = !selected; // selected row is black text on a lit blue-band background
    canvas.drawText(2, y, selected ? ">" : " ", textOn, 1);

    const char* label = items[index].label ? items[index].label : "";
    const char* value = items[index].value;
    const int valueWidth = OledMenuCanvas::textWidth(value, 10);
    const int valueX = value && value[0] ? OLED_MENU_W - 2 - valueWidth : OLED_MENU_W - 2;
    const int labelWidth = (value && value[0]) ? valueX - 11 : OLED_MENU_W - 12;
    canvas.drawTextClipped(9, y, label, textOn, labelWidth);
    if (value && value[0]) canvas.drawTextClipped(valueX, y, value, textOn, OLED_MENU_W - 2 - valueX);
  }

  canvas.hline(0, 40, OLED_MENU_W, true);
  canvas.drawTextClipped(3, 44, info1 ? info1 : "", true, OLED_MENU_W - 6);
  canvas.drawTextClipped(3, 54, info2 ? info2 : "", true, OLED_MENU_W - 6);
  return top;
}
