#pragma once
// Bare-metal HSPI (SPI1) ST7735 128x128 TFT driver + LovyanGFX-compatible facade for nosdk8266.
// Pinout matches firmware/minespclone/device_platform.h: SCK=14, MOSI=13, CS=4, DC=5, RST=16.
#include <Arduino.h>

#define TFT_BLACK   0x0000u
#define TFT_WHITE   0xFFFFu
#define TFT_RED     0xF800u
#define TFT_GREEN   0x07E0u
#define TFT_BLUE    0x001Fu
#define TFT_CYAN    0x07FFu
#define TFT_YELLOW  0xFFE0u
#define TFT_MAGENTA   0xF81Fu
#define TFT_LIGHTGREY 0xD69Au
#define TFT_DARKGREY  0x7BEFu
#define TFT_ORANGE    0xFDA0u
#define TFT_NAVY      0x000Fu
#define TFT_DARKGREEN 0x03E0u
#define TFT_DARKCYAN  0x03EFu
#define TFT_MAROON    0x7800u
#define TFT_PURPLE    0x780Fu
#define TFT_OLIVE     0x7BE0u
#define TFT_GREENYELLOW 0xB7E0u
#define TFT_PINK      0xFE19u
#define TFT_SILVER    0xC618u
#define TFT_GOLD      0xFEA0u
#define TFT_SKYBLUE   0x867Du

namespace lgfx {
namespace v1 {
namespace panel {
struct Panel_ST7735 {
  struct config_t {
    int pin_cs = 4, pin_rst = 16, pin_busy = -1;
    int panel_width = 128, panel_height = 128;
    int offset_x = 0, offset_y = 0, offset_rotation = 0;
    bool readable = false, invert = false, rgb_order = false, dlen_16bit = false, bus_shared = false;
  };
  config_t cfg_;
  config_t config() const { return cfg_; }
  void config(const config_t& c) { cfg_ = c; }
  void setBus(void*) {}
};
struct Panel_SSD1306 {
  struct config_t { int pin_cs = -1, pin_rst = -1, pin_busy = -1, panel_width = 128, panel_height = 64, memory_width = 128, memory_height = 64, offset_x = 0, offset_y = 0, offset_rotation = 0; bool invert = false; };
  config_t cfg_;
  uint8_t* _buf = nullptr;
  config_t config() const { return cfg_; }
  void config(const config_t& c) { cfg_ = c; }
  void setBus(void*) {}
};
}
struct Bus_SPI {
  struct config_t {
    int freq_write = 40000000, freq_read = 16000000, spi_mode = 0;
    int pin_sclk = 14, pin_mosi = 13, pin_miso = -1, pin_dc = 5;
  };
  config_t cfg_;
  config_t config() const { return cfg_; }
  void config(const config_t& c) { cfg_ = c; }
};
struct Bus_I2C {
  struct config_t { int i2c_port = 0, freq_write = 400000, freq_read = 400000, pin_sda = 4, pin_scl = 5, i2c_addr = 0x3C; };
  config_t cfg_;
  config_t config() const { return cfg_; }
  void config(const config_t& c) { cfg_ = c; }
};

// Direct ESP8266 HSPI (SPI1) registers at 0x60000100
static inline volatile uint32_t* hspiReg(uint32_t off) { return (volatile uint32_t*)(0x60000100u + off); }
#define NOSDK_SPI1_CMD    (*lgfx::v1::hspiReg(0x00))
#define NOSDK_SPI1_CTRL   (*lgfx::v1::hspiReg(0x08))
#define NOSDK_SPI1_USER   (*lgfx::v1::hspiReg(0x1C))
#define NOSDK_SPI1_USER1  (*lgfx::v1::hspiReg(0x20))
#define NOSDK_SPI1_CLOCK  (*lgfx::v1::hspiReg(0x14))
#define NOSDK_SPI1_W0     ((volatile uint32_t*)0x60000140u)

class LGFX_Device {
  int pin_cs_ = 4, pin_dc_ = 5, pin_rst_ = 16;
  int w_ = 128, h_ = 128;
  bool swap_bytes_ = false;
  bool is_oled_ = false;

  static inline void hspiWait() { while (NOSDK_SPI1_CMD & (1u << 18)) {} }

  static inline void hspiInit() {
    // Mux GPIO13 (MOSI) and GPIO14 (SCK) to HSPI function 2
    volatile uint32_t* m13 = (volatile uint32_t*)0x60000808u;
    volatile uint32_t* m14 = (volatile uint32_t*)0x6000080Cu;
    *m13 = (*m13 & ~0x1B0u) | (2u << 4);
    *m14 = (*m14 & ~0x1B0u) | (2u << 4);
    // 20 MHz safe HSPI clock (80 MHz / 4)
    NOSDK_SPI1_CLOCK = (0u << 18) | (3u << 12) | (1u << 6) | 3u;
    NOSDK_SPI1_CTRL  = 0u;
    NOSDK_SPI1_USER  = (1u << 27) | (1u << 4) | (1u << 5); // USR_MOSI | CS_SETUP | CS_HOLD
  }

  static inline void hspiWriteByte(uint8_t b) {
    hspiWait();
    NOSDK_SPI1_USER1 = (7u << 17);
    NOSDK_SPI1_W0[0] = b;
    NOSDK_SPI1_CMD = (1u << 18);
  }

  inline void sendCmd(uint8_t cmd) {
    hspiWait();
    GPOC = (1u << pin_dc_);
    hspiWriteByte(cmd);
    hspiWait();
    GPOS = (1u << pin_dc_);
  }

  inline void sendData(uint8_t d) { hspiWriteByte(d); }

public:
  void setPanel(panel::Panel_ST7735* p) {
    is_oled_ = false;
    if (p) { pin_cs_ = p->cfg_.pin_cs; pin_rst_ = p->cfg_.pin_rst; w_ = p->cfg_.panel_width; h_ = p->cfg_.panel_height; }
  }
  void setPanel(panel::Panel_SSD1306* p) {
    is_oled_ = true;
    if (p) { w_ = p->cfg_.panel_width; h_ = p->cfg_.panel_height; }
  }
  bool init() {
    if (is_oled_) return false;
    pinMode(pin_cs_, OUTPUT); digitalWrite(pin_cs_, HIGH);
    pinMode(pin_dc_, OUTPUT); digitalWrite(pin_dc_, HIGH);
    if (pin_rst_ >= 0) {
      pinMode(pin_rst_, OUTPUT);
      digitalWrite(pin_rst_, LOW);  delay(20);
      digitalWrite(pin_rst_, HIGH); delay(120);
    }
    hspiInit();
    startWrite();
    sendCmd(0x01); delay(120); // SWRESET
    sendCmd(0x11); delay(120); // SLPOUT
    sendCmd(0x3A); sendData(0x05); // COLMOD: 16-bit RGB565
    sendCmd(0x36); sendData(0xC8); // MADCTL: 128x128 RGB/BGR
    sendCmd(0x29); delay(20);  // DISPON
    endWrite();
    return true;
  }
  void setRotation(uint8_t r) {
    if (is_oled_) return;
    static const uint8_t mad[4] = { 0xC8, 0xA8, 0x08, 0x68 };
    startWrite(); sendCmd(0x36); sendData(mad[r & 3]); endWrite();
  }
  void setSwapBytes(bool s) { swap_bytes_ = s; }
  void setBrightness(uint8_t) {}
  uint8_t getBrightness() const { return 128; }
  void setAutoDisplay(bool) {}
  void writeCommand(uint8_t) {}
  void invertDisplay(bool inv) { if (!is_oled_) { startWrite(); sendCmd(inv ? 0x21 : 0x20); endWrite(); } }
  void startWrite() { if (!is_oled_) GPOC = (1u << pin_cs_); }
  void endWrite()   { if (!is_oled_) { hspiWait(); GPOS = (1u << pin_cs_); } }
  void setAddrWindow(int x, int y, int w, int h) {
    if (is_oled_) return;
    const uint16_t x0 = (uint16_t)x, x1 = (uint16_t)(x + w - 1);
    const uint16_t y0 = (uint16_t)y, y1 = (uint16_t)(y + h - 1);
    sendCmd(0x2A); sendData(x0 >> 8); sendData(x0 & 0xFF); sendData(x1 >> 8); sendData(x1 & 0xFF);
    sendCmd(0x2B); sendData(y0 >> 8); sendData(y0 & 0xFF); sendData(y1 >> 8); sendData(y1 & 0xFF);
    sendCmd(0x2C);
  }
  void writePixels(const uint16_t* data, uint32_t len, bool swap = false) {
    if (is_oled_ || !data || !len) return;
    const bool do_swap = swap || swap_bytes_;
    uint32_t i = 0;
    while (i < len) {
      uint32_t chunk = len - i;
      if (chunk > 32u) chunk = 32u; // 32 pixels = 64 bytes = full HSPI FIFO
      hspiWait();
      for (uint32_t k = 0; k < chunk; k += 2) {
        uint16_t p0 = data[i + k];
        uint16_t p1 = (k + 1 < chunk) ? data[i + k + 1] : 0;
        if (do_swap) { p0 = (uint16_t)((p0 >> 8) | (p0 << 8)); p1 = (uint16_t)((p1 >> 8) | (p1 << 8)); }
        else { p0 = (uint16_t)((p0 >> 8) | (p0 << 8)); p1 = (uint16_t)((p1 >> 8) | (p1 << 8)); }
        NOSDK_SPI1_W0[k >> 1] = (uint32_t)p0 | ((uint32_t)p1 << 16);
      }
      NOSDK_SPI1_USER1 = ((chunk * 16u - 1u) << 17);
      NOSDK_SPI1_CMD = (1u << 18);
      i += chunk;
    }
  }
  void pushPixels(const uint16_t* data, uint32_t len) { writePixels(data, len, true); }
  void pushImage(int x, int y, int w, int h, const uint16_t* data) {
    startWrite(); setAddrWindow(x, y, w, h); writePixels(data, (uint32_t)(w * h), true); endWrite();
  }
  void fillRect(int x, int y, int w, int h, uint16_t color) {
    if (is_oled_ || w <= 0 || h <= 0) return;
    uint16_t row[32];
    for (int i = 0; i < 32; ++i) row[i] = color;
    uint32_t rem = (uint32_t)w * (uint32_t)h;
    startWrite(); setAddrWindow(x, y, w, h);
    while (rem) { uint32_t n = rem > 32u ? 32u : rem; writePixels(row, n, true); rem -= n; }
    endWrite();
  }
  void fillScreen(uint16_t c) { fillRect(0, 0, w_, h_, c); }
  void clear(uint16_t c = 0) { fillScreen(c); }
  void writePixel(int x, int y, uint16_t c) { if (is_oled_) return; setAddrWindow(x, y, 1, 1); writePixels(&c, 1, true); }
  void drawPixel(int x, int y, uint16_t c) { startWrite(); writePixel(x, y, c); endWrite(); }
  void drawFastHLine(int x, int y, int w, uint16_t c) { fillRect(x, y, w, 1, c); }
  void drawFastVLine(int x, int y, int h, uint16_t c) { fillRect(x, y, 1, h, c); }
  void drawRect(int x, int y, int w, int h, uint16_t c) {
    drawFastHLine(x, y, w, c); drawFastHLine(x, y + h - 1, w, c);
    drawFastVLine(x, y, h, c); drawFastVLine(x + w - 1, y, h, c);
  }
  void display() {}
  void display(int, int, int, int) {}
  int width() const { return w_; }
  int height() const { return h_; }
  void setTextSize(int) {}
  void setTextColor(uint16_t) {}
  void setTextColor(uint16_t, uint16_t) {}
  void setTextWrap(bool) {}
  void setCursor(int, int) {}
  void print(const char*) {}
  void println(const char* = "") {}
  void printf(const char*, ...) {}
};
} // namespace v1
using v1::LGFX_Device;
using v1::Bus_SPI;
using v1::Bus_I2C;
using v1::panel::Panel_ST7735;
using Panel_ST7735S = v1::panel::Panel_ST7735;
using v1::panel::Panel_SSD1306;
} // namespace lgfx
