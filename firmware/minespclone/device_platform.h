#pragma once
// Arduino display and filesystem platform adapter.
// Set MINESPCLONE_SSD1306_MENU=1 to use the Adafruit SSD1306 backend for menus.
#ifndef MINESPCLONE_SSD1306_MENU
#define MINESPCLONE_SSD1306_MENU 0
#endif
#ifndef MINESPCLONE_SSD1306_MENU_ONLY
#define MINESPCLONE_SSD1306_MENU_ONLY 0
#endif

/**
 * ============================================================================
 * ESP8266 VOXEL SANDBOX ENGINE (ST7735 128x128 + LovyanGFX + WebGL Server)
 * ============================================================================
 */

#include <Arduino.h>
#include <EEPROM.h>
#include <FS.h>
#include <LittleFS.h>
#include <math.h>
#include <string.h>
#include <new>
#if MINESPCLONE_SSD1306_MENU
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include "device_oled_transport.h"
#endif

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
// Common I2C pins for the supported reference boards. Override these macros
// before compiling if your board uses different pins.
#ifndef MINESPCLONE_SSD1306_SDA
  #if defined(ESP8266)
    #define MINESPCLONE_SSD1306_SDA 4  // Wemos D1 mini: D2 / GPIO4
  #elif defined(ESP32)
    #define MINESPCLONE_SSD1306_SDA 21 // Classic ESP32 DevKit
  #endif
#endif
#ifndef MINESPCLONE_SSD1306_SCL
  #if defined(ESP8266)
    #define MINESPCLONE_SSD1306_SCL 5  // Wemos D1 mini: D1 / GPIO5
  #elif defined(ESP32)
    #define MINESPCLONE_SSD1306_SCL 22 // Classic ESP32 DevKit
  #endif
#endif
#ifndef MINESPCLONE_SSD1306_I2C_ADDRESS
#define MINESPCLONE_SSD1306_I2C_ADDRESS 0x3C
#endif
#ifndef MINESPCLONE_SSD1306_I2C_HZ
#define MINESPCLONE_SSD1306_I2C_HZ 400000UL
#endif
static Adafruit_SSD1306 oled(128, 64, &Wire, -1);
static bool oled_ready = false;

static inline bool platformBeginSsd1306Menu() {
  Wire.begin(MINESPCLONE_SSD1306_SDA, MINESPCLONE_SSD1306_SCL);
  Wire.setClock(MINESPCLONE_SSD1306_I2C_HZ);
  // Probe the configured address explicitly: Adafruit begin() primarily
  // reports framebuffer allocation, not a guaranteed I2C acknowledgement.
  Wire.beginTransmission(MINESPCLONE_SSD1306_I2C_ADDRESS);
  const uint8_t i2cStatus = Wire.endTransmission();
  if (i2cStatus != 0) {
    Serial.printf("[OLED] No I2C ACK at 0x%02X (Wire status %u)\n",
                  MINESPCLONE_SSD1306_I2C_ADDRESS, i2cStatus);
    oled_ready = false;
    return false;
  }
  // Wire was configured above with board-specific pins, so prevent begin()
  // from reinitializing the bus with default pins.
  oled_ready = oled.begin(SSD1306_SWITCHCAPVCC,
                          MINESPCLONE_SSD1306_I2C_ADDRESS);
  if (!oled_ready) {
    Serial.println(F("[OLED] SSD1306 framebuffer allocation failed"));
    return false;
  }
  // Show initial display buffer contents on the screen --
  // the library initializes this with an Adafruit splash screen.
  Serial.println(F("[OLED] SSD1306 initialized"));
  oled.clearDisplay();
  oled.display();
  return true;
}

static inline bool platformPresentOledMenu(const uint8_t* framebuffer, size_t bytes) {
  if (!oled_ready) return false;
  return oledTransferMenuFrame(oled, framebuffer, bytes);
}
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
static void platformSaveUiDraw(const char* label, unsigned percent, uint16_t barColor,
                               const uint8_t* packedMap, unsigned mapSide);
static void platformSaveUiProgress(const char* label, unsigned percent, uint16_t barColor,
                                   unsigned mapSide);
static void platformSaveUiReset();


// Platform adapter: all rendering hot-path calls can inline on the ESP.
#define ENGINE_IRAM IRAM_ATTR
#define ENGINE_FLASH PROGMEM
using PlatformFile = File;
#define PLATFORM_SEEK_CUR SeekCur
static inline PlatformFile platformOpen(const char* p,const char* mode) { return LittleFS.open(p,mode); }
static inline bool platformFinishWrite(PlatformFile& f) { f.flush(); f.close(); return true; }
static inline bool platformExists(const char* p) { return LittleFS.exists(p); }
static inline void platformMkdir(const char* p) { LittleFS.mkdir(p); }
static void platformRemoveDirectory(const char* path) {
#if defined(ESP32)
  File dir=LittleFS.open(path); if(!dir) return;
  for(File f=dir.openNextFile(); f; f=dir.openNextFile()) { String name=f.path(); f.close(); LittleFS.remove(name); }
  dir.close();
#else
  Dir dir=LittleFS.openDir(path);
  while(dir.next()) { String name=String(path)+"/"+dir.fileName(); LittleFS.remove(name); }
#endif
  LittleFS.rmdir(path);
}
static bool platformRemove(const char* p){return LittleFS.remove(p);}
static bool platformRename(const char* a,const char* b){return LittleFS.rename(a,b);}
static bool platformNextDirty(const char* dir,char* out,size_t cap){
#if defined(ESP32)
 File folder=LittleFS.open(dir); if(!folder)return false;
 for(File f=folder.openNextFile();f;f=folder.openNextFile()) {String name=f.path();f.close();
#else
 Dir folder=LittleFS.openDir(dir);while(folder.next()){String name=folder.fileName();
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
 Dir folder=LittleFS.openDir(dir);while(folder.next()){String name=String(dir)+"/"+folder.fileName();
#endif
  int slash=name.lastIndexOf('/');String base=slash>=0?name.substring(slash+1):name;
  if(!base.startsWith("r_")||!(base.endsWith(".r55")||base.endsWith("_dirty.r55")))continue;
  visit(name.c_str(),context);platformYield();
 }
}

static inline uint32_t platformFreeHeap() { return ESP.getFreeHeap(); }
static inline uint32_t platformMicros() { return micros(); }
static inline void platformYield() { yield(); }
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
#define platformLog(...) Serial.printf(__VA_ARGS__)
static inline void platformBeginPixels() { lcd.startWrite(); }
static inline void platformEndPixels() { lcd.endWrite(); }
static inline void platformPixels(int x,int y,int w,int h,uint16_t* pixels) { lcd.pushImage(x,y,w,h,pixels); }
