#pragma once
// SSD1306 "clean state" command list (V63el), shared by the platform init (device_platform.h) and the grey modes
// (oled_2bit_core.h, which also prepends it to every grey session's setup, I2C and SPI alike).
// Commands from the SSD1306 datasheet Rev 1.5 (Aug 2010); 23h and D6h were added in Rev 1.2.
#include <stdint.h>
#if (defined(ESP8266) || defined(ESP32)) && !defined(MINESPCLONE_HOST_MOCK)
  #include <pgmspace.h>
#endif
#ifndef PROGMEM
  #define PROGMEM
#endif

// V63el: put the controller back into a known state. The module has no reset pin, so any mode a stray command
// switched on (garbage on the bus, e.g. the swapped dual-SPI lines before V63eg) stays until power-off, and the
// library's init does not cover the SSD1306 Rev 1.2+ "advance graphic" commands. Order matters: scrolling first
// (RAM access is prohibited while it runs), then fade/blink (23h) and zoom (D6h), then the panel geometry the
// grey modes rely on (64 MUX, no offset, start line 0, full vertical-scroll area), RAM display, normal (not
// inverted), the timing/drive defaults (= oled2 settingsDefault(): D5 80, D9 F1, DB 40) and display ON.
// Remap, COM scan, COM pins and the charge pump stay as the library's init set them.
static const uint8_t SSD1306_CLEAN_CMDS[] PROGMEM = {
  // V63em: 6 x NOP first. A STOP resets the I2C receiver but not a command still waiting for its parameters; the
  // longest command (26h/27h scroll setup) takes 6, so any half-received command eats these and the real list
  // below is parsed from its first byte. With nothing pending they do nothing.
  0xE3, 0xE3, 0xE3, 0xE3, 0xE3, 0xE3,
  0x2E,                    // deactivate scroll
  0x23, 0x00,              // fade out / blinking off
  0xD6, 0x00,              // zoom in off
  0xA8, 0x3F,              // 64 MUX
  0xD3, 0x00,              // display offset 0
  0x40,                    // display start line 0
  0xA3, 0x00, 0x40,        // vertical scroll area: 0 fixed rows, 64 scrolling rows (reset value)
  0xA4,                    // display follows RAM (not entire display ON)
  0xA6,                    // normal (not inverse)
  0xD5, 0x80,              // clock divide 1, oscillator 8
  0xD9, 0xF1,              // pre-charge phase 1 = 1, phase 2 = 15
  0xDB, 0x40,              // VCOMH deselect level
  0xAF                     // display ON
};
static const unsigned SSD1306_CLEAN_LEN = sizeof(SSD1306_CLEAN_CMDS);
