#pragma once
// V63bs: which display(s) this boot drives, decided at run time so one firmware fits every wiring.
//
// Wirings and probe order: see the SSD1306 pin block in device_platform.h (V63bt). In short, on a Wemos D1 mini:
//   OLED on D7/D6 (MOSI/MISO)  -> OLED only, 2-bit mode possible later
//   OLED on D4/D6 + TFT        -> dual: menus on the OLED, game on the TFT
//   OLED on D2/D1 (I2C default, = TFT CS/DC) -> OLED only
//   nothing answers            -> TFT only
// Build flag MINESPCLONE_DISPLAY forces a mode: 0 auto (default), 1 TFT, 2 OLED only, 3 dual. The older flags still
// work: MINESPCLONE_SSD1306_MENU_ONLY=1 forces OLED only, MINESPCLONE_SSD1306_MENU=0 forces TFT.
#include <stdint.h>

enum DisplayMode : uint8_t { DISPLAY_TFT = 0, DISPLAY_OLED = 1, DISPLAY_DUAL = 2 };
enum DisplayWiring : uint8_t { WIRING_NONE = 0, WIRING_SPI_HEADER, WIRING_DUAL, WIRING_I2C_DEFAULT, WIRING_I2S_HEADER };   // V64ab: I2S header = SDA GPIO3 (I2S DOUT), SCL GPIO2 (I2S WS)

#ifndef MINESPCLONE_DISPLAY
  #if defined(MINESPCLONE_SSD1306_MENU_ONLY) && MINESPCLONE_SSD1306_MENU_ONLY
    #define MINESPCLONE_DISPLAY 2
  #elif defined(MINESPCLONE_SSD1306_MENU) && !MINESPCLONE_SSD1306_MENU
    #define MINESPCLONE_DISPLAY 1
  #else
    #define MINESPCLONE_DISPLAY 0
  #endif
#endif

// Start-up value is the forced mode (or OLED-only for a forced-OLED build); auto builds overwrite it in setup().
static uint8_t display_mode = MINESPCLONE_DISPLAY == 2 ? DISPLAY_OLED : MINESPCLONE_DISPLAY == 3 ? DISPLAY_DUAL : DISPLAY_TFT;
static uint8_t display_oled_addr = 0x3C;     // address that answered
static int8_t display_oled_sda = -1, display_oled_scl = -1;
static uint8_t display_wiring = WIRING_NONE;  // which pin pair the SSD1306 answered on (or was forced to)
// True when the game itself is drawn on the 1-bit OLED (OLED-only mode). Set in setup() after displayDetect().
static bool output_on_oled = MINESPCLONE_DISPLAY == 2;

static inline bool displayOledOnly() { return display_mode == DISPLAY_OLED; }
static inline bool displayHasOled() { return display_mode != DISPLAY_TFT; }
static inline bool displayHasTft() { return display_mode != DISPLAY_OLED; }
static inline const char* displayModeName() {
  return display_mode == DISPLAY_OLED ? "OLED" : display_mode == DISPLAY_DUAL ? "OLED+TFT" : "TFT";
}
// Only the SPI-header wiring can later drive the panel from the SPI FIFO (2-bit mode).
static inline bool displayOled2BitCapable() { return display_mode == DISPLAY_OLED && display_wiring == WIRING_SPI_HEADER; }
// V64ab: the I2S wiring (OLED on GPIO3 / GPIO2) drives the same grey modes through the I2S transmitter instead.
static inline bool displayOledI2sCapable() { return display_mode == DISPLAY_OLED && display_wiring == WIRING_I2S_HEADER; }
static inline const char* displayWiringName(uint8_t w) {
  return w == WIRING_SPI_HEADER ? "on the SPI header" : w == WIRING_DUAL ? "on the dual pins"
       : w == WIRING_I2C_DEFAULT ? "on the I2C default pins" : w == WIRING_I2S_HEADER ? "on the I2S pins" : "not found";
}
