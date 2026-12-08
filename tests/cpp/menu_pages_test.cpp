// g++ -std=gnu++17 [-DMINESPCLONE_SSD1306_MENU_ONLY=1] tests/cpp/menu_pages_test.cpp -o /tmp/t && /tmp/t
#include <assert.h>
#include <stdio.h>
#ifndef MINESPCLONE_SSD1306_MENU_ONLY
#define MINESPCLONE_SSD1306_MENU_ONLY 0
#endif
#include "../../firmware/minespclone/menu_tft_descriptions.h"
#include "../../firmware/minespclone/menu_pages.h"

static const MenuPageId pages[] = { MENU_PAGE_MAIN, MENU_PAGE_PLAY_GAME, MENU_PAGE_NEW_WORLD, MENU_PAGE_ENGINE_SETTINGS,
  MENU_PAGE_RENDER_SETTINGS, MENU_PAGE_DISPLAY_SETTINGS, MENU_PAGE_WIFI_SETTINGS, MENU_PAGE_LOG_SETTINGS, MENU_PAGE_LOG_WIPE_CONFIRM };

int main() {
  for (MenuPageId pg : pages) {
    MenuPageDef def; assert(menuPageDefFor(pg, def));
    assert(def.count > 0 && def.count <= 8);
    for (int i = 0; i < def.count; ++i) {
      const MenuItemId id = menuPageItemAt(def, i);
      assert(menuDatabaseIdValid(id));
      MenuDescriptor d = {};
      if (menuDescriptorForId(id, d)) {
        if (d.action == MENU_ACTION_ENTER_MENU || d.action == MENU_ACTION_BACK) {   // navigation targets must be real pages
          MenuPageDef target; assert(d.parameter.type == MENU_PARAM_MENU_PAGE && (menuParamPage(d.parameter) == MENU_PAGE_LOG_FILES /* dynamic list, no table */ || menuPageDefFor(menuParamPage(d.parameter), target)));
        }
      }
    }
    assert(menuPageItemAt(def, def.count) == MENU_ITEM_NONE && menuPageItemAt(def, -1) == MENU_ITEM_NONE);
  }
  // Every Main row has a name and enters a page; each of those pages' Back (when it has a descriptor) returns to Main.
  MenuPageDef main; assert(menuPageDefFor(MENU_PAGE_MAIN, main) && main.count == 6);
  const char* want[6] = { "Play Game", "Engine Settings", "Render Settings", "Display Settings", "Wi-Fi Settings", "Log Settings" };
  for (int i = 0; i < 6; ++i) {
    char buf[20]; const char* n = menuNameForId(menuPageItemAt(main, i), buf, sizeof(buf));
    assert(n && strcmp(n, want[i]) == 0);
    MenuDescriptor d = {}; assert(menuDescriptorForId(menuPageItemAt(main, i), d) && d.action == MENU_ACTION_ENTER_MENU);
  }
  // Display page: variant per build.
  MenuPageDef disp; assert(menuPageDefFor(MENU_PAGE_DISPLAY_SETTINGS, disp));
#if MINESPCLONE_SSD1306_MENU_ONLY
  assert(disp.count == 4 && menuPageItemAt(disp, 1) == MENU_ITEM_DISPLAY_BRIGHTNESS);
#else
  assert(disp.count == 3 && menuPageItemAt(disp, 1) == MENU_ITEM_DISPLAY_INTERLACE);
#endif
  MenuDescriptor back = {}; assert(menuDescriptorForId(MENU_ITEM_DISPLAY_BACK, back) && back.action == MENU_ACTION_BACK && menuParamPage(back.parameter) == MENU_PAGE_MAIN);
  char tiny[4]; assert(strcmp(menuNameForId(MENU_ITEM_DISPLAY_BACK, tiny, sizeof(tiny)), "Bac") == 0);   // truncates, never overflows
  assert(menuNameForId(MENU_ITEM_NONE, tiny, sizeof(tiny)) == nullptr);                                // unknown ids have no name
  // Every row of every page has a name and an action; Back rows go to a real page; the Display OLED variant is checked above.
  for (MenuPageId pg : pages) {
    MenuPageDef def; menuPageDefFor(pg, def);
    for (int i = 0; i < def.count; ++i) {
      MenuDescriptor d = {}; assert(menuDescriptorForId(menuPageItemAt(def, i), d));
      assert(d.name != nullptr && d.action != MENU_ACTION_NONE);
      if (d.action == MENU_ACTION_BACK) { MenuPageDef t; assert(menuPageDefFor(menuParamPage(d.parameter), t)); }
    }
  }
  MenuDescriptor fb = {}; assert(menuDescriptorForId(MENU_ITEM_LOG_FILES_BACK, fb) && fb.action == MENU_ACTION_BACK);
  puts("menu_pages_test: PASS");
}
