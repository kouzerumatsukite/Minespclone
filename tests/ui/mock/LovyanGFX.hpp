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
struct PanelCfg { int pin_cs = 0, pin_rst = 0, pin_busy = 0, panel_width = 0, panel_height = 0, offset_x = 0, offset_y = 0, offset_rotation = 0,
                  memory_width = 0, memory_height = 0;
                  bool readable = false, invert = false, rgb_order = false, dlen_16bit = false, bus_shared = false; };
struct Bus_SPI { BusCfg c; BusCfg config() { return c; } void config(const BusCfg& x) { c = x; } };
struct Panel_ST7735S { PanelCfg c; PanelCfg config() { return c; } void config(const PanelCfg& x) { c = x; } void setBus(Bus_SPI*) {} };
// V63bs: SSD1306 over I2C, so the auto-detect build compiles on the host. The panel keeps a real 1 KB page buffer
// (byte = (y>>3)*128 + x, bit y&7) that drawPixel() fills, rotated 180 degrees like the device (setRotation(2)).
struct I2cCfg { int freq_write = 0, freq_read = 0, pin_sda = -1, pin_scl = -1, i2c_addr = 0, i2c_port = 0; };
struct Bus_I2C { I2cCfg c; I2cCfg config() { return c; } void config(const I2cCfg& x) { c = x; } };
struct Panel_SSD1306 { PanelCfg c; Bus_I2C* bus = nullptr; uint8_t* _buf = nullptr; uint8_t store[1024] = {};
  Panel_SSD1306() { _buf = store; }
  PanelCfg config() { return c; } void config(const PanelCfg& x) { c = x; } void setBus(Bus_I2C* b) { bus = b; } };
struct LGFX_Device {
  static constexpr int W = 128, H = 128;
  uint16_t fb[W * H]; int drawn = 0; bool swap = false;
  LGFX_Device() { memset(fb, 0, sizeof fb); }
  uint8_t* page = nullptr; int rot = 0; int inits = 0; int displays = 0;
  long bus_ops = 0;                                    // V63bs: every call that would touch the panel's bus
  static bool g_ssd1306_present;                       // what init() reports for an SSD1306 panel
  void setPanel(Panel_ST7735S*) {}
  void setPanel(Panel_SSD1306* p) { page = p->_buf; }
  bool init() { ++inits; ++bus_ops; return page ? g_ssd1306_present : true; }
  void setRotation(int r) { rot = r; ++bus_ops; } void setSwapBytes(bool b) { swap = b; }
  void setAutoDisplay(bool) {}
  // V63dz: contrast (SSD1306 0x81) and, per display() call, the contrast in effect and the first page byte sent.
  uint8_t bright = 0xCF; uint8_t bright_at[256] = {}; uint8_t first_at[256] = {};
  void setBrightness(uint8_t b) { bright = b; brightness_cfg = b; ++bus_ops; }
  uint8_t brightness_cfg = 127;                        // V63el: LGFX_Device::getBrightness()
  uint8_t getBrightness() const { return brightness_cfg; }
  // V63ea: SSD1306 commands; 0x81 x sets `bright` like the panel's contrast. cmds keeps the last 256 bytes sent.
  uint8_t cmds[256] = {}; int ncmds = 0; bool contrast_next = false;
  int cmd_disp[256] = {};                              // V63et: displays so far when each command was written
  void writeCommand(uint8_t c) { cmd_disp[ncmds & 255] = displays; cmds[ncmds++ & 255] = c; ++bus_ops; if (contrast_next) { bright = c; contrast_next = false; } else if (c == 0x81) contrast_next = true; }
  void noteDisplay() { bright_at[displays & 255] = bright; first_at[displays & 255] = page ? page[0] : 0; ++displays; ++bus_ops; }
  void display() { noteDisplay(); }
  int disp_y[256] = {}, disp_h[256] = {};               // V63et: band of each display(x, y, w, h)
  void display(int, int y, int, int h) { disp_y[displays & 255] = y; disp_h[displays & 255] = h; noteDisplay(); }
  void startWrite() { ++bus_ops; } void endWrite() { ++bus_ops; }
  int width() const { return W; } int height() const { return H; }
  void px(int x, int y, uint16_t c) {
    ++bus_ops;
    if (page) {                                        // 128x64 1-bit page buffer
      if (x < 0 || y < 0 || x >= 128 || y >= 64) return;
      if (rot == 2) { x = 127 - x; y = 63 - y; }
      if (c) page[(y >> 3) * 128 + x] |= (uint8_t)(1u << (y & 7)); else page[(y >> 3) * 128 + x] &= (uint8_t)~(1u << (y & 7));
      ++drawn; return;
    }
    if (x >= 0 && y >= 0 && x < W && y < H) { fb[y * W + x] = c; ++drawn; } }
  void writePixel(int x, int y, uint16_t c) { px(x, y, c); }
  void drawPixel(int x, int y, uint16_t c) { px(x, y, c); }
  void fillRect(int x, int y, int w, int h, uint16_t c) { for (int j = 0; j < h; ++j) for (int i = 0; i < w; ++i) px(x + i, y + j, c); }
  void fillScreen(uint16_t c) { fillRect(0, 0, W, H, c); }
  void drawFastHLine(int x, int y, int w, uint16_t c) { fillRect(x, y, w, 1, c); }
  void drawFastVLine(int x, int y, int h, uint16_t c) { fillRect(x, y, 1, h, c); }
  void drawRect(int x, int y, int w, int h, uint16_t c) { drawFastHLine(x, y, w, c); drawFastHLine(x, y + h - 1, w, c); drawFastVLine(x, y, h, c); drawFastVLine(x + w - 1, y, h, c); }
  void pushImage(int x, int y, int w, int h, const uint16_t* d) { for (int j = 0; j < h; ++j) for (int i = 0; i < w; ++i) px(x + i, y + j, d[j * w + i]); }
  // V64ap: platformLcdPixels() draws game pixels with setWindow + writePixels (row-major inside the window).
  int win_x0 = 0, win_y0 = 0, win_x1 = 0, win_y1 = 0;
  void setWindow(int xs, int ys, int xe, int ye) { win_x0 = xs; win_y0 = ys; win_x1 = xe; win_y1 = ye; ++bus_ops; }
  void writePixels(const uint16_t* d, int32_t len, bool) {
    const int w = win_x1 - win_x0 + 1;
    for (int32_t k = 0; k < len && w > 0; ++k) px(win_x0 + (int)(k % w), win_y0 + (int)(k / w), d[k]);
  }
};
inline bool LGFX_Device::g_ssd1306_present = true;
}
