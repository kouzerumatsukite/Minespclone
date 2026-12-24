#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "../../firmware/minespclone/src/oled/device_oled_menu.h"

int main() {
  uint8_t panelFramebuffer[OLED_MENU_FB_SIZE] = {};
  OledMenuCanvas canvas;
  canvas.bind(panelFramebuffer); // Same direct-buffer contract used by the LovyanGFX SSD1306 panel.

  const OledMenuItem items[] = {
    {"PLAY GAME", nullptr},
    {"ENGINE SETTINGS", nullptr},
    {"RENDER SETTINGS", nullptr},
    {"WI-FI SETTINGS", nullptr}
  };
  renderOledMenu(canvas, "MINESPCLONE", "2/4", items, 4, 1,
                 "Description line one", "Description line two",
                 "STA OFFLINE", "AP 192.168.4.1 WS:0 FREE:40K");

  assert(canvas.pixels == panelFramebuffer);
  assert(memcmp(panelFramebuffer, canvas.pixels, OLED_MENU_FB_SIZE) == 0);
  assert((panelFramebuffer[1 * OLED_MENU_W] & 0x80U) != 0); // Yellow title-panel separator at row 15.
  bool titlePixels = false;
  for (unsigned i = 0; i < OLED_MENU_W; ++i) titlePixels |= panelFramebuffer[i] != 0;
  assert(titlePixels); // Variable-width title glyphs are written into page 0.

  // Direct panel-buffer mutation remains visible to the canvas without a copy.
  canvas.clear();
  canvas.setPixel(0, 0);
  canvas.setPixel(127, 63);
  canvas.setPixel(42, 16);
  assert(panelFramebuffer[0] == 0x01);
  assert(panelFramebuffer[2 * OLED_MENU_W + 42] == 0x01);
  assert(panelFramebuffer[7 * OLED_MENU_W + 127] == 0x80);

  OledMenuCanvas unavailable;
  assert(!unavailable.pixels);
  assert(renderOledMenu(unavailable, "NO BUFFER", "1/4", items, 4, 0,
                        "", "", "STA OFFLINE", "AP 192.168.4.1 WS:0 FREE:40K") == 0);
  puts("OLED panel-buffer tests: PASS (LovyanGFX direct 1-bit buffer binding, no copy)");
  return 0;
}
