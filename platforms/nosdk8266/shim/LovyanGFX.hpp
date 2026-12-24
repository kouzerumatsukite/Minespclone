#pragma once
// Bare-metal HSPI (SPI1) ST7735 128x128 TFT + bit-banged I2C SSD1306 128x64 OLED LovyanGFX facade for nosdk8266/nonos8266.
// Pinout matches firmware/minespclone/src/app/device_platform.h: TFT SCK=14, MOSI=13, CS=4, DC=5, RST=16; OLED I2C pins via Bus_I2C.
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
namespace panel {
struct Panel_ST7735 {
  struct config_t {
    int pin_cs = 4, pin_rst = 16, pin_busy = -1;
    int panel_width = 128, panel_height = 128, memory_width = 132, memory_height = 162;
    int offset_x = 0, offset_y = 0, offset_rotation = 0;
    bool readable = false, invert = false, rgb_order = false, dlen_16bit = false, bus_shared = false;
  };
  config_t cfg_;
  uint32_t bus_freq_ = 40000000u;   // V64ap: the bus's freq_write, read by LGFX_Device::init() for the HSPI clock
  config_t config() const { return cfg_; }
  void config(const config_t& c) { cfg_ = c; }
  void setBus(Bus_SPI* b) { if (b && b->cfg_.freq_write > 0) bus_freq_ = (uint32_t)b->cfg_.freq_write; }
  void setBus(void*) {}
};
struct Panel_SSD1306 {
  struct config_t { int pin_cs = -1, pin_rst = -1, pin_busy = -1, panel_width = 128, panel_height = 64, memory_width = 128, memory_height = 64, offset_x = 0, offset_y = 0, offset_rotation = 0; bool invert = false; };
  config_t cfg_;
  uint8_t _buf_storage[1024] = {};
  uint8_t* _buf = _buf_storage;
  Bus_I2C* bus_ = nullptr;
  config_t config() const { return cfg_; }
  void config(const config_t& c) { cfg_ = c; }
  void setBus(Bus_I2C* b) { bus_ = b; }
  void setBus(void*) {}
};
}

// Direct ESP8266 HSPI (SPI1) registers at 0x60000100
static inline volatile uint32_t* hspiReg(uint32_t off) { return (volatile uint32_t*)(0x60000100u + off); }
#define NOSDK_SPI1_CMD    (*lgfx::v1::hspiReg(0x00))
#define NOSDK_SPI1_CTRL   (*lgfx::v1::hspiReg(0x08))
#define NOSDK_SPI1_USER   (*lgfx::v1::hspiReg(0x1C))
#define NOSDK_SPI1_USER1  (*lgfx::v1::hspiReg(0x20))
#define NOSDK_SPI1_CLOCK  (*lgfx::v1::hspiReg(0x18))   // V64m: SPI1CLK is 0x118 (0x114 is SPI1C2)
#define NOSDK_SPI1_W0     ((volatile uint32_t*)0x60000140u)

class LGFX_Device {
  int pin_cs_ = 4, pin_dc_ = 5, pin_rst_ = 16;
  int w_ = 128, h_ = 128;
  int col_start_ = 0, row_start_ = 0;   // V64ej: where the glass starts in the controller's memory, for this rotation
  bool swap_bytes_ = false;
  bool is_oled_ = false;
  panel::Panel_SSD1306* oled_panel_ = nullptr;
  panel::Panel_ST7735* st7735_ = nullptr;
  uint8_t oled_rot_ = 0;
  uint8_t oled_bright_ = 128;
  bool i2c_in_cmd_ = false;

  static inline void hspiWait() { while (NOSDK_SPI1_CMD & (1u << 18)) {} }

  static inline void hspiInit(uint32_t hz) {
    // Mux GPIO13 (MOSI) and GPIO14 (SCK) to HSPI function 2
    nosdk_pin_function(13, 2u);                         // V64x: whole pin setup as the core's SPECIAL
    nosdk_pin_function(14, 2u);
    // V64ap: the panel bus's freq_write (LCD_SPI_FREQ, 40 MHz), as LovyanGFX does on the Arduino build. Up to V64ag
    // this was about 20 MHz (APB / 4), and espemu's profiler put 12-27 % of the frame in hspiWait().
    hspiWait();
    // V64ej: the boot ROM leaves IO_MUX_CONF at 0x205 and nothing on bare metal resets HSPI, while Espressif's SDK
    // clears all of IO_MUX_CONF on the Arduino build. Keep only bit 8 (flash clock) and clear what HSPI does not use;
    // bit 9 off = HSPI runs from the divider below, not from the system clock.
    *(volatile uint32_t*)0x60000800u &= (1u << 8);
#if defined(MINESPCLONE_NOSDK)
    *(volatile uint32_t*)0x3FF00028u = 0u;                 // no SPI/HSPI pin swap
#endif
    *hspiReg(0x14) = 0u;                                   // SPI1C2: no clock or data delays
    *hspiReg(0x24) = 0u;                                   // SPI1U2: no command phase
    *hspiReg(0x30) = 0u;                                   // SPI1S: master
    NOSDK_SPI1_CLOCK = nosdk_spi_clk_reg(hz);
    NOSDK_SPI1_CTRL  = 0u;
    *hspiReg(0x0C) = 0u;                                   // V64ej: SPI1C1 and SPI1P (clock idles low), as on the core
    *hspiReg(0x2C) = 0u;
    NOSDK_SPI1_USER  = (1u << 27) | (1u << 6);             // V64ej: USR_MOSI | CK_I_EDGE, as LovyanGFX on the core
  }

  static inline void hspiWriteByte(uint8_t b) {
    hspiWait();
    NOSDK_SPI1_USER1 = (7u << 17);
    NOSDK_SPI1_W0[0] = b;
    NOSDK_SPI1_CMD = (1u << 18);
  }

  static inline void hspiWrite4(uint8_t b0, uint8_t b1, uint8_t b2, uint8_t b3) {
    hspiWait();
    NOSDK_SPI1_USER1 = (31u << 17);
    NOSDK_SPI1_W0[0] = (uint32_t)b0 | ((uint32_t)b1 << 8) | ((uint32_t)b2 << 16) | ((uint32_t)b3 << 24);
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

  // V64ej: LovyanGFX's Panel_ST7735S start-up commands: command, argument count, arguments. The Arduino build sends
  // these; the short list used here before left power, frame rate and gamma at the controller's reset values.
  inline void st7735Init() {
    static const uint8_t seq[] = {
      0xB1, 3, 0x01, 0x2C, 0x2D,                      // frame rate: normal, idle, partial
      0xB2, 3, 0x01, 0x2C, 0x2D,
      0xB3, 6, 0x01, 0x2C, 0x2D, 0x01, 0x2C, 0x2D,
      0xB4, 1, 0x07,                                  // no inversion
      0xC0, 3, 0xA2, 0x02, 0x84,                      // power control
      0xC1, 1, 0xC5,
      0xC2, 2, 0x0A, 0x00,
      0xC3, 2, 0x8A, 0x2A,
      0xC4, 2, 0x8A, 0xEE,
      0xC5, 1, 0x0E,                                  // VCOM
      0xE0, 16, 0x02, 0x1C, 0x07, 0x12, 0x37, 0x32, 0x29, 0x2D, 0x29, 0x25, 0x2B, 0x39, 0x00, 0x01, 0x03, 0x10,
      0xE1, 16, 0x03, 0x1D, 0x07, 0x06, 0x2E, 0x2C, 0x29, 0x2D, 0x2E, 0x2E, 0x37, 0x3F, 0x00, 0x00, 0x02, 0x10,
    };
    sendCmd(0x01); delay(150);   // SWRESET
    sendCmd(0x11); delay(500);   // SLPOUT
    for (size_t i = 0; i < sizeof(seq);) {
      const uint8_t cmd = seq[i++], n = seq[i++];
      sendCmd(cmd);
      for (uint8_t k = 0; k < n; ++k) sendData(seq[i++]);
    }
    sendCmd(0x13); delay(10);    // NORON
    sendCmd(0x29); delay(100);   // DISPON
    sendCmd(0x20);               // INVOFF
  }

  // ---- Bit-banged open-drain I2C helpers for SSD1306 ----
  inline int i2cSda() const { return (oled_panel_ && oled_panel_->bus_) ? oled_panel_->bus_->cfg_.pin_sda : -1; }
  inline int i2cScl() const { return (oled_panel_ && oled_panel_->bus_) ? oled_panel_->bus_->cfg_.pin_scl : -1; }
  inline uint8_t i2cAddr() const { return (oled_panel_ && oled_panel_->bus_) ? (uint8_t)oled_panel_->bus_->cfg_.i2c_addr : 0x3Cu; }

  static inline void i2cDelay() { delayMicroseconds(1); }
  static inline void i2cRel(int pin) {
    if (pin < 0 || pin > 15) return;
    volatile uint32_t* en_c = (volatile uint32_t*)0x60000314u; // GPIO_ENABLE_W1TC
    *en_c = (1u << pin);
  }
  static inline void i2cLow(int pin) {
    if (pin < 0 || pin > 15) return;
    GPOC = (1u << pin);
    volatile uint32_t* en_s = (volatile uint32_t*)0x60000310u; // GPIO_ENABLE_W1TS
    *en_s = (1u << pin);
  }
  inline void i2cStart() {
    int sda = i2cSda(), scl = i2cScl();
    if (sda < 0 || scl < 0) return;
    i2cRel(sda); i2cRel(scl); i2cDelay();
    i2cLow(sda); i2cDelay();
    i2cLow(scl); i2cDelay();
  }
  inline void i2cStop() {
    int sda = i2cSda(), scl = i2cScl();
    if (sda < 0 || scl < 0) return;
    i2cLow(sda); i2cDelay();
    i2cRel(scl); i2cDelay();
    i2cRel(sda); i2cDelay();
  }
  inline void i2cWriteByte(uint8_t b) {
    int sda = i2cSda(), scl = i2cScl();
    if (sda < 0 || scl < 0) return;
    // V64y: SCL low also gets its delay, with SDA set at the start of it. Before, SCL went high right after SDA
    // changed (SCL low ~200-340 ns at 320 MHz, SDA and SCL in the same 125 ns sample: data setup and tLOW broken), so
    // the bus ran at ~770 kHz and the OLED glitched at 320 MHz. Now ~1 us low + ~1 us high, near the core's 400 kHz.
    for (int i = 7; i >= 0; --i) {
      if ((b >> i) & 1u) i2cRel(sda); else i2cLow(sda);
      i2cDelay();
      i2cRel(scl); i2cDelay();
      i2cLow(scl);
    }
    i2cRel(sda); i2cDelay();
    i2cRel(scl); i2cDelay();
    i2cLow(scl);
  }
  inline void i2cSetupPins() {
    int sda = i2cSda(), scl = i2cScl();
    if (sda >= 0) pinMode(sda, INPUT_PULLUP);
    if (scl >= 0) pinMode(scl, INPUT_PULLUP);
  }
  inline void oledSendCmds(const uint8_t* cmds, size_t n) {
    i2cStart();
    i2cWriteByte((uint8_t)(i2cAddr() << 1));
    i2cWriteByte(0x00);
    for (size_t i = 0; i < n; ++i) i2cWriteByte(cmds[i]);
    i2cStop();
  }

public:
  void setPanel(panel::Panel_ST7735* p) {
    is_oled_ = false;
    oled_panel_ = nullptr;
    st7735_ = p;
    if (p) { pin_cs_ = p->cfg_.pin_cs; pin_rst_ = p->cfg_.pin_rst; w_ = p->cfg_.panel_width; h_ = p->cfg_.panel_height; }
  }
  void setPanel(panel::Panel_SSD1306* p) {
    is_oled_ = true;
    oled_panel_ = p;
    if (p) { w_ = p->cfg_.panel_width; h_ = p->cfg_.panel_height; p->_buf = p->_buf_storage; }
  }
  bool init() {
    if (is_oled_) {
      if (!oled_panel_ || i2cSda() < 0 || i2cScl() < 0) return false;
      i2cSetupPins();
      static const uint8_t init_seq[] = {
        0xAE, 0xD5, 0x80, 0xA8, 0x3F, 0xD3, 0x00, 0x40,
        0x8D, 0x14, 0x20, 0x00, 0xA0, 0xC0, 0xDA, 0x12,
        0x81, 0x7F, 0xD9, 0xF1, 0xDB, 0x40, 0xA4, 0xA6, 0xAF
      };
      oledSendCmds(init_seq, sizeof(init_seq));
      oled_bright_ = 0x7F;
      return true;
    }
    pinMode(pin_cs_, OUTPUT); digitalWrite(pin_cs_, HIGH);
    pinMode(pin_dc_, OUTPUT); digitalWrite(pin_dc_, HIGH);
    if (pin_rst_ >= 0) {
      pinMode(pin_rst_, OUTPUT);
      digitalWrite(pin_rst_, LOW);  delay(20);
      digitalWrite(pin_rst_, HIGH); delay(120);
    }
    // V64ej: the first hspiInit() after boot leaves SPI1CLK at 0 (read back on a real board), so HSPI ran at 80 MHz, too
    // fast for the ST7735: white screen. Later calls keep the clock. So: set up once, one byte with CS high (the panel
    // ignores it), set up again, start-up commands at 1 MHz, then the bus's clock. Not yet known which it is: clearing
    // SPI1C after SPI1CLK (the Arduino core clears it before), or writing the 40 MHz value over the ROM's 0x80003043.
    hspiInit(1000000u);
    hspiWriteByte(0);
    hspiInit(1000000u);
    startWrite();
    st7735Init();
    endWrite();
    hspiInit(st7735_ ? st7735_->bus_freq_ : 40000000u);
    setRotation(0);
    return true;
  }
  void setRotation(uint8_t r) {
    if (is_oled_) { oled_rot_ = r & 3u; return; }
    // V64ej: LovyanGFX's MADCTL values (BGR) and its memory offsets per rotation (Panel_LCD::setRotation).
    static const uint8_t mad[4] = { 0x08, 0x6C, 0xDC, 0xB8 };
    r &= 3u;
    if (st7735_) {
      const auto& c = st7735_->cfg_;
      int ox = c.offset_x, oy = c.offset_y, pw = c.panel_width, ph = c.panel_height, mw = c.memory_width, mh = c.memory_height;
      if (r & 1u) {
        int t = ox; ox = oy; oy = t;
        t = pw; pw = ph; ph = t;
        t = mw; mw = mh; mh = t;
      }
      w_ = pw; h_ = ph;
      col_start_ = (r & 2u) ? mw - (pw + ox) : ox;
      row_start_ = (r == 1u || r == 2u) ? mh - (ph + oy) : oy;
    }
    startWrite();
    sendCmd(0x3A); sendData(0x55);   // COLMOD: 16-bit RGB565
    sendCmd(0x36); sendData(mad[r]);
    endWrite();
  }
  void setSwapBytes(bool s) { swap_bytes_ = s; }
  void setBrightness(uint8_t b) {
    oled_bright_ = b;
    if (is_oled_) { const uint8_t c[2] = { 0x81, b }; oledSendCmds(c, 2); }
  }
  uint8_t getBrightness() const { return oled_bright_; }
  void setAutoDisplay(bool) {}
  void writeCommand(uint8_t cmd) {
    if (!is_oled_) { sendCmd(cmd); return; }
    if (i2c_in_cmd_) i2cWriteByte(cmd);
    else { oledSendCmds(&cmd, 1); }
  }
  void invertDisplay(bool inv) {
    if (is_oled_) { uint8_t c = inv ? 0xA7 : 0xA6; oledSendCmds(&c, 1); return; }
    startWrite(); sendCmd(inv ? 0x21 : 0x20); endWrite();
  }
  void startWrite() {
    if (is_oled_) {
      i2cStart();
      i2cWriteByte((uint8_t)(i2cAddr() << 1));
      i2cWriteByte(0x00);
      i2c_in_cmd_ = true;
      return;
    }
    GPOC = (1u << pin_cs_);
  }
  void endWrite() {
    if (is_oled_) {
      if (i2c_in_cmd_) { i2cStop(); i2c_in_cmd_ = false; }
      return;
    }
    hspiWait(); GPOS = (1u << pin_cs_);
  }
  void setAddrWindow(int x, int y, int w, int h) {
    if (is_oled_) return;
    const uint16_t x0 = (uint16_t)(x + col_start_), x1 = (uint16_t)(x0 + w - 1);
    const uint16_t y0 = (uint16_t)(y + row_start_), y1 = (uint16_t)(y0 + h - 1);
    sendCmd(0x2A); hspiWrite4((uint8_t)(x0 >> 8), (uint8_t)x0, (uint8_t)(x1 >> 8), (uint8_t)x1);
    sendCmd(0x2B); hspiWrite4((uint8_t)(y0 >> 8), (uint8_t)y0, (uint8_t)(y1 >> 8), (uint8_t)y1);
    sendCmd(0x2C);
  }
  // V64ap: LGFXBase::setWindow(xs, ys, xe, ye): window by corners, no clipping (platformLcdPixels()).
  void setWindow(int xs, int ys, int xe, int ye) { setAddrWindow(xs, ys, xe - xs + 1, ye - ys + 1); }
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
    if (w <= 0 || h <= 0) return;
    if (is_oled_) {
      if (!oled_panel_) return;
      if (x <= 0 && y <= 0 && w >= w_ && h >= h_) {
        memset(oled_panel_->_buf_storage, color ? 0xFF : 0x00, sizeof(oled_panel_->_buf_storage));
        return;
      }
      for (int yy = y; yy < y + h; ++yy) for (int xx = x; xx < x + w; ++xx) drawPixel(xx, yy, color);
      return;
    }
    uint16_t row[32];
    for (int i = 0; i < 32; ++i) row[i] = color;
    uint32_t rem = (uint32_t)w * (uint32_t)h;
    startWrite(); setAddrWindow(x, y, w, h);
    while (rem) { uint32_t n = rem > 32u ? 32u : rem; writePixels(row, n, true); rem -= n; }
    endWrite();
  }
  void fillScreen(uint16_t c) { fillRect(0, 0, w_, h_, c); }
  void clear(uint16_t c = 0) { fillScreen(c); }
  void writePixel(int x, int y, uint16_t c) {
    if (is_oled_) {
      if (!oled_panel_ || x < 0 || y < 0 || x >= w_ || y >= h_) return;
      int px = (oled_rot_ == 2) ? (w_ - 1 - x) : x;
      int py = (oled_rot_ == 2) ? (h_ - 1 - y) : y;
      uint8_t& cell = oled_panel_->_buf_storage[(py >> 3) * 128 + px];
      uint8_t mask = (uint8_t)(1u << (py & 7));
      if (c) cell |= mask; else cell &= (uint8_t)~mask;
      return;
    }
    setAddrWindow(x, y, 1, 1); writePixels(&c, 1, true);
  }
  void drawPixel(int x, int y, uint16_t c) {
    if (is_oled_) { writePixel(x, y, c); return; }
    startWrite(); writePixel(x, y, c); endWrite();
  }
  void drawFastHLine(int x, int y, int w, uint16_t c) { fillRect(x, y, w, 1, c); }
  void drawFastVLine(int x, int y, int h, uint16_t c) { fillRect(x, y, 1, h, c); }
  void drawRect(int x, int y, int w, int h, uint16_t c) {
    drawFastHLine(x, y, w, c); drawFastHLine(x, y + h - 1, w, c);
    drawFastVLine(x, y, h, c); drawFastVLine(x + w - 1, y, h, c);
  }
  void display() { display(0, 0, w_, h_); }
  void display(int x, int y, int w, int h) {
    if (!is_oled_ || !oled_panel_ || w <= 0 || h <= 0) return;
    int x0 = x < 0 ? 0 : x;
    int x1 = x + w - 1; if (x1 >= w_) x1 = w_ - 1;
    int p0 = (y < 0 ? 0 : y) >> 3;
    int p1 = (y + h - 1) >> 3; if (p1 > 7) p1 = 7;
    if (x0 > x1 || p0 > p1) return;
    const uint8_t addr_cmds[8] = {
      0x20, 0x00,
      0x21, (uint8_t)x0, (uint8_t)x1,
      0x22, (uint8_t)p0, (uint8_t)p1
    };
    oledSendCmds(addr_cmds, sizeof(addr_cmds));
    i2cStart();
    i2cWriteByte((uint8_t)(i2cAddr() << 1));
    i2cWriteByte(0x40);
    for (int p = p0; p <= p1; ++p) {
      const uint8_t* row = oled_panel_->_buf_storage + p * 128;
      for (int c = x0; c <= x1; ++c) i2cWriteByte(row[c]);
    }
    i2cStop();
  }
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
