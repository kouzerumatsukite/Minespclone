// Host mock of the LovyanGFX surface used by the firmware. Pixels land in a 128x128 RGB565 framebuffer
// that tests can inspect.
#pragma once
#include "Arduino.h"
// TFT_* colors (RGB565) as LovyanGFX defines them in the global namespace.
#define TFT_BLACK 0x0000
#define TFT_WHITE 0xFFFF
#define TFT_RED 0xF800
#define TFT_GREEN 0x07E0
#define TFT_BLUE 0x001F
#define TFT_CYAN 0x07FF
#define TFT_YELLOW 0xFFE0
#define TFT_MAGENTA 0xF81F
#define TFT_ORANGE 0xFDA0
#define TFT_NAVY 0x000F
#define TFT_DARKGREY 0x7BEF
#define TFT_LIGHTGREY 0xD69A
#define TFT_GREENYELLOW 0xB7E0
#define TFT_DARKGREEN 0x03E0
#define TFT_MAROON 0x7800
#define TFT_PURPLE 0x780F
#define TFT_OLIVE 0x7BE0
namespace lgfx {
struct BusCfg { int spi_mode = 0, freq_write = 0, freq_read = 0, pin_sclk = 0, pin_mosi = 0, pin_miso = 0, pin_dc = 0, spi_host = 0; };
struct PanelCfg { int pin_cs = 0, pin_rst = 0, pin_busy = 0, panel_width = 0, panel_height = 0, offset_x = 0, offset_y = 0, offset_rotation = 0;
                  bool readable = false, invert = false, rgb_order = false, dlen_16bit = false, bus_shared = false; };
struct Bus_SPI { BusCfg c; BusCfg config() { return c; } void config(const BusCfg& x) { c = x; } };
struct Panel_ST7735S { PanelCfg c; PanelCfg config() { return c; } void config(const PanelCfg& x) { c = x; } void setBus(Bus_SPI*) {} };
struct LGFX_Device {
  static constexpr int W = 128, H = 128;
  uint16_t fb[W * H]; int drawn = 0; bool swap = false;
  LGFX_Device() { memset(fb, 0, sizeof fb); }
  void setPanel(Panel_ST7735S*) {}
  bool init() { return true; }
  void setRotation(int) {} void setSwapBytes(bool b) { swap = b; }
  void startWrite() {} void endWrite() {}
  int width() const { return W; } int height() const { return H; }
  void px(int x, int y, uint16_t c) { if (x >= 0 && y >= 0 && x < W && y < H) { fb[y * W + x] = c; ++drawn; } }
  void writePixel(int x, int y, uint16_t c) { px(x, y, c); }
  void drawPixel(int x, int y, uint16_t c) { px(x, y, c); }
  void fillRect(int x, int y, int w, int h, uint16_t c) { for (int j = 0; j < h; ++j) for (int i = 0; i < w; ++i) px(x + i, y + j, c); }
  void fillScreen(uint16_t c) { fillRect(0, 0, W, H, c); }
  void drawFastHLine(int x, int y, int w, uint16_t c) { fillRect(x, y, w, 1, c); }
  void drawFastVLine(int x, int y, int h, uint16_t c) { fillRect(x, y, 1, h, c); }
  void drawRect(int x, int y, int w, int h, uint16_t c) { drawFastHLine(x, y, w, c); drawFastHLine(x, y + h - 1, w, c); drawFastVLine(x, y, h, c); drawFastVLine(x + w - 1, y, h, c); }
  void pushImage(int x, int y, int w, int h, const uint16_t* d) { for (int j = 0; j < h; ++j) for (int i = 0; i < w; ++i) px(x + i, y + j, d[j * w + i]); }
};
}
