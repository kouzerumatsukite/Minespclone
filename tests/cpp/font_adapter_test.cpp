#include <cassert>
#include <cstdint>
#include <cstdio>
#include <algorithm>

// Arduino cores commonly make these overloads visible to unqualified calls.
// Keep this regression setup before device_oled_menu.h is included.
using std::max;
using std::min;

static constexpr int SCREEN_W = 128;
static constexpr int SCREEN_H = 128;
static constexpr uint16_t TFT_BLACK = 0x0000;

struct MockLcd {
  uint16_t pixels[SCREEN_H][SCREEN_W] = {};
  unsigned begins = 0;
  unsigned ends = 0;
  unsigned writePixels = 0;
  unsigned drawPixels = 0;
  void startWrite() { ++begins; }
  void endWrite() { ++ends; }
  void writePixel(int x, int y, uint16_t color) {
    ++writePixels;
    if ((unsigned)x < SCREEN_W && (unsigned)y < SCREEN_H) pixels[y][x] = color;
  }
  void drawPixel(int x, int y, uint16_t color) {
    ++drawPixels;
    if ((unsigned)x < SCREEN_W && (unsigned)y < SCREEN_H) pixels[y][x] = color;
  }
};

static MockLcd lcd;
static void platformYield() {}
#include "../../firmware/minespclone/src/oled/device_oled_menu.h"
#include "../../firmware/minespclone/src/ui/device_font.h"

int main() {
  // The active position table remains 4-byte aligned from V61p.3. Verify
  // the byte-wise flash reader reconstructs representative little-endian
  // offsets exactly, including entries around the former crash glyphs.
  assert((reinterpret_cast<uintptr_t>(font_kouzuNx7_pos) & 3u) == 0u);
  assert(fontReadWord(&font_kouzuNx7_pos[0]) == font_kouzuNx7_pos[0]);
  assert(fontReadWord(&font_kouzuNx7_pos[45]) == font_kouzuNx7_pos[45]);
  assert(fontReadWord(&font_kouzuNx7_pos[46]) == font_kouzuNx7_pos[46]);
  assert(fontReadWord(&font_kouzuNx7_pos[95]) == font_kouzuNx7_pos[95]);

  const int narrow = menuFontWidth("iii");
  const int wide = menuFontWidth("WWW");
  assert(narrow < wide);
  assert(menuFontWidth("STA 192.168.1.100") <= 120);
  assert(menuFontWidth("AP 192.168.4.1 WS:12 FREE:120K") <= 123);

  // Clip-boundary helper must compile with std::min/max visible and preserve
  // the original [0, CANVAS_WIDTH] clipping behavior.
  font_setClip(-8, 200);
  assert(font_clipMinX == 0 && font_clipMaxX == SCREEN_W);
  font_setClip(12, 80);
  assert(font_clipMinX == 12 && font_clipMaxX == 80);
  font_setClip(-5, 64);
  assert(font_clipMinX == 0 && font_clipMaxX == 64);
  font_resetClip();
  assert(font_clipMinX == 0 && font_clipMaxX == SCREEN_W);

  const int advance = menuFontDrawTft("Menu", 4, 8, 0xFFFF, TFT_BLACK, 4, 124);
  assert(advance > 0);
  assert(lcd.begins == 1 && lcd.ends == 1);
  assert(lcd.writePixels > 0 && lcd.drawPixels == 0);
  bool ink = false;
  for (int y = 8; y < 15; ++y)
    for (int x = 4; x < 124; ++x)
      ink |= lcd.pixels[y][x] != TFT_BLACK;
  assert(ink);

  for (int y = 0; y < SCREEN_H; ++y)
    for (int x = 0; x < SCREEN_W; ++x)
      lcd.pixels[y][x] = TFT_BLACK;
  menuFontDrawTft("WWWW", 10, 20, 0xFFFF, TFT_BLACK, 10, 22);
  for (int y = 20; y < 27; ++y)
    for (int x = 22; x < SCREEN_W; ++x)
      assert(lcd.pixels[y][x] == TFT_BLACK);

  menuFontBeginTft(TFT_BLACK, 0, SCREEN_W);
  const int charAdvance = menuFontCharTftRaw('A', 30, 30, 0xFFFF);
  menuFontEndTft();
  assert(charAdvance > 0);

  menu_font_tft_background = TFT_BLACK;
  menuFontPixelTft(40, 40, 0xFFFF, 128);
  assert(lcd.pixels[40][40] != TFT_BLACK);
  assert(lcd.drawPixels == 0);
  puts("font_adapter_test: PASS (byte-wise flash offsets, variable-width glyphs, RGB565 output, clipping, writePixel transaction path)");
  return 0;
}
