// V63ia: OLED Special Mode > Grey Settings. The tuning demo's rows (oled2::Row) as an ordinary menu page: the same
// list in the same order with the demo's own labels and values, Left/Right change `live` only (no grey session),
// held keys repeat only where the demo repeats, rows hide and show with the bit depth, Apply saves to /oled2.cfg (the
// demo then starts from it), Back drops what was not applied. The page is longer than the 8 rows the renderers hold,
// so it is built as a window around the cursor: every cursor position is drawn on the OLED and the TFT (ASan build).
//   g++ -std=gnu++17 -w -O0 -fsanitize=address,undefined -Itests/ui/mock -I. tests/ui/oled2_settings_menu_test.cpp -o /tmp/o2s && /tmp/o2s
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

static int rowOf(MenuItemId id) {
  for (int i = 0; i < menuItemCountForState(); ++i) if (menuTftItemIdForIndex(i) == id) return i;
  return -1;
}
static int rowOfSetting(uint8_t r) { return oled2::menuIndexOfRow(r); }
static void selectRow(MenuItemId id) { const int row = rowOf(id); CHECK(row >= 0); menu_cursor = (int8_t)row; handleMenuAction(0, 0, true); }
struct Built { DeviceMenuItem items[8]; char values[8][20]; int count; };
static Built build() { Built b = {}; menuBuildItems(b.items, b.values, b.count); menuAssignTftDescriptions(b.items, b.count); return b; }
static std::string itemLabel(const Built& b, int row) { return b.items[row - menu_window_base].label ? b.items[row - menu_window_base].label : ""; }
static std::string itemValue(const Built& b, int row) { return b.items[row - menu_window_base].value ? b.items[row - menu_window_base].value : ""; }
static bool fileExists(const char* p) { File f = LittleFS.open(p, "r"); const bool ok = (bool)f; if (f) f.close(); return ok; }

int main() {
  g_fs_root = "/tmp/mock_fs_oled2_settings"; system("rm -rf /tmp/mock_fs_oled2_settings && mkdir -p /tmp/mock_fs_oled2_settings");
  setDefaultConfig(); fs_ready = true;
  g_display.mode = DISPLAY_OLED; g_display.wiring = WIRING_I2C_DEFAULT; g_display.output_on_oled = true;
  g_display.oled_sda = MINESPCLONE_OLED_I2C_SDA; g_display.oled_scl = MINESPCLONE_OLED_I2C_SCL;
  CHECK(oledMenuAttachPanel());
  app_state = STATE_MENU_EXPERIMENTAL;
  selectRow(MENU_ITEM_EXP_OLED_SPECIAL);
  CHECK(app_state == STATE_MENU_OLED_SPECIAL);
  CHECK(rowOf(MENU_ITEM_OLED2_SETTINGS) == 2);                          // Gameplay, Tuning Demo, Grey Settings, ...

  // ---- open: the saved settings, the demo's rows in the demo's order ------------------------------------------------
  oled2::live.contrast[0] = 7;                                         // a stale working copy is not shown
  selectRow(MENU_ITEM_OLED2_SETTINGS);
  CHECK(app_state == STATE_MENU_OLED2_SETTINGS && menu_cursor == 0);
  CHECK(memcmp(&oled2::live, &oled2::saved, sizeof(oled2::Settings)) == 0 && !oled2::liveChanged());
  { char t[24]; strncpy(t, menuTitleForState(), sizeof t); CHECK(strcmp(t, "GREY SETTINGS") == 0); }
  const int n0 = oled2::menuRowCount();
  CHECK(n0 > 8 && menuItemCountForState() == n0 + 2);
  CHECK(rowOf(MENU_ITEM_OLED2_SET_APPLY) == n0 && rowOf(MENU_ITEM_OLED2_SET_BACK) == n0 + 1);
  {  // row i is the i-th row the demo HUD steps through from Demo, and shows the HUD's label and value
    uint8_t r = oled2::R_DEMO; int i = 0;
    do {
      CHECK(oled2::menuRowAt(i) == r && menuTftItemIdForIndex(i) == MENU_ITEM_OLED2_SET_ROW);
      menu_cursor = (int8_t)i; const Built b = build();
      char lb[20], v[20]; oled2::rowText(r, oled2::live, oled2::spiAvailable(), lb, sizeof lb, v, sizeof v);
      CHECK(itemLabel(b, i) == lb && itemValue(b, i) == v);
      CHECK(b.items[i - menu_window_base].tftDescription != nullptr);
      r = oled2::rowStep(r, 1, oled2::live); ++i;
    } while (r != oled2::R_DEMO && i < 64);
    CHECK(i == n0);
  }
  {  // the two rows under them
    menu_cursor = (int8_t)n0; Built b = build();
    CHECK(itemLabel(b, n0) == "Apply settings" && itemValue(b, n0) == "saved");
    CHECK(itemLabel(b, n0 + 1) == "Back" && itemValue(b, n0 + 1) == "");
  }

  // ---- the window: every cursor position holds the rows both renderers can show, and draws (ASan) ------------------
  for (int c = 0; c < n0 + 2; ++c) {
    menu_cursor = (int8_t)c; const Built b = build();
    const int lo = c - 2 < 0 ? 0 : c - 2, hi = c + 2 > n0 + 1 ? n0 + 1 : c + 2;
    CHECK(menu_window_base <= lo && menu_window_base + 8 > hi);
    menu_dirty = true; renderOledMenuScreen();
  }
  {  // the window starts 3 rows above the cursor in the middle of the list
    menu_cursor = 12; menu_dirty = true; renderOledMenuScreen();
    CHECK(menu_window_base == 9);
  }
  {  // TFT rendering of a long page (dual / TFT builds draw the same page model)
    const uint8_t dm = g_display.mode; g_display.mode = DISPLAY_TFT;
    for (int c = 0; c < n0 + 2; ++c) { menu_cursor = (int8_t)c; menu_dirty = true; renderMenuScreenTft(); }
    g_display.mode = dm;
  }
  // Up from the first row wraps to Back, down from Back to the first row.
  menu_cursor = 0; handleMenuAction(-1, 0, false); CHECK(menu_cursor == n0 + 1);
  handleMenuAction(1, 0, false); CHECK(menu_cursor == 0);

  // ---- Left/Right change `live` only; nothing is sent to the panel ---------------------------------------------------
  const oled2::Settings before = oled2::saved;
  const int cmds0 = oled.ncmds, disp0 = oled.displays;
  menu_cursor = (int8_t)rowOfSetting(oled2::R_PLANE1);
  CHECK(menu_cursor > 0);
  handleMenuAction(0, -1, false);
  CHECK(oled2::live.contrast[1] == before.contrast[1] - 1 && oled2::saved.contrast[1] == before.contrast[1]);
  CHECK(oled2::liveChanged() && !oled2::sessionActive() && !oled2::demoActive());
  CHECK(oled.ncmds == cmds0 && oled.displays == disp0);
  CHECK(Serial.out.find("[UI] OLED menu | setting Plane 1:") != std::string::npos);
  { menu_cursor = (int8_t)n0; Built b = build(); CHECK(itemValue(b, n0) == "Save"); CHECK(itemValue(b, n0 + 1) == "drops changes"); }
  // Held: plane brightness repeats (and speeds up like the HUD), Bit depth does not.
  menu_cursor = (int8_t)rowOfSetting(oled2::R_PLANE1);
  menu_key_repeat = 25; handleMenuAction(0, -1, false); menu_key_repeat = 0;
  CHECK(oled2::live.contrast[1] == before.contrast[1] - 1 - 16);
  menu_cursor = (int8_t)rowOfSetting(oled2::R_BITS);
  menu_key_repeat = 3; handleMenuAction(0, 1, false); menu_key_repeat = 0;
  CHECK(oled2::live.bits == before.bits);
  // Select acts like Right on a row.
  { const uint8_t m = oled2::live.mux_sync; menu_cursor = (int8_t)rowOfSetting(oled2::R_MUX); handleMenuAction(0, 0, true);
    CHECK(oled2::live.mux_sync != m && app_state == STATE_MENU_OLED2_SETTINGS); oled2::live.mux_sync = m; }

  // ---- rows hide and show with the bit depth; the cursor stays on Bit depth -------------------------------------------
  oled2::live.bits = 2;
  menu_cursor = (int8_t)rowOfSetting(oled2::R_BITS);
  const int bitsRow = menu_cursor, n2 = oled2::menuRowCount();
  handleMenuAction(0, -1, false);                                       // 2 -> 1 bit: Plane 1 hides
  // (each plane also has its own "Plane k rows" row, V63hv, which follows the bit depth the same way.)
  CHECK(oled2::live.bits == 1 && oled2::menuRowCount() == n2 - 2 && menuItemCountForState() == n2);   // Plane 1, Plane 1 rows
  CHECK(menu_cursor == bitsRow && oled2::menuRowAt(menu_cursor) == oled2::R_BITS && rowOfSetting(oled2::R_PLANE1) < 0);
  CHECK(rowOfSetting(oled2::R_PSUB1) < 0);
  handleMenuAction(0, 1, false); handleMenuAction(0, 1, false);         // 1 -> 3 bits: Plane 1 and 2 show
  CHECK(oled2::live.bits == 3 && oled2::menuRowCount() == n2 + 2 && rowOfSetting(oled2::R_PLANE2) > bitsRow);
  CHECK(rowOfSetting(oled2::R_PSUB2) > rowOfSetting(oled2::R_PSUB1) && rowOfSetting(oled2::R_PSUB1) > 0);
  for (uint8_t r = oled2::R_PAGE; r < oled2::R_COUNT; ++r) CHECK(rowOfSetting(r) < 0);   // page rows: not on the main list

  // ---- V63ia: "Plane k rows" opens plane k's page (Mux high, Offset, Start, Time, Back), like the demo ---------------------
  { const int psub = rowOfSetting(oled2::R_PSUB1); menu_cursor = (int8_t)psub;
    { Built b = build(); CHECK(itemLabel(b, psub) == "Plane 1 rows"); }
    handleMenuAction(0, 1, false);                                      // Right opens the page
    CHECK(oled2::menu_page == 1 && app_state == STATE_MENU_OLED2_SETTINGS);
    CHECK(oled2::menuRowAt(menu_cursor) == oled2::rowMuxHigh(1) && menu_cursor == 0);
    CHECK(menuItemCountForState() == oled2::PG_ROWS && menuTftItemIdForIndex(oled2::PG_ROWS) == MENU_ITEM_NONE);   // no Apply / Back items
    CHECK(std::string(menuTitleForState()) == "PLANE 1 ROWS");
    CHECK(Serial.out.find("menu | open Plane 1 rows") != std::string::npos);
    { Built b = build(); CHECK(b.count == oled2::PG_ROWS); for (int i = 0; i < b.count; ++i) {
        char lb[24], v[24]; oled2::rowText(oled2::menuRowAt(i), oled2::live, oled2::spiAvailable(), lb, sizeof lb, v, sizeof v);
        CHECK(itemLabel(b, i) == lb && itemValue(b, i) == v); } }
    const uint8_t mh = oled2::live.mux_high[1];
    handleMenuAction(0, -1, false);                                     // Left: Mux high 1 - 1, live only
    CHECK(oled2::live.mux_high[1] != mh && oled2::menu_page == 1 && menu_cursor == 0);
    oled2::live.mux_high[1] = mh;
    for (int i = 0; i < oled2::PG_BACK; ++i) handleMenuAction(1, 0, false);   // down to Back
    CHECK(oled2::menuRowAt(menu_cursor) == oled2::pageRow(1, oled2::PG_BACK));
    handleMenuAction(1, 0, false); CHECK(menu_cursor == 0);              // the page wraps on itself
    handleMenuAction(-1, 0, false);
    handleMenuAction(0, 0, true);                                       // Select on Back: main list, on Plane 1 rows
    CHECK(oled2::menu_page == oled2::PAGE_MAIN && menu_cursor == psub && std::string(menuTitleForState()) == "GREY SETTINGS");
    // leaving Grey Settings from a page's parent and coming back starts on the main list
    handleMenuAction(0, 1, false); CHECK(oled2::menu_page == 1);
    menuLeavePage(MENU_PAGE_OLED_SPECIAL); CHECK(oled2::menu_page == oled2::PAGE_MAIN);
    selectRow(MENU_ITEM_OLED2_SETTINGS); CHECK(app_state == STATE_MENU_OLED2_SETTINGS && oled2::menu_page == oled2::PAGE_MAIN);
    oled2::live.bits = 3; }
  // Mux sync Off hides Mux low / Mux hold (as in the HUD).
  { oled2::live.mux_sync = oled2::MUX_OFF; CHECK(rowOfSetting(oled2::R_MUX_LOW) < 0 && rowOfSetting(oled2::R_MUX_HOLD) < 0);
    oled2::live.mux_sync = oled2::MUX_PARK; CHECK(rowOfSetting(oled2::R_MUX_LOW) > 0); }

  // ---- Apply saves; the demo starts from it ---------------------------------------------------------------------------
  oled2::live.contrast[2] = 77;
  const oled2::Settings applied = oled2::live;
  selectRow(MENU_ITEM_OLED2_SET_APPLY);
  CHECK(!oled2::liveChanged() && memcmp(&oled2::saved, &applied, sizeof applied) == 0);
  CHECK(fileExists(oled2::CFG_PATH) && app_state == STATE_MENU_OLED2_SETTINGS);
  CHECK(Serial.out.find("[OLED2] Grey Settings applied") != std::string::npos);
  { menu_cursor = (int8_t)rowOf(MENU_ITEM_OLED2_SET_APPLY); Built b = build(); CHECK(itemValue(b, menu_cursor) == "saved"); }
  oled2::settings_loaded = false; oled2::saved = oled2::settingsDefault(); oled2::settingsLoad();   // read back from flash
  CHECK(oled2::saved.bits == 3 && oled2::saved.contrast[2] == 77);

  // ---- Back drops what was not applied, and returns to the row that opened the page ----------------------------------
  menu_cursor = (int8_t)rowOfSetting(oled2::R_PLANE0); handleMenuAction(0, -1, false);
  CHECK(oled2::liveChanged());
  selectRow(MENU_ITEM_OLED2_SET_BACK);
  CHECK(app_state == STATE_MENU_OLED_SPECIAL && menu_cursor == rowOf(MENU_ITEM_OLED2_SETTINGS));
  CHECK(!oled2::liveChanged() && oled2::live.contrast[2] == 77);
  CHECK(Serial.out.find("[OLED2] Grey Settings closed, changes dropped") != std::string::npos);
  // The Tuning Demo starts from the applied settings.
  selectRow(MENU_ITEM_OLED2_DEMO);
  CHECK(oled2::demoActive() && oled2::cur.bits == 3 && oled2::live.contrast[2] == 77);
  handleMenuAction(0, 0, true); handleMenuAction(0, 1, false); handleMenuAction(0, 0, true);   // Apply? -> No
  CHECK(!oled2::demoActive() && app_state == STATE_MENU_OLED_SPECIAL);

  // ---- short pages are unchanged by the window -------------------------------------------------------------------------
  app_state = STATE_MENU_OLED_SPECIAL; menu_cursor = 4; { Built b = build(); CHECK(menu_window_base == 0 && b.count == 5); }

  printf("[OLED2-SETTINGS] %s (%d failed)\n", fails ? "FAIL" : "ok", fails);
  return fails ? 1 : 0;
}
