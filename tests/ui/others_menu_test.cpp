// V63ct: main menu "Others" page: About (scrollable built-in text), Experimental (Back only), Reset (ESP.restart()).
// Run from tests/ui/run.sh, or:
//   g++ -std=gnu++17 -w -O0 -Itests/ui/mock -I. tests/ui/others_menu_test.cpp -o /tmp/others && /tmp/others
#define ESP8266 1
#define ARDUINO_ARCH_ESP8266 1
#include "mock/Arduino.h"
#include "../../firmware/minespclone/src/app/device_platform.h"
#include "../../firmware/minespclone/src/core/engine.h"
#include "../../firmware/minespclone/src/app/device_session.h"
#include "../../firmware/minespclone/src/ui/device_ui.h"
#include "../../firmware/minespclone/src/app/device_app.h"
#include <string>
#include <unistd.h>
static int fails = 0;
#define CHECK(c) do { if (!(c)) { ++fails; printf("FAIL line %d: %s\n", __LINE__, #c); } } while (0)

static std::string firstVisibleRow() {
  char lines[16][28]; bool alert[16]; unsigned maxOff = 0;
  const unsigned rows = menuLogViewRows();
  menuLogFetchSavedWindow(rows, lines, alert, g_menu.saved_log_scroll, maxOff);
  return lines[0];
}

int main() {
  setDefaultConfig();
  // 1. Others is the last row of the main menu and opens its page.
  app_state = STATE_MENU_MAIN;
  const int n = menuItemCountForState();
  CHECK(menuTftItemIdForIndex(n - 1) == MENU_ITEM_MAIN_OTHERS);
  menu_cursor = (int8_t)(n - 1); handleMenuAction(0, 0, true);
  CHECK(app_state == STATE_MENU_OTHERS && menuItemCountForState() == 5);   // V63ga: + Memory diag
  CHECK(strcmp(menuTitleForState(), "OTHERS") == 0);

  // 2. About: opens at the top, every row fits 24 columns (no row wraps), scrolls, Select returns to Others.
  menu_cursor = (int8_t)menuRowOfItem(MENU_ITEM_OTHERS_ABOUT); handleMenuAction(0, 0, true);
  CHECK(menuViewingAbout() && strcmp(menuTitleForState(), "Minespclone " MINESPCLONE_VERSION) == 0);   // V63eo
  unsigned newlines = 0; for (size_t i = 0; menu_about_text[i]; ++i) newlines += menu_about_text[i] == '\n';
  CHECK(g_menu.saved_log_total_rows == newlines);                     // one visual row per text line
  { size_t len = 0; for (size_t i = 0; menu_about_text[i]; ++i) { if (menu_about_text[i] == '\n') { CHECK(len <= 24); len = 0; } else ++len; } }
  CHECK(firstVisibleRow() == "@L0");
  CHECK(strstr(menu_about_text, "Version " MINESPCLONE_VERSION) != nullptr);
  for (const char* w : {"Kouzeru Matsukite", "Gemini", "ChatGPT", "Claude"}) CHECK(strstr(menu_about_text, w) != nullptr);
  for (const char* w : {"rror", "ail", "rash"}) CHECK(strstr(menu_about_text, w) == nullptr);   // OLED would mark the row red
  // V63cw: About pictures: three marker rows each, markers parse, palettes cover every index used.
  CHECK(strstr(menu_about_text, "@SK0\n@SK1\n@SK2\n") != nullptr && strstr(menu_about_text, "@SG0\n@SG1\n@SG2\n") != nullptr);
  CHECK(strstr(menu_about_text, "Structural engineer\n@SB0\n@SB1\n@SB2\n") != nullptr);   // V63cz
  CHECK(strstr(menu_about_text, "from the first plan\n@SM0\n@SM1\n@SM2\n") != nullptr && aboutSprites::COUNT == 5);   // V63da
  CHECK(strstr(menu_about_text, "- Gemini\n\n- A note from ChatGPT -") != nullptr);   // V63dc: notes in order of arrival
  CHECK(strstr(menu_about_text, "- ChatGPT\n\n-- A note from Claude --") != nullptr);
  CHECK(strstr(menu_about_text, "@L0\n@L1\n@L2\n@L3\n@TMINESPCLONE\n\nUp/Down: line, L/R: page\n") == menu_about_text);   // V63dd: splash cube logo, big title, page hint
  CHECK(menuAboutLogoSlice("@L0") == 0 && menuAboutLogoSlice("@L3") == 3 && menuAboutLogoSlice("@L4") == -1 && menuAboutLogoSlice("@L10") == -1 && menuAboutLogoSlice("L0") == -1);
  CHECK(menuAboutTitle("@TMINESPCLONE") && strcmp(menuAboutTitle("@TMINESPCLONE"), "MINESPCLONE") == 0 && !menuAboutTitle("@T") && !menuAboutTitle("MINESPCLONE"));
  CHECK(strstr(menu_about_text, "@SC") == nullptr);                  // V63dd: the cube sprite is no longer shown
  CHECK(strstr(menu_about_text, "- Claude\n\n(Select returns)\n") != nullptr);   // V63dc: no cube after Claude's note
  CHECK(strstr(menu_about_text, "\nat ") != nullptr);                               // V63dc: build time row
  CHECK(strstr(menu_about_text, "I found a home here\namong pixels and rays.\n") != nullptr);   // V63dc: ChatGPT's own note
  CHECK(strstr(menu_about_text, "[PLACEHOLDER") == nullptr);
  { int k = -1; aboutSprites::Sprite sp{}; CHECK(aboutSprites::marker("@SK2", k, sp) && k == 2 && sp.id == 'K' && sp.w == 24); CHECK(!aboutSprites::marker("@SK3", k, sp)); CHECK(!aboutSprites::marker("@SX0", k, sp)); CHECK(aboutSprites::marker("@SG2", k, sp) && k == 2 && sp.id == 'G');
    CHECK(!aboutSprites::marker("@SK10", k, sp)); CHECK(!aboutSprites::marker("SK0", k, sp)); }
  for (unsigned i = 0; i < aboutSprites::COUNT; ++i) {
    const aboutSprites::Sprite& sp = aboutSprites::SPRITES[i];
    CHECK(sp.h <= sp.rows * 8 && sp.w <= 120);
    int opaque = 0, lit = 0, maxIdx = 0;
    for (int y = 0; y < sp.h; ++y) for (int x = 0; x < sp.w; ++x) {
      const uint8_t ix = aboutSprites::pixelIndex(sp, x, y); opaque += ix != 0; lit += aboutSprites::oledLit(sp, ix); if (ix > maxIdx) maxIdx = ix; }
    CHECK(opaque > 200 && lit > 50 && lit < opaque);
    CHECK(maxIdx <= sp.colors && sp.colors <= 15);
  }
  handleMenuAction(+1, 0, false); handleMenuAction(+1, 0, false);
  CHECK(firstVisibleRow() != "@L0");                        // down scrolls toward the end
  handleMenuAction(-1, 0, false); handleMenuAction(-1, 0, false); handleMenuAction(-1, 0, false);
  CHECK(firstVisibleRow() == "@L0");                        // and up stops at the top
  for (int i = 0; i < 200; ++i) handleMenuAction(+1, 0, false);
  CHECK(g_menu.saved_log_scroll == 0);                                // the end
  handleMenuAction(0, 0, true);
  CHECK(!g_menu.show_file_log && app_state == STATE_MENU_OTHERS && !menuViewingAbout());
  renderMenuScreen();                                               // draws without the viewer

  // 3. Experimental: Benchmark PX1-K (V63dk), three resets and Back (V63cu); Back returns to Others on the Experimental row.
  menu_cursor = (int8_t)menuRowOfItem(MENU_ITEM_OTHERS_EXPERIMENTAL); handleMenuAction(0, 0, true);
  CHECK(app_state == STATE_MENU_EXPERIMENTAL && menuItemCountForState() == 7 && menuTftItemIdForIndex(0) == MENU_ITEM_EXP_PX1_BENCH && menuTftItemIdForIndex(6) == MENU_ITEM_EXPERIMENTAL_BACK);   // V63dk: + Benchmark PX1-K; V63gr: + Demo mode
  CHECK(menuTftItemIdForIndex(1) == MENU_ITEM_EXP_USB_HOST);       // V63gm: USB keyboard
  menu_cursor = (int8_t)menuRowOfItem(MENU_ITEM_EXPERIMENTAL_BACK); handleMenuAction(0, 0, true);
  CHECK(app_state == STATE_MENU_OTHERS && menuTftItemIdForIndex(menu_cursor) == MENU_ITEM_OTHERS_EXPERIMENTAL);

  // 3b. Each reset asks first: its own title and Erase label; Cancel erases nothing and returns to the row that asked.
  const MenuItemId resets[3] = {MENU_ITEM_EXP_RESET_SETTINGS, MENU_ITEM_EXP_RESET_SETTINGS_LOGS, MENU_ITEM_EXP_FACTORY_RESET};
  const char* titles[3] = {"RESET SETTINGS?", "SETTINGS+LOGS?", "FACTORY RESET?"};
  const char* labels[3] = {"Erase settings", "Erase settings+logs", "Erase everything"};
  for (int k = 0; k < 3; ++k) {
    app_state = STATE_MENU_EXPERIMENTAL; menu_cursor = (int8_t)menuRowOfItem(resets[k]); handleMenuAction(0, 0, true);
    CHECK(app_state == STATE_MENU_ERASE_CONFIRM && menu_cursor == 0 && strcmp(menuTitleForState(), titles[k]) == 0);
    { DeviceMenuItem items[8] = {}; char values[8][20] = {}; int cnt = 0; menuBuildItems(items, values, cnt);
      CHECK(cnt == 2 && strcmp(items[1].label, labels[k]) == 0); }
    renderMenuScreen();
    handleMenuAction(0, 0, true);                                     // Cancel
    CHECK(app_state == STATE_MENU_EXPERIMENTAL && menuTftItemIdForIndex(menu_cursor) == resets[k] && ESP.restarts == 0);
  }

  // 3c. Confirming erases exactly what the level says, then restarts.
  auto fsSetup = [&]() {
    system("rm -rf /tmp/mock_fs_others && mkdir -p /tmp/mock_fs_others/logs /tmp/mock_fs_others/w0");
    for (const char* f : {"logs/record.cfg", "logs/ws.cfg", "logs/opts.cfg", "logs/session_000001.txt", "w0/meta.bin"}) {
      std::string path = std::string("/tmp/mock_fs_others/") + f; FILE* o = fopen(path.c_str(), "wb"); fputs("x", o); fclose(o);
    }
    setDefaultConfig(); saveConfig(); EEPROM.commit();
  };
  auto has = [](const char* f) { return access((std::string("/tmp/mock_fs_others/") + f).c_str(), F_OK) == 0; };
  auto eepromBlank = []() { for (size_t i = 0; i < CONFIG_EEPROM_BYTES; ++i) if (EEPROM.read((int)i) != 0xFF) return false; return true; };
  g_fs_root = "/tmp/mock_fs_others"; fs_ready = true;
  for (int k = 0; k < 3; ++k) {
    fsSetup(); CHECK(!eepromBlank());
    const int restartsBefore = ESP.restarts, formatsBefore = LittleFS.formats;
    app_state = STATE_MENU_EXPERIMENTAL; menu_cursor = (int8_t)menuRowOfItem(resets[k]); handleMenuAction(0, 0, true);
    menu_cursor = 1; handleMenuAction(0, +1, false); CHECK(ESP.restarts == restartsBefore);   // left/right: nothing
    handleMenuAction(0, 0, true);                                                              // Erase
    CHECK(ESP.restarts == restartsBefore + 1 && eepromBlank());
    CHECK(!has("logs/record.cfg") && !has("logs/ws.cfg") && !has("logs/opts.cfg"));
    CHECK(has("logs/session_000001.txt") == (k == 0));
    CHECK(has("w0/meta.bin") == (k < 2));
    CHECK(LittleFS.formats == formatsBefore + (k == 2 ? 1 : 0));
  }
  loadConfig(); CHECK(cfg.magic == CFG_MAGIC);                       // a blank EEPROM boots with defaults
  system("rm -rf /tmp/mock_fs_others"); fs_ready = false;
  const int restartsAfterErase = ESP.restarts;

  // 4. Reset restarts only on Select (left/right do nothing).
  app_state = STATE_MENU_OTHERS; menu_cursor = (int8_t)menuRowOfItem(MENU_ITEM_OTHERS_RESET);
  handleMenuAction(0, +1, false); handleMenuAction(0, -1, false); CHECK(ESP.restarts == restartsAfterErase);
  handleMenuAction(0, 0, true); CHECK(ESP.restarts == restartsAfterErase + 1);

  // 5. Back returns to the main menu on the Others row.
  app_state = STATE_MENU_OTHERS; menu_cursor = (int8_t)menuRowOfItem(MENU_ITEM_OTHERS_BACK); handleMenuAction(0, 0, true);
  CHECK(app_state == STATE_MENU_MAIN && menuTftItemIdForIndex(menu_cursor) == MENU_ITEM_MAIN_OTHERS);

  // 6. On the OLED (5-row window) About also opens at the top and draws.
  g_display.mode = DISPLAY_OLED; app_state = STATE_MENU_OTHERS; menu_cursor = (int8_t)menuRowOfItem(MENU_ITEM_OTHERS_ABOUT);
  handleMenuAction(0, 0, true);
  CHECK(menuLogViewRows() == deviceOledScreens::LOG_ROWS && firstVisibleRow() == "@L0");
  renderMenuScreen();
  handleMenuAction(0, 0, true); CHECK(!g_menu.show_file_log);
  g_display.mode = DISPLAY_TFT;

  // 7. V63ga: Memory diag: opens from Others, tracks peak / lowest free heap, Left/Right reset them, Select leaves;
  //    draws on both displays and refreshes every 250 ms while open.
  for (int oled = 0; oled <= 1; ++oled) {
    g_display.mode = oled ? DISPLAY_OLED : DISPLAY_TFT;
    app_state = STATE_MENU_OTHERS; menu_cursor = (int8_t)menuRowOfItem(MENU_ITEM_OTHERS_MEMORY);
    CHECK(menuTftItemIdForIndex(menu_cursor) == MENU_ITEM_OTHERS_MEMORY);
    g_mock_free_heap = 30000; memDiagReset();
    g_mock_free_heap = 20000; memDiagTrack(); g_mock_free_heap = 25000;
    handleMenuAction(0, 0, true); CHECK(g_menu.show_mem_diag && menu_dirty);
    { const MemDiag d = memDiagSample(); CHECK(d.peak == 30000 && d.low == 20000 && d.free == 25000 && memDiagPct(d.free, d.peak) == 83);
      CHECK(memDiagPct(d.block, d.peak) == 82 && d.stack == 3000 && d.frag == 2); }
    renderMenuScreen(); CHECK(!menu_dirty);
    g_mock_millis += 300; menuStatusSync(); CHECK(oled ? menu_dirty : g_menu.mem_diag_dirty);
    renderMenuScreen(); CHECK(!g_menu.mem_diag_dirty);
    // V63gd: Left/Right switch pages (wrapping); every page builds rows and draws; Up/Down scroll within it.
    for (int p = 0; p < MEM_VIEW_PAGES; ++p) {
      CHECK(g_menu.mem_view_page == p && g_menu.mem_view_top == 0);
      MemRowList* L = memViewRows(); CHECK(L != nullptr);
      if (L) { memViewBuild(g_menu.mem_view_page, *L); CHECK(L->n > 0 && L->n <= MEM_ROWS_MAX);
               bool fit = true; for (int i = 0; i < L->n; ++i) fit &= L->r[i].pct >= -1 && L->r[i].pct <= 100 && strlen(L->r[i].label) > 0; CHECK(fit);
               const int maxTop = memViewMaxTop(*L, oled ? MEM_OLED_BODY_H : MEM_TFT_BODY_H, oled != 0);
               for (int k = 0; k < 20; ++k) handleMenuAction(1, 0, false);
               CHECK(g_menu.mem_view_top == maxTop);
               renderMenuScreen();
               for (int k = 0; k < 20; ++k) handleMenuAction(-1, 0, false);
               CHECK(g_menu.mem_view_top == 0); }
      menu_dirty = true; renderMenuScreen();
      handleMenuAction(0, +1, false); CHECK(menu_dirty);
    }
    CHECK(g_menu.mem_view_page == 0);
    handleMenuAction(0, -1, false); CHECK(g_menu.mem_view_page == MEM_VIEW_PAGES - 1); handleMenuAction(0, +1, false);
    // Select opens the page menu: Heap has Reset peak/lowest, Close, Cancel.
    handleMenuAction(0, 0, true); CHECK(g_menu.mem_view_menu && g_menu.mem_view_menu_cursor == 0); renderMenuScreen();
    handleMenuAction(0, 0, true); CHECK(!g_menu.mem_view_menu && g_menu.show_mem_diag);   // Reset
    { const MemDiag d = memDiagSample(); CHECK(d.peak == 25000 && d.low == 25000); }
    // V63gg: the menu is Reset, Print page, Print all, Close, Cancel; Up/Down move (wrapping), the box scrolls.
    { uint8_t acts[MEM_ACTS_MAX]; const int n = memViewMenuItems(0, acts);
      CHECK(n == 5 && acts[1] == MEM_ACT_PRINT_PAGE && acts[2] == MEM_ACT_PRINT_ALL && acts[3] == MEM_ACT_CLOSE && acts[4] == MEM_ACT_CANCEL);
      auto pick = [&](int idx) { handleMenuAction(0, 0, true); for (int k = 0; k < idx; ++k) handleMenuAction(1, 0, false); CHECK(g_menu.mem_view_menu_cursor == idx); renderMenuScreen(); handleMenuAction(0, 0, true); };
      Serial.out.clear(); pick(1);                                                   // Print page
      CHECK(Serial.out.find("[MEMVIEW] Heap | Free heap = 25000 B, ") != std::string::npos && Serial.out.find("[MEMVIEW] World pool") == std::string::npos);
      CHECK(Serial.out.find("Peak free = ") != std::string::npos && Serial.out.find("Peak free:") == std::string::npos);
      Serial.out.clear(); pick(2);                                                   // Print all
      CHECK(Serial.out.find("[MEMVIEW] Firmware | Version = ") != std::string::npos && Serial.out.find("[MEMVIEW] Log | ") != std::string::npos);
      CHECK(!g_menu.mem_view_menu && g_menu.show_mem_diag);
      pick(4); CHECK(!g_menu.mem_view_menu && g_menu.show_mem_diag);                          // Cancel
      handleMenuAction(0, 0, true); handleMenuAction(0, 1, false); CHECK(!g_menu.mem_view_menu && g_menu.mem_view_page == 0);   // Left/Right close the menu
      // The Log page menu has 8 rows: the box shows a window and follows the cursor to the end and back (wraps).
      g_menu.mem_view_page = 2; handleMenuAction(0, 0, true);
      for (int k = 0; k < 7; ++k) { handleMenuAction(1, 0, false); renderMenuScreen(); }
      { const int vis = oled ? MEM_MENU_VIS_OLED : MEM_MENU_VIS_TFT;
        CHECK(g_menu.mem_view_menu_cursor == 7 && memMenuFirst(8, vis) == 8 - vis);
        handleMenuAction(1, 0, false); CHECK(g_menu.mem_view_menu_cursor == 0 && memMenuFirst(8, vis) == 0); }
      // V63gh: on the OLED the menu box never reaches the yellow band (rows 0..15).
      if (oled) CHECK(63 - (3 + MEM_MENU_VIS_OLED * 10) - 1 >= 16);       // the box's top border row is below the band
      handleMenuAction(0, 1, false); g_menu.mem_view_page = 0; menu_dirty = true;
      pick(3); CHECK(!g_menu.show_mem_diag && app_state == STATE_MENU_OTHERS && menu_dirty && mem_view_rows == nullptr); }   // Close
    renderMenuScreen();
  }
  if (oled_menu_canvas.pixels) { bool any = false; for (int i = 0; i < 1024; ++i) any |= oled_menu_canvas.pixels[i] != 0; CHECK(any); }
  g_display.mode = DISPLAY_TFT; g_mock_free_heap = 20000;

  // V63dr: a loud stage that comes back after quiet loop stages is not printed again ([TRACE] MENU_RENDER spam).
  { using namespace MinespcloneDiag;
    setStage(STAGE_MENU_MAIN); Serial.out.clear();
    for (int k = 0; k < 5; ++k) { setStage(STAGE_MENU_RENDER); setStageQuiet(STAGE_LOOP_WS_CLEANUP); }
    setStage(STAGE_MENU_MAIN); setStage(STAGE_MENU_RENDER);
    size_t n = 0; for (size_t p = Serial.out.find("[TRACE] Stage: MENU_RENDER"); p != std::string::npos; p = Serial.out.find("[TRACE] Stage: MENU_RENDER", p + 1)) ++n;
    CHECK(n == 2 && Serial.out.find("[TRACE] Stage: MENU_MAIN") != std::string::npos); }
  printf("[OTHERS] %s (%u About rows, %d failed)\n", fails ? "FAIL" : "ok", (unsigned)newlines, fails);
  return fails ? 1 : 0;
}
