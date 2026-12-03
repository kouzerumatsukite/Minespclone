#include <assert.h>
#include <stdio.h>
#include "../../firmware/minespclone/device_oled_menu.h"

static_assert(OLED_MENU_FB_SIZE == 1024, "SSD1306 128x64 framebuffer must be 1024 bytes");

int main() {
  uint8_t framebuffer[OLED_MENU_FB_SIZE] = {};
  OledMenuCanvas canvas(framebuffer);
  assert(OledMenuCanvas::textWidth("iii") < OledMenuCanvas::textWidth("WWW"));
  const OledMenuItem items[] = {
    {"PLAY GAME", nullptr},
    {"ENGINE SETTINGS", nullptr},
    {"RENDER SETTINGS", nullptr},
    {"WI-FI SETTINGS", nullptr}
  };

  int top = renderOledMenu(canvas, "MINESPCLONE", items, 4, 0,
                           "FREE 42KB WS:1", "AP 192.168.4.1");
  assert(top == 0);
  // SSD1306 page-major storage and the fixed HUD/menu separators.
  for (int x = 0; x < OLED_MENU_W; ++x) {
    assert(canvas.pixel(x, 15));
    assert(canvas.pixel(x, 40));
  }
  // First row selected: its background is lit, while the second row remains text-only.
  assert(canvas.pixel(0, 17));
  assert(!canvas.pixel(0, 28));
  // The title and information rows contain visible glyph pixels.
  bool titleInk = false, infoInk = false;
  for (int y = 0; y < 15; ++y)
    for (int x = 0; x < OLED_MENU_W; ++x) titleInk |= canvas.pixel(x, y);
  for (int y = 44; y < 62; ++y)
    for (int x = 0; x < OLED_MENU_W; ++x) infoInk |= canvas.pixel(x, y);
  assert(titleInk && infoInk);

  // Variable-width font clipping must not leak pixels beyond the requested text region.
  canvas.clear();
  canvas.drawTextClipped(10, 20, "WWWWWWWW", true, 12);
  for (int y = 20; y < 27; ++y)
    for (int x = 22; x < OLED_MENU_W; ++x)
      assert(!canvas.pixel(x, y));

  top = renderOledMenu(canvas, "RENDER SETTINGS", items, 4, 2, "RAY STEPS 32", "LOWER = FASTER");
  assert(top == 1);
  // Cursor 2 is the second visible row after scrolling one item.
  assert(canvas.pixel(0, 28));
  assert(!canvas.pixel(0, 17));

  // Moving upward biases the selected item to the first visible row.
  top = renderOledMenu(canvas, "RENDER SETTINGS", items, 4, 2,
                       "RAY STEPS 32", "LOWER = FASTER", -1);
  assert(top == 2);
  assert(canvas.pixel(0, 17));
  assert(!canvas.pixel(0, 28));

  const OledMenuItem one[] = {{"BACK", nullptr}};
  top = renderOledMenu(canvas, "WI-FI", one, 1, 0, "AP 192.168.4.1", "STA NOT CONNECTED");
  assert(top == 0);
  assert(canvas.pixel(0, 17));
  assert(!canvas.pixel(0, 28));

  const OledMenuItem many[] = {
    {"ITEM 0", nullptr}, {"ITEM 1", nullptr}, {"ITEM 2", nullptr}, {"ITEM 3", nullptr},
    {"ITEM 4", nullptr}, {"ITEM 5", nullptr}, {"ITEM 6", nullptr}, {"ITEM 7", nullptr}
  };
  for (int cursor = 0; cursor < 8; ++cursor) {
    top = renderOledMenu(canvas, "SCROLL TEST", many, 8, cursor, "INFO LINE ONE", "INFO LINE TWO");
    assert(top >= 0 && top <= 6);
    const int selectedY = cursor == top ? 17 : 28;
    assert(canvas.pixel(0, selectedY));
    assert(!canvas.pixel(0, selectedY == 17 ? 28 : 17));
  }

  printf("OLED menu layout tests: PASS (128x64, 2 menu rows, 2 info rows)\n");
  return 0;
}
