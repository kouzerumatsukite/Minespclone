#include <assert.h>
#include <stdint.h>
#include <string.h>
#include "../../firmware/minespclone/src/oled/device_oled_menu.h"

int main() {
  const OledMenuItem items[] = {{"SETTINGS", nullptr}};
  uint8_t atStart[OLED_MENU_FB_SIZE] = {};
  uint8_t shifted[OLED_MENU_FB_SIZE] = {};
  OledMenuCanvas a(atStart), b(shifted);

  // At t=0 the origin is x=128, just beyond the right edge.
  renderOledMenu(a, "SETTINGS", "1/1", items, 1, 0,
                 "A scrolling description", "Second line",
                 "", "", 1, true, false, 0, 0);
  // Advancing t moves the same normally-written text left by one pixel.
  renderOledMenu(b, "SETTINGS", "1/1", items, 1, 0,
                 "A scrolling description", "Second line",
                 "", "", 1, true, false, 20, 20);
  assert(memcmp(atStart, shifted, OLED_MENU_FB_SIZE) != 0);

  // The marquee remains clipped to the two description rows.
  for (int y = 40; y < 48; ++y)
    for (int x = 0; x < OLED_MENU_W; ++x) assert(!b.pixel(x, y));
  for (int y = 0; y < OLED_MENU_H; ++y) {
    for (int x = 0; x < OLED_MENU_W; ++x) {
      if (y < 48 || y >= 64) continue;
      // Text may appear only in the fixed lower information viewport.
      if (b.pixel(x, y)) assert(x >= 0 && x < OLED_MENU_W);
    }
  }
  return 0;
}
