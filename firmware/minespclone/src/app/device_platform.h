#pragma once
// Arduino display and filesystem platform adapter.
// V63bs: the display is chosen at boot (display_mode.h). MINESPCLONE_SSD1306_MENU now only says whether SSD1306
// support is compiled in (default 1); MINESPCLONE_DISPLAY / the old MENU_ONLY flag can force a mode.
#include "../render/display_mode.h"
#ifndef MINESPCLONE_SSD1306_MENU
#define MINESPCLONE_SSD1306_MENU 1
#endif

/**
 * ============================================================================
 * ESP8266 VOXEL SANDBOX ENGINE (ST7735 128x128 + LovyanGFX + WebGL Server)
 * ============================================================================
 */

#include <Arduino.h>
#if defined(ESP8266)
#include <coredecls.h> // esp_yield() is safe from both SYS and CONT contexts.
#endif
#include "device_diagnostics.h" // Storage adapter records the last active LittleFS operation.
#include <EEPROM.h>
#include <FS.h>
#include <LittleFS.h>
#include <math.h>
#include <string.h>
#include <new>

// V62v diagnostic-only heap trace. Uses Serial directly to avoid routing
// diagnostics through platformLog/MenuConsole and accidentally allocating it.
// V63v: the label is a flash string on ESP8266 (copied to a small stack buffer); call through the macro with a literal.
static inline void platformHeapTraceP(const char* label_pgm) {
#if defined(ESP8266) || defined(ESP32)
  char label[40];
  platformFlashCopy(label, sizeof(label), label_pgm);
  platformSerialPrintf("[HEAP] %-24s free=%u maxBlock=%u\n",
                label,
                (unsigned)ESP.getFreeHeap(),
#if defined(ESP32)
                (unsigned)ESP.getMaxAllocHeap());   // V63gg: the ESP32 core has no getMaxFreeBlockSize
#else
                (unsigned)ESP.getMaxFreeBlockSize());
#endif
#else
  (void)label_pgm;
#endif
}
#define platformHeapTrace(label) platformHeapTraceP(platformFlashP(label))

#define LGFX_USE_V1
#include <LovyanGFX.hpp>
#if defined(ESP32)
#include <driver/spi_master.h>
#endif
// ============================================================================
// 1. LOVYANGFX ST7735 CONFIGURATION (128x128, board-specific pins below)
// ============================================================================
// Override these defaults for your specific board before compiling.
#if defined(ESP8266)
#define LCD_SCK 14
#define LCD_MOSI 13
#define LCD_CS 4
#define LCD_DC 5
#define LCD_RST 16
#elif defined(ESP32)
// Classic ESP32 DevKit example; other variants need their own pin mapping.
#define LCD_SCK 18
#define LCD_MOSI 23
#define LCD_CS 5
#define LCD_DC 27
#define LCD_RST 33
#else
#error Unsupported Arduino platform
#endif
#define LCD_MISO -1
#define LCD_SPI_FREQ 40000000

#if MINESPCLONE_SSD1306_MENU
// V63bt SSD1306 wirings, probed at boot in this order (ESP8266 / Wemos D1 mini; -1 = not probed):
//   SPI header  SDA = MOSI D7 (13), SCL = MISO D6 (12)  -> OLED only, 2-bit mode possible (custom SPI-FIFO driver)
//   dual        SDA = D4 (2),       SCL = D6 (12)       -> OLED menus + TFT game (TFT keeps D7/D5/D2/D1)
//   I2C default SDA = D2 (4),       SCL = D1 (5)        -> OLED only (these are the TFT's CS and DC pins)
// ESP32 (classic DevKit): SPI header 23/19 -> OLED only, dual 21/22; no separate default pair.
// V63cq: the pre-V63bs D6/D4 wiring is no longer probed (no board uses it).
#ifndef MINESPCLONE_OLED_SPECIAL_SDA
  #define MINESPCLONE_OLED_SPECIAL_SDA LCD_MOSI
#endif
#ifndef MINESPCLONE_OLED_SPECIAL_SCL
  #if defined(ESP8266)
    #define MINESPCLONE_OLED_SPECIAL_SCL 12      // MISO (D6)
  #else
    #define MINESPCLONE_OLED_SPECIAL_SCL 19      // VSPI MISO
  #endif
#endif
#ifndef MINESPCLONE_SSD1306_SDA                  // dual wiring (name kept from earlier builds)
  #if defined(ESP8266)
    #define MINESPCLONE_SSD1306_SDA 2            // D4: boot strap, must idle high (the I2C pull-up does that)
  #else
    #define MINESPCLONE_SSD1306_SDA 21
  #endif
#endif
#ifndef MINESPCLONE_SSD1306_SCL
  #if defined(ESP8266)
    #define MINESPCLONE_SSD1306_SCL 12           // D6
  #else
    #define MINESPCLONE_SSD1306_SCL 22           // V63bt: was 2, the README always said 22
  #endif
#endif
#ifndef MINESPCLONE_OLED_I2C_SDA
  #if defined(ESP8266)
    #define MINESPCLONE_OLED_I2C_SDA 4           // D2 = TFT CS
    #define MINESPCLONE_OLED_I2C_SCL 5           // D1 = TFT DC
  #else
    #define MINESPCLONE_OLED_I2C_SDA -1
    #define MINESPCLONE_OLED_I2C_SCL -1
  #endif
#endif
// V64ab: I2S wiring (ESP8266 only), probed third (before the CS/DC pair): SDA = I2S DOUT = GPIO3 (RX), SCL = I2S WS = GPIO2 (D4). Grey modes then
// use the I2S transports. GPIO3 is the serial RX pin, so serial input is lost with this wiring.
#ifndef MINESPCLONE_OLED_I2S_SDA
  #if defined(ESP8266)
    #define MINESPCLONE_OLED_I2S_SDA 3
    #define MINESPCLONE_OLED_I2S_SCL 2
  #else
    #define MINESPCLONE_OLED_I2S_SDA -1
    #define MINESPCLONE_OLED_I2S_SCL -1
  #endif
#endif
#ifndef MINESPCLONE_SSD1306_I2C_ADDRESS
#define MINESPCLONE_SSD1306_I2C_ADDRESS 0x3C
#endif
#ifndef MINESPCLONE_SSD1306_I2C_HZ
#define MINESPCLONE_SSD1306_I2C_HZ 400000UL
#endif

class MinespcloneSSD1306Panel : public lgfx::Panel_SSD1306 {
public:
  uint8_t* framebuffer() { return _buf; }
};

class LGFX_SSD1306 : public lgfx::LGFX_Device {
  MinespcloneSSD1306Panel _panel_instance;
  lgfx::Bus_I2C _bus_instance;
public:
  // V63bs: pins and address found by displayDetect(); call before init().
  void configure(int sda, int scl, uint8_t addr) {
    auto bcfg = _bus_instance.config();
    bcfg.pin_sda = sda; bcfg.pin_scl = scl; bcfg.i2c_addr = addr;
    bcfg.freq_write = (int)i2c_hz;                         // V63fl: adjustable (OLED Special Mode I2C speed)
    _bus_instance.config(bcfg);
    _panel_instance.setBus(&_bus_instance);
  }
  LGFX_SSD1306(void) {
    {
      auto bcfg = _bus_instance.config();
      bcfg.freq_write = MINESPCLONE_SSD1306_I2C_HZ;
      bcfg.freq_read = MINESPCLONE_SSD1306_I2C_HZ;
      bcfg.pin_sda = MINESPCLONE_SSD1306_SDA;
      bcfg.pin_scl = MINESPCLONE_SSD1306_SCL;
      bcfg.i2c_addr = MINESPCLONE_SSD1306_I2C_ADDRESS;
      bcfg.i2c_port = 0;
      _bus_instance.config(bcfg);
      _panel_instance.setBus(&_bus_instance);
    }
    {
      auto pcfg = _panel_instance.config();
      pcfg.pin_cs = -1;
      pcfg.pin_rst = -1;
      pcfg.pin_busy = -1;
      pcfg.panel_width = 128;
      pcfg.panel_height = 64;
      pcfg.memory_width = 128;
      pcfg.memory_height = 64;
      pcfg.offset_x = 0;
      pcfg.offset_y = 0;
      pcfg.invert = false;
      _panel_instance.config(pcfg);
    }
    setPanel(&_panel_instance);
  }

  uint8_t* framebuffer() { return _panel_instance.framebuffer(); }
  // V63fl: I2C write clock. LovyanGFX passes it with every transaction, so it applies from the next one.
  uint32_t i2c_hz = MINESPCLONE_SSD1306_I2C_HZ;
  void setI2cHz(uint32_t hz) { i2c_hz = hz; auto b = _bus_instance.config(); b.freq_write = (int)hz; _bus_instance.config(b); }
};

static LGFX_SSD1306 oled;
static bool oled_ready = false;

// ---- V63bs display detection ---------------------------------------------------------------------------------
// Address probe by bit-banged I2C (~100 kHz, open-drain emulated with INPUT_PULLUP / OUTPUT LOW): START, address
// + write bit, read ACK, STOP. Nothing else is sent, so a panel that answers is left untouched. Tests replace the
// probe through display_probe_hook.
static bool (*display_probe_hook)(int sda, int scl, uint8_t addr) = nullptr;
static bool displayI2cProbe(int sda, int scl, uint8_t addr) {
  if (display_probe_hook) return display_probe_hook(sda, scl, addr);
  const unsigned d = 5;
  auto release = [](int p) { pinMode(p, INPUT_PULLUP); };
  auto low = [](int p) { digitalWrite(p, LOW); pinMode(p, OUTPUT); };   // latch low first: never drive the line high
  auto clockHigh = [&]() { release(scl); for (int t = 0; t < 200 && !digitalRead(scl); ++t) delayMicroseconds(d); };
  release(sda); release(scl); delayMicroseconds(4 * d);
  if (!digitalRead(sda) || !digitalRead(scl)) { release(sda); release(scl); return false; }   // line held low: nobody to talk to
  low(sda); delayMicroseconds(d); low(scl); delayMicroseconds(d);                                // START
  const uint8_t b = (uint8_t)(addr << 1);
  for (int i = 7; i >= 0; --i) {
    if ((b >> i) & 1) release(sda); else low(sda);
    delayMicroseconds(d); clockHigh(); delayMicroseconds(d); low(scl);
  }
  release(sda); delayMicroseconds(d); clockHigh(); delayMicroseconds(d);
  const bool ack = digitalRead(sda) == LOW;                                                       // 9th clock: ACK
  low(scl); delayMicroseconds(d);
  low(sda); delayMicroseconds(d); clockHigh(); delayMicroseconds(d); release(sda); delayMicroseconds(d);   // STOP
  release(scl);
  return ack;
}
// V63em: I2C bus recovery (the I2C spec's "bus clear"): a device stuck mid-byte holds SDA low; clock SCL with SDA
// released, up to 9 pulses, until it lets go, then send a STOP. This resets the device's I2C receiver only, not its
// registers (ssd1306_clean.h does those). Never drives a line high. Returns false if SCL is held low or SDA stays
// low after 9 clocks.
static bool displayI2cRecover(int sda, int scl) {
  if (sda < 0 || scl < 0) return false;
  if (display_probe_hook) return true;                  // tests that fake the probe have no pins to recover
  const unsigned d = 5;
  auto release = [](int p) { pinMode(p, INPUT_PULLUP); };
  auto low = [](int p) { digitalWrite(p, LOW); pinMode(p, OUTPUT); };
  release(sda); release(scl); delayMicroseconds(4 * d);
  if (!digitalRead(scl)) return false;                  // clock held low: nothing to do from here
  for (int i = 0; i < 9 && !digitalRead(sda); ++i) {
    low(scl); delayMicroseconds(d); release(scl); delayMicroseconds(d);
  }
  if (!digitalRead(sda)) return false;
  low(scl); delayMicroseconds(d); low(sda); delayMicroseconds(d);       // STOP: SDA low -> high while SCL high
  release(scl); delayMicroseconds(d); release(sda); delayMicroseconds(4 * d);
  return digitalRead(sda) && digitalRead(scl);
}
static bool displayFindOled(int sda, int scl) {
  if (sda < 0 || scl < 0) return false;
  for (uint8_t addr : {(uint8_t)MINESPCLONE_SSD1306_I2C_ADDRESS, (uint8_t)(MINESPCLONE_SSD1306_I2C_ADDRESS ^ 1)}) {
    if (displayI2cProbe(sda, scl, addr)) { display_oled_sda = (int8_t)sda; display_oled_scl = (int8_t)scl; display_oled_addr = addr; return true; }
  }
  return false;
}
static void displayUsePins(uint8_t wiring, int sda, int scl) {
  display_wiring = wiring; display_oled_sda = (int8_t)sda; display_oled_scl = (int8_t)scl;
  display_oled_addr = MINESPCLONE_SSD1306_I2C_ADDRESS;
}
// V63hx: LovyanGFX's TFT init calls SPI.begin(), which on the ESP8266 sets GPIO12 (D6) to HSPI MISO even though
// the TFT never reads. On the dual wiring that pin is the OLED's SCL, so after lcd.init() the bit-banged I2C could no
// longer move it and the OLED kept its first frame (black from then on in esp8266emu). Call after the TFT init:
// any OLED pin the TFT does not use goes back to GPIO, released high (the I2C driver's idle state).
static inline void displayReclaimOledPins() {
#if defined(ARDUINO_ARCH_ESP8266)
  if (!displayHasOled() || !displayHasTft()) return;
  for (int p : {(int)display_oled_sda, (int)display_oled_scl}) {
    if (p < 0 || p > 15 || p == LCD_SCK || p == LCD_MOSI || p == LCD_CS || p == LCD_DC) continue;
    pinMode(p, INPUT_PULLUP);
  }
#endif
}
// The I2S-wiring probe (SDA = GPIO3) calls pinMode(3, ...), which switches the pad from U0RXD to GPIO. When
// the OLED is not on those pins nothing switched it back, so USB serial input was dead (menu keys, $K: remote packets)
// while serial output kept working. Put GPIO3 back on U0RXD (IO_MUX offset 0x14, function 0) unless I2S owns it.
static inline void displayRestoreSerialRx() {
#if defined(ARDUINO_ARCH_ESP8266) && defined(__XTENSA__)   // desktop/WASM shims define ESP8266 too: only real hardware has this register
  *(volatile uint32_t*)(0x60000800u + 0x14u) = 0u;
#endif
}
// Decide display_mode and display_wiring. The probes never toggle the TFT's SCK, so a TFT on the bus clocks in
// nothing even while its CS/DC/MOSI lines are probed. CS is held high for the first three wirings; the I2C-default
// pair (= CS, DC) goes last. A forced build mode only narrows the choice.
static void displayDetect() {
  display_wiring = WIRING_NONE;
  digitalWrite(LCD_CS, HIGH); pinMode(LCD_CS, OUTPUT);
  if (displayFindOled(MINESPCLONE_OLED_SPECIAL_SDA, MINESPCLONE_OLED_SPECIAL_SCL)) display_wiring = WIRING_SPI_HEADER;
  else if (displayFindOled(MINESPCLONE_SSD1306_SDA, MINESPCLONE_SSD1306_SCL)) display_wiring = WIRING_DUAL;
  else if (displayFindOled(MINESPCLONE_OLED_I2S_SDA, MINESPCLONE_OLED_I2S_SCL)) display_wiring = WIRING_I2S_HEADER;   // V64ab: before the CS/DC pair
  else if (displayFindOled(MINESPCLONE_OLED_I2C_SDA, MINESPCLONE_OLED_I2C_SCL)) display_wiring = WIRING_I2C_DEFAULT;
  const uint8_t found = display_wiring;
#if MINESPCLONE_DISPLAY == 1
  display_mode = DISPLAY_TFT;
#elif MINESPCLONE_DISPLAY == 2
  display_mode = DISPLAY_OLED;                            // forced: OLED only, on whichever pins answered
  if (found == WIRING_NONE) {
    if (MINESPCLONE_OLED_I2C_SDA >= 0) displayUsePins(WIRING_I2C_DEFAULT, MINESPCLONE_OLED_I2C_SDA, MINESPCLONE_OLED_I2C_SCL);
    else displayUsePins(WIRING_SPI_HEADER, MINESPCLONE_OLED_SPECIAL_SDA, MINESPCLONE_OLED_SPECIAL_SCL);
  }
#elif MINESPCLONE_DISPLAY == 3
  display_mode = DISPLAY_DUAL;
  if (found != WIRING_DUAL) displayUsePins(WIRING_DUAL, MINESPCLONE_SSD1306_SDA, MINESPCLONE_SSD1306_SCL);
#else
  display_mode = found == WIRING_NONE ? DISPLAY_TFT : found == WIRING_DUAL ? DISPLAY_DUAL : DISPLAY_OLED;
#endif
  // V63dn: built from flash formats (the wiring names and suffixes were RAM literals on the ESP8266).
  char d[112]; size_t at = 0;
  platformAppendf(d, sizeof d, at, "%s: SSD1306 ", displayModeName());
  if (found == WIRING_SPI_HEADER) platformAppendf(d, sizeof d, at, "on the SPI header");
  else if (found == WIRING_DUAL) platformAppendf(d, sizeof d, at, "on the dual pins");
  else if (found == WIRING_I2C_DEFAULT) platformAppendf(d, sizeof d, at, "on the I2C default pins");
  else if (found == WIRING_I2S_HEADER) platformAppendf(d, sizeof d, at, "on the I2S pins");
  else platformAppendf(d, sizeof d, at, "not found");
  platformAppendf(d, sizeof d, at, " (SDA %d, SCL %d, 0x%02X)", (int)display_oled_sda, (int)display_oled_scl, (unsigned)display_oled_addr);
  if (displayOled2BitCapable() || displayOledI2sCapable()) platformAppendf(d, sizeof d, at, ", 2-bit capable");
  if (MINESPCLONE_DISPLAY) platformAppendf(d, sizeof d, at, " [forced by build]");
  if (display_wiring != WIRING_I2S_HEADER) displayRestoreSerialRx();
  platformSerialPrintf("[DISPLAY] %s\n", d);
}

// OledMenuCanvas routes logical pixels through LovyanGFX so setRotation()
// applies consistently to both splash text and menu graphics.
static inline void platformOledMenuDrawPixel(void* context, int x, int y, bool on) {
  LGFX_SSD1306* display = static_cast<LGFX_SSD1306*>(context);
  // Keep the argument 16-bit: LovyanGFX interprets uint16_t as RGB565.
  // A uint32_t literal is treated as RGB888 (0x0000FFFF = cyan), which
  // introduces unwanted Bayer dithering on the 1-bit SSD1306 panel.
  const uint16_t color565 = on ? 0xFFFF : 0x0000;
  display->drawPixel(x, y, color565);
}

static inline void platformOledMenuClear(void* context) {
  static_cast<LGFX_SSD1306*>(context)->fillScreen(0);
}

// Verifies at run time that the LovyanGFX panel buffer really is a page buffer and where logical (0,0) lands.
// Returns 0 = unknown (keep the per-pixel sink), 1 = identity page layout, 2 = rotated 180 degrees.
static inline int platformOledDirectProbe() {
  uint8_t* fb = oled.framebuffer();
  if (!fb) return 0;
  oled.fillScreen(0);
  oled.drawPixel(0, 0, (uint16_t)0xFFFF);
  int mode = 0;
  size_t ones = 0;
  for (size_t i = 0; i < 1024; ++i) ones += (fb[i] != 0);
  if (ones == 1) {
    if (fb[0] == 0x01) mode = 1;
    else if (fb[7 * 128 + 127] == 0x80) mode = 2;
  }
  oled.fillScreen(0);
  return mode;
}

// V63el: clean controller state on every init; the command list lives in ssd1306_clean.h (shared with oled2).
#include "../oled/ssd1306_clean.h"
static inline void platformSsd1306Clean() {
  uint8_t c[sizeof(SSD1306_CLEAN_CMDS)];
  memcpy_P(c, SSD1306_CLEAN_CMDS, sizeof c);
  oled.startWrite();
  for (unsigned i = 0; i < sizeof c; ++i) oled.writeCommand(c[i]);
  oled.endWrite();
  oled.setBrightness(oled.getBrightness());            // the library's own contrast (grey planes change 81h)
}

static inline bool platformBeginSsd1306Menu() {
  oled.configure(display_oled_sda, display_oled_scl, display_oled_addr);   // V63bs: pins found by displayDetect()
  displayI2cRecover(display_oled_sda, display_oled_scl);                     // V63em: free a stuck bus first
  oled_ready = oled.init();
  if (!oled_ready) {
    Serial.println(F("[OLED] LovyanGFX SSD1306 initialization failed"));
    return false;
  }
  platformSsd1306Clean();                               // V63el: clean state on every init (boot and re-init)
  oled.setAutoDisplay(false);
  oled.setRotation(2);
  oled.fillScreen(0);
  oled.display();
  Serial.println(F("[OLED] LovyanGFX SSD1306 initialized (scroll, fade, zoom off; geometry and timing reset)"));
  return true;
}

static inline bool platformPresentOledMenu(const uint8_t*, size_t) {
  if (!oled_ready) return false;
  // All menu pixels were drawn through LovyanGFX; flush its rotated buffer.
  oled.display(0, 0, 128, 64);
  return true;
}
#else
static bool oled_ready = false;
#endif

class LGFX_ESP8266_ST7735 : public lgfx::LGFX_Device {
  lgfx::Panel_ST7735S _panel_instance;
  lgfx::Bus_SPI       _bus_instance;

public:
  LGFX_ESP8266_ST7735(void) {
    {
      auto bcfg = _bus_instance.config();
      bcfg.spi_mode   = 0;
      bcfg.freq_write = LCD_SPI_FREQ;
#if defined(ESP32)
      bcfg.spi_host = SPI2_HOST;
#endif
      bcfg.freq_read  = 16000000;
      bcfg.pin_sclk   = LCD_SCK;
      bcfg.pin_mosi   = LCD_MOSI;
      bcfg.pin_miso   = LCD_MISO;
      bcfg.pin_dc     = LCD_DC;
      _bus_instance.config(bcfg);
      _panel_instance.setBus(&_bus_instance);
    }

    {
      auto pcfg = _panel_instance.config();
      pcfg.pin_cs           = LCD_CS;
      pcfg.pin_rst          = LCD_RST;
      pcfg.pin_busy         = -1;
      pcfg.panel_width      = 128;
      pcfg.panel_height     = 128;
      pcfg.offset_x         = 2;
      pcfg.offset_y         = 31;
      pcfg.offset_rotation  = 0;
      pcfg.readable         = false;
      pcfg.invert           = false;
      pcfg.rgb_order        = false;
      pcfg.dlen_16bit       = false;
      pcfg.bus_shared       = false;
      _panel_instance.config(pcfg);
    }

    setPanel(&_panel_instance);
  }
};

static LGFX_ESP8266_ST7735 lcd;

// Defined by device_ui.h (included after the engine); storage calls this while
// saving so the LCD remains informative during flash work.
static void platformSaveUiBegin(const char* label, unsigned percent, uint16_t barColor,
                                unsigned mapSide);
static void platformSaveUiProgress(const char* label, unsigned percent, uint16_t barColor,
                                   unsigned mapSide);
static void platformSaveUiClearMap(unsigned mapSide);
static void platformSaveUiPaintRect(unsigned x, unsigned y, unsigned w, unsigned h, uint8_t status);
static void platformSaveUiReset();


// Platform adapter: all rendering hot-path calls can inline on the ESP.
#define ENGINE_IRAM IRAM_ATTR
#define ENGINE_FLASH PROGMEM
using PlatformFile = File;
#define PLATFORM_SEEK_CUR SeekCur
#ifdef MINESPCLONE_STREAM_STATS
// Free heap sampled right after open / read returns, while the File object is still alive. Measures
// NET change at the sample point (what an open File holds), not peak transient allocation inside a
// call. Reported by worldStreamStatsReport().
#define MINESPCLONE_PLATFORM_IO_PROBE 1
static uint32_t g_io_heap_min = 0xFFFFFFFFUL, g_io_open_drop_max = 0, g_io_read_drop_max = 0, g_io_open_count = 0;
static inline void platformIoProbe(uint32_t before, bool isOpen) {
  const uint32_t now = ESP.getFreeHeap();
  if (now < g_io_heap_min) g_io_heap_min = now;
  const uint32_t drop = before > now ? before - now : 0;
  if (isOpen) { ++g_io_open_count; if (drop > g_io_open_drop_max) g_io_open_drop_max = drop; }
  else if (drop > g_io_read_drop_max) g_io_read_drop_max = drop;
}
#endif
static inline PlatformFile platformOpen(const char* p,const char* mode) {
  const uint32_t token=MinespcloneDiag::beginStorageOperation(MinespcloneDiag::STORAGE_OP_OPEN,0,p);
#ifdef MINESPCLONE_PLATFORM_IO_PROBE
  const uint32_t heapBefore=ESP.getFreeHeap();
#endif
  PlatformFile f=LittleFS.open(p,mode);
#ifdef MINESPCLONE_PLATFORM_IO_PROBE
  platformIoProbe(heapBefore,true);
#endif
  MinespcloneDiag::endStorageOperation(token,f?1U:0U);
  return f;
}
static inline size_t platformFileWrite(PlatformFile& f,const uint8_t* data,size_t len,const char* path=nullptr) {
  const uint32_t token=MinespcloneDiag::beginStorageOperation(MinespcloneDiag::STORAGE_OP_WRITE,(uint32_t)len,path);
  const size_t result=f.write(data,len);
  MinespcloneDiag::endStorageOperation(token,(uint32_t)result);
  return result;
}
static inline int platformFileRead(PlatformFile& f,uint8_t* data,size_t len,const char* path=nullptr) {
  const uint32_t token=MinespcloneDiag::beginStorageOperation(MinespcloneDiag::STORAGE_OP_READ,(uint32_t)len,path);
#ifdef MINESPCLONE_PLATFORM_IO_PROBE
  const uint32_t heapBefore=ESP.getFreeHeap();
#endif
  const int result=f.read(data,len);
#ifdef MINESPCLONE_PLATFORM_IO_PROBE
  platformIoProbe(heapBefore,false);
#endif
  MinespcloneDiag::endStorageOperation(token,result<0?MinespcloneDiag::STORAGE_RESULT_ERROR:(uint32_t)result);
  return result;
}
static inline size_t platformFileSize(PlatformFile& f,const char* path=nullptr) {
  const uint32_t token=MinespcloneDiag::beginStorageOperation(MinespcloneDiag::STORAGE_OP_SIZE,0,path);
  const size_t result=f.size();
  MinespcloneDiag::endStorageOperation(token,(uint32_t)result);
  return result;
}
static inline bool platformFileTruncate(PlatformFile& f,uint32_t size,const char* path=nullptr) {
  const uint32_t token=MinespcloneDiag::beginStorageOperation(MinespcloneDiag::STORAGE_OP_TRUNCATE,size,path);
#if defined(ESP8266)
  // ESP8266 Core 3.1.2 exposes File::truncate(); the ESP32 Arduino File API
  // does not, so that target fails closed rather than guessing at a backend.
  const bool result=f.truncate(size);
#else
  (void)f;(void)size;
  const bool result=false;
#endif
  MinespcloneDiag::endStorageOperation(token,result?1U:MinespcloneDiag::STORAGE_RESULT_ERROR);
  return result;
}
static inline bool platformFileSeek(PlatformFile& f,uint32_t offset,SeekMode mode,const char* path=nullptr) {
  const uint32_t token=MinespcloneDiag::beginStorageOperation(MinespcloneDiag::STORAGE_OP_SEEK,offset,path);
  const bool result=f.seek(offset,mode);
  MinespcloneDiag::endStorageOperation(token,result?1U:0U);
  return result;
}
static inline void platformFileFlush(PlatformFile& f,const char* path=nullptr) {
  const uint32_t token=MinespcloneDiag::beginStorageOperation(MinespcloneDiag::STORAGE_OP_FLUSH,0,path);
  f.flush();
  MinespcloneDiag::endStorageOperation(token,1U); // File::flush() exposes no status on this core.
}
static inline void platformFileClose(PlatformFile& f,const char* path=nullptr) {
  const uint32_t token=MinespcloneDiag::beginStorageOperation(MinespcloneDiag::STORAGE_OP_CLOSE,0,path);
  f.close();
  MinespcloneDiag::endStorageOperation(token,1U);
}
static inline bool platformFinishWrite(PlatformFile& f,const char* path=nullptr) {
  platformFileFlush(f,path);
  platformFileClose(f,path);
  return true;
}
static inline bool platformExists(const char* p) {
  const uint32_t token=MinespcloneDiag::beginStorageOperation(MinespcloneDiag::STORAGE_OP_EXISTS,0,p);
  const bool result=LittleFS.exists(p);
  MinespcloneDiag::endStorageOperation(token,result?1U:0U);
  return result;
}
static inline void platformMkdir(const char* p) {
  const uint32_t token=MinespcloneDiag::beginStorageOperation(MinespcloneDiag::STORAGE_OP_MKDIR,0,p);
  const bool result=LittleFS.mkdir(p);
  MinespcloneDiag::endStorageOperation(token,result?1U:0U);
}
static void platformRemoveDirectory(const char* path) {
#if defined(ESP32)
  const uint32_t openToken=MinespcloneDiag::beginStorageOperation(MinespcloneDiag::STORAGE_OP_DIR_OPEN,0,path);
  File dir=LittleFS.open(path);
  MinespcloneDiag::endStorageOperation(openToken,dir?1U:0U);
  if(!dir) return;
  for(File f=dir.openNextFile(); f; f=dir.openNextFile()) {
    String name=f.path(); f.close();
    const uint32_t removeToken=MinespcloneDiag::beginStorageOperation(MinespcloneDiag::STORAGE_OP_REMOVE,0,name.c_str());
    const bool removed=LittleFS.remove(name);
    MinespcloneDiag::endStorageOperation(removeToken,removed?1U:0U);
  }
  dir.close();
#else
  const uint32_t openToken=MinespcloneDiag::beginStorageOperation(MinespcloneDiag::STORAGE_OP_DIR_OPEN,0,path);
  Dir dir=LittleFS.openDir(path);
  MinespcloneDiag::endStorageOperation(openToken,1U);
  while(true) {
    const uint32_t nextToken=MinespcloneDiag::beginStorageOperation(MinespcloneDiag::STORAGE_OP_DIR_NEXT,0,path);
    const bool hasNext=dir.next();
    MinespcloneDiag::endStorageOperation(nextToken,hasNext?1U:0U);
    if(!hasNext) break;
    String name=String(path)+"/"+dir.fileName();
    const uint32_t removeToken=MinespcloneDiag::beginStorageOperation(MinespcloneDiag::STORAGE_OP_REMOVE,0,name.c_str());
    const bool removed=LittleFS.remove(name);
    MinespcloneDiag::endStorageOperation(removeToken,removed?1U:0U);
  }
#endif
  const uint32_t removeDirToken=MinespcloneDiag::beginStorageOperation(MinespcloneDiag::STORAGE_OP_RMDIR,0,path);
  const bool removedDir=LittleFS.rmdir(path);
  MinespcloneDiag::endStorageOperation(removeDirToken,removedDir?1U:0U);
}
static bool platformRemove(const char* p){
  const uint32_t token=MinespcloneDiag::beginStorageOperation(MinespcloneDiag::STORAGE_OP_REMOVE,0,p);
  const bool result=LittleFS.remove(p);
  MinespcloneDiag::endStorageOperation(token,result?1U:0U);
  return result;
}
static bool platformRename(const char* a,const char* b){
  const uint32_t token=MinespcloneDiag::beginStorageOperation(MinespcloneDiag::STORAGE_OP_RENAME,0,a,b);
  const bool result=LittleFS.rename(a,b);
  MinespcloneDiag::endStorageOperation(token,result?1U:0U);
  return result;
}
static bool platformNextDirty(const char* dir,char* out,size_t cap){
#if defined(ESP32)
 File folder=LittleFS.open(dir); if(!folder)return false;
 for(File f=folder.openNextFile();f;f=folder.openNextFile()) {String name=f.path();f.close();
#else
 const uint32_t openToken=MinespcloneDiag::beginStorageOperation(MinespcloneDiag::STORAGE_OP_DIR_OPEN,0,dir);
 Dir folder=LittleFS.openDir(dir);
 MinespcloneDiag::endStorageOperation(openToken,1U);
 while(true) {
  const uint32_t nextToken=MinespcloneDiag::beginStorageOperation(MinespcloneDiag::STORAGE_OP_DIR_NEXT,0,dir);
  const bool hasNext=folder.next();
  MinespcloneDiag::endStorageOperation(nextToken,hasNext?1U:0U);
  if(!hasNext)break;
  String name=folder.fileName();
#endif
 if(!name.startsWith("/"))name=String(dir)+"/"+name;
 if(name.endsWith("_dirty.r55")){name.remove(name.length()-10);name+=".r55";if(name.length()>=cap)return false;strcpy(out,name.c_str());return true;}}
 return false;
}
static inline void platformYield();
// Visit each candidate region file once. The storage layer validates exact
// filename suffixes and coordinates.
using PlatformRegionVisitor = void (*)(const char*,void*);
static void platformVisitRegionFiles(const char* dir,PlatformRegionVisitor visit,void* context){
 if(!visit)return;
#if defined(ESP32)
 File folder=LittleFS.open(dir);if(!folder)return;
 for(File f=folder.openNextFile();f;f=folder.openNextFile()){String name=f.path();f.close();
#else
 const uint32_t openToken=MinespcloneDiag::beginStorageOperation(MinespcloneDiag::STORAGE_OP_DIR_OPEN,0,dir);
 Dir folder=LittleFS.openDir(dir);
 MinespcloneDiag::endStorageOperation(openToken,1U);
 while(true){
  const uint32_t nextToken=MinespcloneDiag::beginStorageOperation(MinespcloneDiag::STORAGE_OP_DIR_NEXT,0,dir);
  const bool hasNext=folder.next();
  MinespcloneDiag::endStorageOperation(nextToken,hasNext?1U:0U);
  if(!hasNext)break;
  String name=String(dir)+"/"+folder.fileName();
#endif
  int slash=name.lastIndexOf('/');String base=slash>=0?name.substring(slash+1):name;
  if(!base.startsWith("r_")||!(base.endsWith(".r55")||base.endsWith("_dirty.r55")))continue;
  visit(name.c_str(),context);platformYield();
 }
}

static inline uint32_t platformFreeHeap() { return ESP.getFreeHeap(); }
// V63ga: Memory diag. Largest single block malloc can still get, heap fragmentation (%), free stack of the loop task.
static inline uint32_t platformMaxFreeBlock() {
#if defined(ESP32)
  return ESP.getMaxAllocHeap();
#else
  return ESP.getMaxFreeBlockSize();
#endif
}
static inline uint8_t platformHeapFragPct() {
#if defined(ESP32)
  const uint32_t f = ESP.getFreeHeap(), b = ESP.getMaxAllocHeap();
  return f ? (uint8_t)(100U - (uint32_t)((uint64_t)b * 100U / f)) : 0;
#else
  return ESP.getHeapFragmentation();
#endif
}
// V63gd: Memory view > Firmware. Section sizes from the linker symbols (ESP8266), sketch and flash sizes.
// 0 = not known on this platform (the page shows n/a).
#if defined(ESP8266) && !defined(MINESPCLONE_HOST_MOCK)
extern "C" char _text_start[], _text_end[], _data_start[], _heap_start[];
#endif
static inline uint32_t platformIramUsed() {
#if defined(ESP8266) && !defined(MINESPCLONE_HOST_MOCK)
  return (uint32_t)(_text_end - _text_start);
#elif defined(MINESPCLONE_HOST_MOCK)
  return 32435U;
#else
  return 0;
#endif
}
static inline uint32_t platformIramTotal() {
#if defined(MMU_IRAM_SIZE)
  return MMU_IRAM_SIZE;
#else
  return 32768U;
#endif
}
static inline uint32_t platformDramStatic() {      // data + rodata + bss: what the firmware takes before the heap
#if defined(ESP8266) && !defined(MINESPCLONE_HOST_MOCK)
  return (uint32_t)(_heap_start - _data_start);
#elif defined(MINESPCLONE_HOST_MOCK)
  return 44576U;
#else
  return 0;
#endif
}
static inline uint32_t platformDramTotal() { return 81920U; }   // ESP8266 user DRAM 0x3FFE8000..0x3FFFC000
static inline uint32_t platformHeapTotal() {       // the whole heap region (free + in use)
#if defined(ESP32)
  return ESP.getHeapSize();
#elif defined(ESP8266) && !defined(MINESPCLONE_HOST_MOCK)
  return (uint32_t)(0x3FFFC000UL - (uintptr_t)_heap_start);
#else
  return 37344U;
#endif
}
static inline uint32_t platformFlashChipSize() {    // V63gg: the ESP32 core has no getFlashChipRealSize
#if defined(ESP32)
  return ESP.getFlashChipSize();
#else
  return ESP.getFlashChipRealSize();
#endif
}
static inline uint32_t platformFreeStack() {
#if defined(ESP32)
  return (uint32_t)uxTaskGetStackHighWaterMark(nullptr);   // lowest free stack of this task so far (bytes on ESP32)
#else
  return ESP.getFreeContStack();
#endif
}
static inline uint32_t platformMicros() { return micros(); }
// ESP8266 yield() panics when called outside the Arduino continuation (CONT),
// which can happen when filesystem work is reached from an SDK SYS callback.
// esp_yield() always schedules CONT and only suspends when suspension is legal.
static inline void platformYield() {
#if defined(ESP8266)
  esp_yield();
#else
  yield();
#endif
}
// During save phase 1/2, consume input without allowing cancellation. During
// compaction, a second M press requests a stop after the active region commits.
static inline bool platformSavePollCancel(bool allowCancel) {
  bool cancel=false;
  while(Serial.available()>0) {
    const char c=(char)Serial.read();
    if(allowCancel&&(c=='m'||c=='M')) cancel=true;
  }
  return cancel;
}
static inline uint8_t platformReadByte(const uint8_t* p) { return pgm_read_byte(p); }
static inline uint32_t platformReadWord(const uint32_t* p) { return pgm_read_dword(p); }
#if defined(ESP8266)
// ESP8266 keeps string literals in RAM unless they are PSTR(). A log format string is read once and
// discarded, so keep it in flash: platformLog("fmt", ...) and platformSerialPrintf("fmt", ...) take
// a string LITERAL (not a variable or ?: expression) and read it with the *_P printf family.
static void platformLogImpl_P(const char* format_P, ...);
#define platformLog(fmt, ...) platformLogImpl_P(PSTR(fmt), ##__VA_ARGS__)
#else
static void platformLogImpl(const char* format, ...);
#define platformLog(...) platformLogImpl(__VA_ARGS__)
#endif
// V64ap: game pixels go straight to the panel window (setWindow + writePixels) inside the caller's startWrite.
// pushImage() clipped, built a pixelcopy and walked LGFXBase::pushImage -> writeImage -> Panel_LCD on every
// line or column, a top flash-miss path on the Arduino build in espemu. The renderers only push rectangles that lie
// on the screen; setSwapBytes(true) (device_app.h) is the same RGB565 order as writePixels(..., true).
static inline void platformLcdPixels(int x,int y,int w,int h,const uint16_t* pixels) {
  lcd.setWindow(x, y, x + w - 1, y + h - 1);
  lcd.writePixels(pixels, (int32_t)(w * h), true);
}
#if MINESPCLONE_SSD1306_MENU
// OLED gameplay (V63bs: chosen at boot): the renderer's RGB565 strips are dithered straight into the 1-bit
// canvas (device_ui.h). TFT/dual modes push to the LCD as before.
static void oledGameplayPixels(int x, int y, int w, int h, const uint16_t* pixels);
static inline void platformBeginPixels() { if (!output_on_oled) lcd.startWrite(); }
static inline void platformEndPixels() { if (!output_on_oled) lcd.endWrite(); }
static inline void platformPixels(int x,int y,int w,int h,uint16_t* pixels) {
  if (output_on_oled) oledGameplayPixels(x,y,w,h,pixels); else platformLcdPixels(x,y,w,h,pixels);
}
#else
static inline void platformBeginPixels() { lcd.startWrite(); }
static inline void platformEndPixels() { lcd.endWrite(); }
static inline void platformPixels(int x,int y,int w,int h,uint16_t* pixels) { platformLcdPixels(x,y,w,h,pixels); }
#endif
