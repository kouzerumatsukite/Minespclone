#pragma once
// Adapters for the project's shared variable-width font engine.
// device_oled_menu.h includes fonts.h and provides the portable OLED canvas.

static uint16_t menu_font_tft_background = TFT_BLACK;

static uint16_t menuFontBlend565(uint16_t foreground, uint16_t background, unsigned alpha) {
  if (alpha >= 255U) return foreground;
  if (alpha == 0U) return background;
  const unsigned inv = 255U - alpha;
  const unsigned fr = (foreground >> 11) & 31U;
  const unsigned fg = (foreground >> 5) & 63U;
  const unsigned fb = foreground & 31U;
  const unsigned br = (background >> 11) & 31U;
  const unsigned bg = (background >> 5) & 63U;
  const unsigned bb = background & 31U;
  const unsigned r = (fr * alpha + br * inv + 127U) / 255U;
  const unsigned g = (fg * alpha + bg * inv + 127U) / 255U;
  const unsigned b = (fb * alpha + bb * inv + 127U) / 255U;
  return (uint16_t)((r << 11) | (g << 5) | b);
}

static void menuFontPixelTft(int x, int y, int color, int alpha) {
  if ((unsigned)x >= SCREEN_W || (unsigned)y >= SCREEN_H || alpha <= 0) return;
  const unsigned a = alpha > 255 ? 255U : (unsigned)alpha;
  // The font renderer runs inside menuFontBeginTft()/menuFontEndTft()'s
  // explicit LovyanGFX transaction. Use the transaction-level primitive;
  // drawPixel() is the self-contained high-level API and may nest its own
  // transaction for every individual glyph pixel.
  lcd.writePixel(x, y, menuFontBlend565((uint16_t)color,
                                       menu_font_tft_background, a));

  // The ESP8266 watchdog is serviced by the cooperative scheduler. Dense
  // variable-width text can issue thousands of writePixel() calls inside one
  // menu frame, so periodically yield without ending the surrounding display
  // transaction. This keeps Wi-Fi/system tasks alive during full-screen draws.
  static uint8_t pixelsSinceYield = 0;
  if (++pixelsSinceYield >= 128U) {
    pixelsSinceYield = 0;
    yield();
  }
}

static void menuFontBeginTft(uint16_t background, int clipLeft = 0, int clipRight = SCREEN_W,
                             const struct font_1b8p* font = &font_kouzuNx7) {
  menu_font_tft_background = background;
  font_load(font ? font : &font_kouzuNx7, 1);
  font_setClip(clipLeft, clipRight);
  font_drawfunc(menuFontPixelTft);
  lcd.startWrite();
}

static void menuFontEndTft() {
  font_resetClip();
  lcd.endWrite();
}

static int menuFontTextTftRaw(const char* text, int x, int y, uint16_t foreground) {
  if (!text) return 0;
  return font_text(text, (float)x, (float)y, foreground, 255);
}

static int menuFontCharTftRaw(char ch, int x, int y, uint16_t foreground) {
  return font_draw(ch, (float)x, (float)y, foreground, 255);
}

static int menuFontDrawTft(const char* text, int x, int y, uint16_t foreground,
                           uint16_t background, int clipLeft = 0,
                           int clipRight = SCREEN_W,
                           const struct font_1b8p* font = &font_kouzuNx7) {
  menuFontBeginTft(background, clipLeft, clipRight, font);
  const int width = menuFontTextTftRaw(text, x, y, foreground);
  menuFontEndTft();
  return width;
}

static int menuFontWidth(const char* text) {
  font_load(&font_kouzuNx7, 1);
  return font_width(text);
}
