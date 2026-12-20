#pragma once
// Bare-metal classic ESP32 LovyanGFX shim for Minespclone offline rendering.
// - ST7735 TFT via hardware VSPI (SPI3 @ 0x3FF65000, polled, zero FreeRTOS/IDF)
// - SSD1306 OLED via open-drain GPIO bit-bang I2C (SDA/SCL on any GPIO 0..31)
#include <Arduino.h>

extern "C" {
void nosdk32_vspi_init(int sck, int mosi, int cs, uint32_t hz);
void nosdk32_vspi_write_byte(uint8_t b);
void nosdk32_vspi_write_bytes(const uint8_t* data, size_t len);
void nosdk32_vspi_wait(void);
}

#ifndef TFT_BLACK
#define TFT_BLACK       0x0000u
#define TFT_WHITE       0xFFFFu
#define TFT_RED         0xF800u
#define TFT_GREEN       0x07E0u
#define TFT_BLUE        0x001Fu
#define TFT_CYAN        0x07FFu
#define TFT_MAGENTA     0xF81Fu
#define TFT_YELLOW      0xFFE0u
#define TFT_ORANGE      0xFDA0u
#define TFT_LIGHTGREY   0xD69Au
#define TFT_DARKGREY    0x7BEFu
#define TFT_GREENYELLOW 0xB7E0u
#endif

namespace lgfx {
namespace i2c { static inline void release(int) {} }

enum color_depth_t { rgb565_2Byte = 16, rgb565_nonswapped = 16 };
enum { SPI_HOST = 0, HSPI_HOST = 1, VSPI_HOST = 2 };

struct Bus_SPI {
  struct config_t {
    int spi_host = VSPI_HOST;
    uint32_t freq_write = 40000000u;
    uint32_t freq_read  = 16000000u;
    int spi_mode = 0;
    bool spi_3wire = false;
    bool use_lock = false;
    int dma_channel = 0;
    int pin_sclk = 18;
    int pin_mosi = 23;
    int pin_miso = -1;
    int pin_dc   = 2;
  };
  config_t cfg_;
  config_t config() const { return cfg_; }
  void config(const config_t& c) { cfg_ = c; }
};

struct Bus_I2C {
  struct config_t {
    int i2c_port = 0;
    uint32_t freq_write = 400000u;
    uint32_t freq_read  = 400000u;
    int pin_sda = 21;
    int pin_scl = 22;
    int i2c_addr = 0x3C;
  };
  config_t cfg_;
  config_t config() const { return cfg_; }
  void config(const config_t& c) { cfg_ = c; }
};

struct Panel_ST7735 {
  struct config_t {
    int pin_cs = 5;
    int pin_rst = 4;
    int pin_busy = -1;
    uint16_t panel_width = 128;
    uint16_t panel_height = 160;
    uint16_t memory_width = 128;
    uint16_t memory_height = 160;
    int offset_x = 0;
    int offset_y = 0;
    int offset_rotation = 0;
    bool invert = false;
    bool rgb_order = false;
    bool dlen_16bit = false;
    bool readable = false;
    bool bus_shared = false;
  };
  config_t cfg_;
  Bus_SPI* bus_ = nullptr;
  config_t config() const { return cfg_; }
  void config(const config_t& c) { cfg_ = c; }
  void setBus(Bus_SPI* b) { bus_ = b; }
  void setBus(void*) {}
};

using Panel_ST7735S = Panel_ST7735;

struct Panel_SSD1306 {
  struct config_t {
    int pin_cs = -1;
    int pin_rst = -1;
    int pin_busy = -1;
    uint16_t panel_width = 128;
    uint16_t panel_height = 64;
    uint16_t memory_width = 128;
    uint16_t memory_height = 64;
    int offset_x = 0;
    int offset_y = 0;
    int offset_rotation = 0;
    bool invert = false;
    bool rgb_order = false;
    bool dlen_16bit = false;
    bool bus_shared = false;
  };
  config_t cfg_;
  Bus_I2C* bus_ = nullptr;
  uint8_t _buf_storage[128 * 8] = {};
  uint8_t* _buf = _buf_storage;
  config_t config() const { return cfg_; }
  void config(const config_t& c) { cfg_ = c; }
  void setBus(Bus_I2C* b) { bus_ = b; }
  void setBus(void*) {}
};

struct LGFX_Device {
  Panel_ST7735* st_panel_ = nullptr;
  Panel_SSD1306* oled_panel_ = nullptr;
  int rot_ = 0;
  uint16_t w_ = 128, h_ = 160;
  int pin_dc_ = 2, pin_cs_ = 5, pin_rst_ = 4;
  uint8_t oled_buf_[128 * 8] = {};
  uint16_t text_fg_ = 0xFFFFu, text_bg_ = 0x0000u;
  int cur_x_ = 0, cur_y_ = 0;
  uint8_t text_size_ = 1;
  bool swap_bytes_ = false;

  void setPanel(Panel_ST7735* p) {
    st_panel_ = p; oled_panel_ = nullptr;
    if (p) {
      w_ = p->cfg_.panel_width; h_ = p->cfg_.panel_height;
      pin_cs_ = p->cfg_.pin_cs; pin_rst_ = p->cfg_.pin_rst;
      if (p->bus_) pin_dc_ = p->bus_->cfg_.pin_dc;
    }
  }
  void setPanel(Panel_SSD1306* p) {
    oled_panel_ = p; st_panel_ = nullptr;
    if (p) { w_ = p->cfg_.panel_width; h_ = p->cfg_.panel_height; }
  }

  inline void dcCmd()  { nosdk32_vspi_wait(); if (pin_dc_ >= 0) digitalWrite(pin_dc_, LOW); }
  inline void dcData() { nosdk32_vspi_wait(); if (pin_dc_ >= 0) digitalWrite(pin_dc_, HIGH); }
  inline void csLow()  { if (pin_cs_ >= 0) digitalWrite(pin_cs_, LOW); }
  inline void csHigh() { nosdk32_vspi_wait(); if (pin_cs_ >= 0) digitalWrite(pin_cs_, HIGH); }

  inline void sendCmd(uint8_t c) { dcCmd(); nosdk32_vspi_write_byte(c); dcData(); }
  inline void sendData(uint8_t d) { nosdk32_vspi_write_byte(d); }

  // Bit-bang I2C helpers for SSD1306
  inline int i2cSda() const { return (oled_panel_ && oled_panel_->bus_) ? oled_panel_->bus_->cfg_.pin_sda : -1; }
  inline int i2cScl() const { return (oled_panel_ && oled_panel_->bus_) ? oled_panel_->bus_->cfg_.pin_scl : -1; }
  inline uint8_t i2cAddr() const { return (oled_panel_ && oled_panel_->bus_) ? (uint8_t)oled_panel_->bus_->cfg_.i2c_addr : 0x3Cu; }
  static inline void i2cDelay() { delayMicroseconds(1); }
  static inline void i2cRel(int pin) { if (pin >= 0) pinMode(pin, INPUT_PULLUP); }
  static inline void i2cLow(int pin) { if (pin >= 0) { digitalWrite(pin, LOW); pinMode(pin, OUTPUT); } }
  inline void i2cStart() { int a=i2cSda(), c=i2cScl(); if (a<0||c<0) return; i2cRel(a); i2cRel(c); i2cDelay(); i2cLow(a); i2cDelay(); i2cLow(c); }
  inline void i2cStop()  { int a=i2cSda(), c=i2cScl(); if (a<0||c<0) return; i2cLow(a); i2cDelay(); i2cRel(c); i2cDelay(); i2cRel(a); }
  inline void i2cWriteByte(uint8_t b) {
    int a=i2cSda(), c=i2cScl(); if (a<0||c<0) return;
    for (int i = 7; i >= 0; --i) {
      if ((b >> i) & 1u) i2cRel(a); else i2cLow(a);
      i2cRel(c); i2cDelay(); i2cLow(c);
    }
    i2cRel(a); i2cRel(c); i2cDelay(); i2cLow(c);
  }
  inline void oledCmd(uint8_t c) {
    i2cStart(); i2cWriteByte((uint8_t)(i2cAddr() << 1)); i2cWriteByte(0x00); i2cWriteByte(c); i2cStop();
  }

  bool init() {
    if (st_panel_) {
      if (pin_dc_ >= 0) { pinMode(pin_dc_, OUTPUT); digitalWrite(pin_dc_, HIGH); }
      if (pin_cs_ >= 0) { pinMode(pin_cs_, OUTPUT); digitalWrite(pin_cs_, HIGH); }
      if (pin_rst_ >= 0) {
        pinMode(pin_rst_, OUTPUT);
        digitalWrite(pin_rst_, LOW); delay(10);
        digitalWrite(pin_rst_, HIGH); delay(10);
      }
      int sck = st_panel_->bus_ ? st_panel_->bus_->cfg_.pin_sclk : 18;
      int mosi = st_panel_->bus_ ? st_panel_->bus_->cfg_.pin_mosi : 23;
      uint32_t hz = st_panel_->bus_ ? st_panel_->bus_->cfg_.freq_write : 40000000u;
      nosdk32_vspi_init(sck, mosi, -1, hz);
      csLow();
      sendCmd(0x01); delay(120); // SWRESET
      sendCmd(0x11); delay(120); // SLPOUT
      sendCmd(0x3A); sendData(0x05); // COLMOD 16-bit RGB565
      sendCmd(0x36); sendData(0x08); // MADCTL (BGR)
      sendCmd(0x29); // DISPON
      csHigh();
      return true;
    }
    if (oled_panel_) {
      i2cRel(i2cSda()); i2cRel(i2cScl());
      static const uint8_t init_seq[] = {
        0xAE, 0xD5, 0x80, 0xA8, 0x3F, 0xD3, 0x00, 0x40,
        0x8D, 0x14, 0x20, 0x00, 0xA1, 0xC8, 0xDA, 0x12,
        0x81, 0xCF, 0xD9, 0xF1, 0xDB, 0x40, 0xA4, 0xA6, 0xAF
      };
      for (uint8_t c : init_seq) oledCmd(c);
      return true;
    }
    return false;
  }

  void setRotation(int r) {
    rot_ = r & 3;
    if (st_panel_) {
      static const uint8_t mad[4] = {0x08, 0x68, 0xC8, 0xA8};
      w_ = (rot_ & 1) ? st_panel_->cfg_.panel_height : st_panel_->cfg_.panel_width;
      h_ = (rot_ & 1) ? st_panel_->cfg_.panel_width  : st_panel_->cfg_.panel_height;
      csLow(); sendCmd(0x36); sendData(mad[rot_]); csHigh();
    }
  }
  int width() const { return w_; }
  int height() const { return h_; }
  void setSwapBytes(bool s) { swap_bytes_ = s; }
  void setColorDepth(int) {}
  uint8_t brightness_ = 0xCFu;
  void setBrightness(uint8_t b) { brightness_ = b; if (oled_panel_) { oledCmd(0x81); oledCmd(b); } }
  uint8_t getBrightness() const { return brightness_; }
  void setAutoDisplay(bool) {}
  void writeCommand(uint8_t c) { if (oled_panel_) oledCmd(c); else if (st_panel_) sendCmd(c); }
  void startWrite() { if (st_panel_) csLow(); }
  void endWrite() { if (st_panel_) csHigh(); }

  void setAddrWindow(int x, int y, int w, int h) {
    if (!st_panel_ || w <= 0 || h <= 0) return;
    int ox = st_panel_->cfg_.offset_x, oy = st_panel_->cfg_.offset_y;
    uint16_t x0 = (uint16_t)(x + ox), x1 = (uint16_t)(x + ox + w - 1);
    uint16_t y0 = (uint16_t)(y + oy), y1 = (uint16_t)(y + oy + h - 1);
    sendCmd(0x2A); sendData(x0 >> 8); sendData(x0 & 0xFF); sendData(x1 >> 8); sendData(x1 & 0xFF);
    sendCmd(0x2B); sendData(y0 >> 8); sendData(y0 & 0xFF); sendData(y1 >> 8); sendData(y1 & 0xFF);
    sendCmd(0x2C);
  }

  // LovyanGFX uses inclusive window corners; setAddrWindow takes a size.
  void setWindow(int xs, int ys, int xe, int ye) { setAddrWindow(xs, ys, xe - xs + 1, ye - ys + 1); }

  void writePixels(const uint16_t* data, uint32_t len, bool swap = true) {
    if (!st_panel_ || !data || !len) return;
    if (!swap && !swap_bytes_) {
      nosdk32_vspi_write_bytes((const uint8_t*)data, len * 2);
      return;
    }
    uint8_t chunk[128];
    uint32_t i = 0;
    while (i < len) {
      uint32_t n = (len - i) > 64 ? 64 : (len - i);
      for (uint32_t j = 0; j < n; ++j) {
        uint16_t c = data[i + j];
        chunk[j * 2]     = (uint8_t)(c >> 8);
        chunk[j * 2 + 1] = (uint8_t)(c & 0xFF);
      }
      nosdk32_vspi_write_bytes(chunk, n * 2);
      i += n;
    }
  }

  void pushImage(int x, int y, int w, int h, const uint16_t* data) {
    if (!st_panel_ || !data || w <= 0 || h <= 0) return;
    startWrite();
    setAddrWindow(x, y, w, h);
    writePixels(data, (uint32_t)w * (uint32_t)h, true);
    endWrite();
  }

  void fillRect(int x, int y, int w, int h, uint16_t color) {
    if (w <= 0 || h <= 0) return;
    if (st_panel_) {
      uint16_t row[160];
      int rw = w > 160 ? 160 : w;
      for (int i = 0; i < rw; ++i) row[i] = color;
      startWrite();
      setAddrWindow(x, y, w, h);
      for (int yy = 0; yy < h; ++yy) {
        int rem = w;
        while (rem > 0) {
          int n = rem > rw ? rw : rem;
          writePixels(row, (uint32_t)n, true);
          rem -= n;
        }
      }
      endWrite();
    } else if (oled_panel_) {
      bool on = color != 0;
      for (int yy = y; yy < y + h; ++yy) {
        if (yy < 0 || yy >= 64) continue;
        for (int xx = x; xx < x + w; ++xx) {
          if (xx < 0 || xx >= 128) continue;
          uint8_t mask = (uint8_t)(1u << (yy & 7));
          if (on) oled_buf_[(yy >> 3) * 128 + xx] |= mask;
          else    oled_buf_[(yy >> 3) * 128 + xx] &= (uint8_t)~mask;
        }
      }
    }
  }

  void fillScreen(uint16_t color) { fillRect(0, 0, w_, h_, color); }
  void drawPixel(int x, int y, uint16_t color) { fillRect(x, y, 1, 1, color); }
  void writePixel(int x, int y, uint16_t color) { fillRect(x, y, 1, 1, color); }
  void drawFastHLine(int x, int y, int w, uint16_t color) { fillRect(x, y, w, 1, color); }
  void drawFastVLine(int x, int y, int h, uint16_t color) { fillRect(x, y, 1, h, color); }
  void drawRect(int x, int y, int w, int h, uint16_t color) {
    drawFastHLine(x, y, w, color); drawFastHLine(x, y + h - 1, w, color);
    drawFastVLine(x, y, h, color); drawFastVLine(x + w - 1, y, h, color);
  }

  void display(int, int, int, int) { display(); }
  void display() {
    if (!oled_panel_) return;
    oledCmd(0x21); oledCmd(0); oledCmd(127);
    oledCmd(0x22); oledCmd(0); oledCmd(7);
    const uint8_t* fb = oled_panel_->_buf ? oled_panel_->_buf : oled_buf_;
    for (int page = 0; page < 8; ++page) {
      i2cStart();
      i2cWriteByte((uint8_t)(i2cAddr() << 1));
      i2cWriteByte(0x40);
      const uint8_t* p = &fb[page * 128];
      for (int x = 0; x < 128; ++x) i2cWriteByte(p[x]);
      i2cStop();
    }
  }

  void setTextColor(uint16_t fg, uint16_t bg = 0) { text_fg_ = fg; text_bg_ = bg; }
  void setTextSize(uint8_t s) { text_size_ = s ? s : 1; }
  void setCursor(int x, int y) { cur_x_ = x; cur_y_ = y; }
  void setTextWrap(bool) {}
  void print(const char*) {}
  void println(const char* = "") {}
  void printf(const char*, ...) {}
};

struct LGFX_Sprite {
  uint16_t* buf_ = nullptr;
  int w_ = 0, h_ = 0;
  LGFX_Device* parent_ = nullptr;
  LGFX_Sprite() = default;
  explicit LGFX_Sprite(LGFX_Device* d) : parent_(d) {}
  ~LGFX_Sprite() { deleteSprite(); }
  void setColorDepth(int) {}
  void setSwapBytes(bool) {}
  void* createSprite(int w, int h) {
    deleteSprite();
    w_ = w; h_ = h;
    buf_ = (uint16_t*)malloc((size_t)w * (size_t)h * 2);
    return buf_;
  }
  void deleteSprite() { if (buf_) { free(buf_); buf_ = nullptr; } w_ = h_ = 0; }
  void* getBuffer() const { return buf_; }
  void fillSprite(uint16_t c) { if (!buf_) return; for (int i = 0; i < w_ * h_; ++i) buf_[i] = c; }
  void drawPixel(int x, int y, uint16_t c) { if (buf_ && x >= 0 && y >= 0 && x < w_ && y < h_) buf_[y * w_ + x] = c; }
  void pushSprite(int x, int y) { if (parent_ && buf_) parent_->pushImage(x, y, w_, h_, buf_); }
  void pushSprite(LGFX_Device* d, int x, int y) { if (d && buf_) d->pushImage(x, y, w_, h_, buf_); }
};

} // namespace lgfx
