// V63dz: Experimental > OLED Special Mode on an OLED-only board: menu rows, the 2-bit demo over the I2C transport
// (plane order and contrast, the gradient bands, menu blocked while it runs, any key returns and the panel is set up
// again), and a 2-bit gameplay session ended by the first menu frame.
// Run from tests/ui/run.sh, or:
//   g++ -std=gnu++17 -w -O0 -Itests/ui/mock -I. tests/ui/oled2_menu_test.cpp -o /tmp/oled2 && /tmp/oled2
#define ESP8266 1
#define ARDUINO_ARCH_ESP8266 1
#include "mock/Arduino.h"
#include "../../firmware/minespclone/device_platform.h"
#include "../../firmware/minespclone/engine.h"
#include "../../firmware/minespclone/device_session.h"
#include "../../firmware/minespclone/device_ui.h"
#include "../../firmware/minespclone/device_app.h"
static int fails = 0;
#define CHECK(c) do { if (!(c)) { ++fails; printf("FAIL line %d: %s\n", __LINE__, #c); } } while (0)

static unsigned levelAt(int x, int y) {
  return (oled_menu_canvas.pixel(x, y) ? 2U : 0U) | (oled2::loCanvas().pixel(x, y) ? 1U : 0U);
}
static int rowOf(MenuItemId id) {   // menuRowOfItem() answers 0 for a missing item
  for (int i = 0; i < menuItemCountForState(); ++i) if (menuTftItemIdForIndex(i) == id) return i;
  return -1;
}
static void selectRow(MenuItemId id) {
  const int row = rowOf(id);
  CHECK(row >= 0);
  menu_cursor = (int8_t)row;
  handleMenuAction(0, 0, true);
}

int main() {
  setDefaultConfig();
  // TFT board: no OLED Special Mode row.
  display_mode = DISPLAY_TFT; app_state = STATE_MENU_EXPERIMENTAL;
  CHECK(rowOf(MENU_ITEM_EXP_OLED_SPECIAL) < 0);

  // OLED-only board on the I2C default pins (no SPI transport).
  display_mode = DISPLAY_OLED; display_wiring = WIRING_I2C_DEFAULT; output_on_oled = true;
  display_oled_sda = MINESPCLONE_OLED_I2C_SDA; display_oled_scl = MINESPCLONE_OLED_I2C_SCL;
  CHECK(oledMenuAttachPanel());
  CHECK(oled_menu_canvas.pixels == oled.framebuffer());
  app_state = STATE_MENU_EXPERIMENTAL;
  CHECK(rowOf(MENU_ITEM_EXP_OLED_SPECIAL) == 1);
  selectRow(MENU_ITEM_EXP_OLED_SPECIAL);
  CHECK(app_state == STATE_MENU_OLED_SPECIAL);
  CHECK(menuItemCountForState() == 7);
  CHECK(menuRowOfItem(MENU_ITEM_OLED2_GAMEPLAY) == 0 && menuRowOfItem(MENU_ITEM_OLED2_DEMO) == 1);
  { char t[20]; strncpy(t, menuTitleForState(), sizeof t); CHECK(strcmp(t, "OLED SPECIAL") == 0); }

  // Transport stays I2C without the SPI-header wiring; SPI rows say n/a; the dim contrast steps and wraps.
  menu_cursor = (int8_t)menuRowOfItem(MENU_ITEM_OLED2_TRANSPORT); handleMenuAction(0, 1, false);
  CHECK(oled2::transport == oled2::T_I2C);
  { char b[20]; CHECK(strcmp(mvO2Clock(b, sizeof b), "n/a") == 0); CHECK(strcmp(mvO2Transport(b, sizeof b), "I2C") == 0); }
  menu_cursor = (int8_t)menuRowOfItem(MENU_ITEM_OLED2_CONTRAST);
  handleMenuAction(0, 1, false); CHECK(oled2::contrast_lo == 0x78);
  handleMenuAction(0, -1, false); CHECK(oled2::contrast_lo == 0x68);

  // Demo: two planes per refresh, H at CF then L at the dim contrast; the gradient bands hold levels 0..3.
  const int inits0 = oled.inits, d0 = oled.displays;
  selectRow(MENU_ITEM_OLED2_DEMO);
  CHECK(oled2::demoActive() && oled2::sessionActive());
  CHECK(oled.displays == d0 + 2);
  CHECK(oled.bright_at[d0 & 255] == 0xCF && oled.bright_at[(d0 + 1) & 255] == 0x68);
  for (int band = 0; band < 4; ++band) CHECK(levelAt(band * 32 + 16, 20) == (unsigned)band);
  CHECK(levelAt(0, 20) == 3U && levelAt(64, 10) == 3U);                 // white frame
  CHECK(levelAt(2, 50) == 0U && levelAt(125, 50) == 3U);                // ramp ends
  // The I2C path swaps L into the panel buffer for the second display() and back afterwards.
  CHECK(oled.first_at[d0 & 255] == oled_menu_canvas.pixels[0]);
  CHECK(oled.first_at[(d0 + 1) & 255] == oled2::lo_buf[0]);
  CHECK(oled_menu_canvas.pixels == oled.framebuffer());
  oled2::service();
  CHECK(oled.displays == d0 + 4);
  // The menu does not draw over it.
  menu_dirty = true; menu_console_dirty = true;
  const int d1 = oled.displays;
  renderMenuScreen();
  CHECK(oled.displays == d1 && !menu_dirty && oled2::demoActive());
  // Any key returns: session off, panel initialised again, canvas on the panel buffer, the menu redraws.
  handleMenuAction(1, 0, false);
  CHECK(!oled2::demoActive() && !oled2::sessionActive() && oled2::lo_buf == nullptr);
  CHECK(oled.inits == inits0 + 1);
  CHECK(oled_menu_canvas.pixels == oled.framebuffer());
  CHECK(app_state == STATE_MENU_OLED_SPECIAL && menu_dirty);
  const int d2 = oled.displays;
  renderMenuScreen();
  CHECK(oled.displays == d2 + 1);

  // Gameplay toggle; a session (as gameplay would start it) ends on the first menu frame.
  selectRow(MENU_ITEM_OLED2_GAMEPLAY);
  CHECK(oled2::gameplay);
  { char b[20]; CHECK(strcmp(mvO2Gameplay(b, sizeof b), "ON") == 0); }
  CHECK(oled2::sessionBegin(oled2::transport, false));
  CHECK(oled2::sessionActive() && !oled2::demoActive());
  oledMenuPresent();                                   // the 1-bit flush is routed to the 2-bit planes
  menu_dirty = true;
  renderMenuScreen();
  CHECK(!oled2::sessionActive() && oled_menu_canvas.pixels == oled.framebuffer());
  selectRow(MENU_ITEM_OLED2_GAMEPLAY);
  CHECK(!oled2::gameplay);

  // A TFT or dual board cannot start a session.
  display_mode = DISPLAY_DUAL;
  CHECK(!oled2::sessionBegin(oled2::T_I2C, true));
  display_mode = DISPLAY_OLED;

  printf("[OLED2-MENU] %s (%d failed)\n", fails ? "FAIL" : "ok", fails);
  return fails ? 1 : 0;
}
