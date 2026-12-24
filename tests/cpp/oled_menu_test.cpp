#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../../firmware/minespclone/src/oled/device_oled_menu.h"

static_assert(OLED_MENU_FB_SIZE == 1024, "SSD1306 128x64 framebuffer must be 1024 bytes");

int main() {
  uint8_t framebuffer[OLED_MENU_FB_SIZE] = {};
  OledMenuCanvas canvas(framebuffer);
  assert(OledMenuCanvas::textWidth("iii") < OledMenuCanvas::textWidth("WWW"));
  const OledMenuItem items[] = {
    {"PLAY GAME", nullptr}, {"ENGINE SETTINGS", nullptr},
    {"RENDER SETTINGS", nullptr}, {"WI-FI SETTINGS", nullptr}
  };

  int top = renderOledMenu(canvas, "MINESPCLONE MENU", "1/4", items, 4, 0,
                           "Open a saved world or set up a world.",
                           "Choose slot and mode before entering.",
                           "STA 192.168.1.100", "AP 192.168.4.1 WS:1 FREE:42K",
                           1, false, true);
  assert(top == 0);
  for (int x = 0; x < OLED_MENU_W; ++x) {
    assert(canvas.pixel(x, 15));
  }
  assert(canvas.pixel(0, 17));
  assert(!canvas.pixel(0, 27));
  bool titleInk = false, hudInk = false;
  for (int y = 4; y < 12; ++y)
    for (int x = 0; x < OLED_MENU_W; ++x) titleInk |= canvas.pixel(x, y);
  for (int y = 56; y < 64; ++y)
    for (int x = 0; x < OLED_MENU_W; ++x) hudInk |= canvas.pixel(x, y);
  assert(titleInk && hudInk);
  for (int x = 0; x < OLED_MENU_W; ++x) assert(!canvas.pixel(x, 47));
  uint8_t mainExpectedFb[OLED_MENU_FB_SIZE] = {};
  OledMenuCanvas mainExpected(mainExpectedFb);
  renderOledMenu(mainExpected, "MINESPCLONE MENU", "1/4", items, 4, 0,
                 "", "", "STA 192.168.1.100", "AP 192.168.4.1 WS:1 FREE:42K",
                 1, false, true);
  assert(memcmp(framebuffer, mainExpectedFb, OLED_MENU_FB_SIZE) == 0);

  canvas.clear();
  canvas.drawTextClipped(10, 20, "WWWWWWWW", true, 12);
  for (int y = 20; y < 27; ++y)
    for (int x = 22; x < OLED_MENU_W; ++x) assert(!canvas.pixel(x, y));

  top = renderOledMenu(canvas, "RENDER SETTINGS", "3/4", items, 4, 2,
                       "Higher values trace rays farther.", "More work per pixel; lower is faster.",
                       "STA OFFLINE", "AP 192.168.4.1 WS:0 FREE:40K", 1, true, false, OLED_MARQUEE_HOME_PX);
  assert(top == 1);
  assert(canvas.pixel(0, 27));
  assert(!canvas.pixel(0, 17));
  bool innerDescriptionInk = false, innerHudInk = false;
  for (int y = 48; y < 56; ++y)
    for (int x = 0; x < OLED_MENU_W; ++x) innerDescriptionInk |= canvas.pixel(x, y);
  for (int y = 56; y < 64; ++y)
    for (int x = 0; x < OLED_MENU_W; ++x) innerHudInk |= canvas.pixel(x, y);
  assert(innerDescriptionInk && !innerHudInk);
  uint8_t innerExpectedFb[OLED_MENU_FB_SIZE] = {};
  OledMenuCanvas innerExpected(innerExpectedFb);
  renderOledMenu(innerExpected, "RENDER SETTINGS", "3/4", items, 4, 2,
                 "Higher values trace rays farther.", "More work per pixel; lower is faster.",
                 "", "", 1, true, false, OLED_MARQUEE_HOME_PX);
  assert(memcmp(framebuffer, innerExpectedFb, OLED_MENU_FB_SIZE) == 0);

  top = renderOledMenu(canvas, "RENDER SETTINGS", "3/4", items, 4, 2,
                       "Shared ray planes.", "True pitch and cached traversal.",
                       "STA OFFLINE", "AP 192.168.4.1 WS:0 FREE:40K", -1, true, false);
  assert(top == 1);  // Last window is clamped to three rows.
  assert(!canvas.pixel(0, 17));
  assert(canvas.pixel(0, 27));

  const OledMenuItem one[] = {{"BACK", nullptr}};
  top = renderOledMenu(canvas, "WI-FI SETTINGS", "1/1", one, 1, 0,
                       "", "", "STA OFFLINE", "AP 192.168.4.1 WS:0 FREE:40K", 1, true, false, OLED_MARQUEE_HOME_PX);
  assert(top == 0);
  assert(canvas.pixel(0, 17));
  assert(!canvas.pixel(0, 27));

  const OledMenuItem many[] = {
    {"ITEM 0", nullptr}, {"ITEM 1", nullptr}, {"ITEM 2", nullptr}, {"ITEM 3", nullptr},
    {"ITEM 4", nullptr}, {"ITEM 5", nullptr}, {"ITEM 6", nullptr}, {"ITEM 7", nullptr}
  };
  for (int cursor = 0; cursor < 8; ++cursor) {
    top = renderOledMenu(canvas, "SCROLL TEST", "1/8", many, 8, cursor,
                         "DESCRIPTION", "DETAILS", "STA OFFLINE", "AP 192.168.4.1 WS:0 FREE:40K", 1, true, false, OLED_MARQUEE_HOME_PX);
    assert(top >= 0 && top <= 5);
    assert(cursor >= top && cursor < top + 3);
    for (int row = 0; row < 3; ++row)
      assert(canvas.pixel(0, 17 + 10*row) == (top + row == cursor));
  }

  printf("OLED menu layout tests: PASS (16-row title band; separator y=15; bottom HUD without divider; inner descriptions; 3 menu rows)\n");
  return 0;
}
