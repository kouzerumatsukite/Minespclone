// V63cs: coming back from a submenu (or opening a page) centres the OLED highlight, whatever the last move was.
// Owner report: after moving up, entering a submenu and going back put the highlight on the top row.
// Run from tests/ui/run.sh, or:
//   g++ -std=gnu++17 -w -O0 -Itests/ui/mock -I. tests/ui/menu_back_center_test.cpp -o /tmp/menu_back && /tmp/menu_back
#define ESP8266 1
#define ARDUINO_ARCH_ESP8266 1
#include "mock/Arduino.h"
#include "../../firmware/minespclone/src/app/device_platform.h"
#include "../../firmware/minespclone/src/core/engine.h"
#include "../../firmware/minespclone/src/app/device_session.h"
#include "../../firmware/minespclone/src/ui/device_ui.h"
#include "../../firmware/minespclone/src/app/device_app.h"
static int fails = 0;
#define CHECK(c) do { if (!(c)) { ++fails; printf("FAIL line %d: %s\n", __LINE__, #c); } } while (0)

static int oledTop(int count, int cursor) {
  static uint8_t fb[OLED_MENU_FB_SIZE]; OledMenuCanvas c(fb);
  OledMenuItem items[8]; for (int i = 0; i < 8; ++i) items[i] = {"ROW", nullptr};
  return renderOledMenu(c, "T", "", items, count, cursor, "", "", "", "", g_menu.scroll_direction, true, true);
}

int main() {
  setDefaultConfig();
  int checked = 0;
  for (uint8_t st : {(uint8_t)STATE_MENU_MAIN, (uint8_t)STATE_MENU_LOG_SETTINGS, (uint8_t)STATE_MENU_WIFI}) {
    app_state = (AppState)st;
    const MenuPageId parent = menuPageForState(app_state);
    const int count = menuItemCountForState();
    for (int i = 1; i + 1 < count && i + 1 < 8; ++i) {
      MenuDescriptor d = {};
      if (!menuDescriptorForId(menuTftItemIdForIndex(i), d) || d.action != MENU_ACTION_ENTER_MENU) continue;
      // Arrive on row i by moving up (the case that used to leave the highlight on the top row).
      app_state = (AppState)st; menu_cursor = (int8_t)(i + 1); g_menu.scroll_direction = 0;
      handleMenuAction(-1, 0, false);
      CHECK(menu_cursor == i && g_menu.scroll_direction == -1);
      CHECK(oledTop(count, i) == (count <= 3 ? 0 : (i > count - 3 ? count - 3 : i)));   // moving up: top row (unchanged), list end clamps
      handleMenuAction(0, 0, true);                         // enter the submenu
      CHECK(app_state != st && g_menu.scroll_direction == 0);
      menuLeavePage(parent);                                // and back
      CHECK(app_state == st && menu_cursor == i && g_menu.scroll_direction == 0);
      const int top = oledTop(count, i);
      CHECK(top == (count <= 3 ? 0 : (i - 1 > count - 3 ? count - 3 : i - 1)));   // centred unless the list ends
      ++checked;
    }
  }
  CHECK(checked > 0);
  printf("[MENU-BACK] %s (%d submenu rows checked, %d failed)\n", fails ? "FAIL" : "ok", checked, fails);
  return fails ? 1 : 0;
}
