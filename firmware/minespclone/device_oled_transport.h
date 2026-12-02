#pragma once
// Thin adapter for Adafruit_SSD1306. The menu canvas is already in the
// SSD1306 page-major layout, so it can bind directly or copy before flushing.
#include "device_oled_menu.h"
#include <string.h>

template <typename Display>
static inline bool oledTransferMenuFrame(Display& display,
                                         const uint8_t* framebuffer,
                                         size_t framebufferBytes) {
  if (!framebuffer || framebufferBytes < OLED_MENU_FB_SIZE) return false;
  if (display.width() != OLED_MENU_W || display.height() != OLED_MENU_H) return false;
  uint8_t* target = display.getBuffer();
  if (!target) return false;
  // In OLED-only mode the canvas can bind directly to getBuffer(), avoiding
  // a second 1 KiB framebuffer and the copy. Dual-display preview still copies.
  if (target != framebuffer) memcpy(target, framebuffer, OLED_MENU_FB_SIZE);
  display.display();
  return true;
}
