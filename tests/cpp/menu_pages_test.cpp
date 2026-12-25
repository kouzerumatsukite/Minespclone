#include <assert.h>
#include <stdio.h>
#include "../../firmware/minespclone/src/ui/menu_tft_descriptions.h"
#include "../../firmware/minespclone/src/ui/menu_pages.h"

static const MenuPageId pages[] = { MENU_PAGE_MAIN, MENU_PAGE_PLAY_GAME, MENU_PAGE_NEW_WORLD, MENU_PAGE_ENGINE_SETTINGS, MENU_PAGE_CHUNK_LOADING,
  MENU_PAGE_RENDER_SETTINGS, MENU_PAGE_DISPLAY_SETTINGS, MENU_PAGE_WIFI_SETTINGS, MENU_PAGE_LOG_SETTINGS, MENU_PAGE_LOG_WIPE_CONFIRM };

int main() {
  for (MenuPageId pg : pages) {
    MenuPageDef def; assert(menuPageDefFor(pg, def));
    assert(def.count > 0);
    if (pg == MENU_PAGE_CHUNK_LOADING) {
      // Eight rows fit on screen, but Chunk Loading scrolls to its eleventh row (V64cg: Near Ring, Skip Buried).
      assert(def.count == 11);
      assert(menuPageItemAt(def, 7) == MENU_ITEM_CL_SWAP);
      assert(menuPageItemAt(def, 8) == MENU_ITEM_CL_NEAR);
      assert(menuPageItemAt(def, 9) == MENU_ITEM_CL_BURIED);
      assert(menuPageItemAt(def, 10) == MENU_ITEM_CL_BACK);
      MenuDescriptor swap = {}, near = {}, buried = {}, back = {};
      assert(menuDescriptorForId(MENU_ITEM_CL_SWAP, swap) && swap.action == MENU_ACTION_ADJUST);
      assert(menuDescriptorForId(MENU_ITEM_CL_NEAR, near) && near.action == MENU_ACTION_ADJUST);
      assert(menuDescriptorForId(MENU_ITEM_CL_BURIED, buried) && buried.action == MENU_ACTION_ADJUST);
      assert(menuDescriptorForId(MENU_ITEM_CL_BACK, back) && back.action == MENU_ACTION_BACK);
      assert(back.parameter.type == MENU_PARAM_MENU_PAGE &&
             menuParamPage(back.parameter) == MENU_PAGE_ENGINE_SETTINGS);
    } else if (pg == MENU_PAGE_ENGINE_SETTINGS) {
      assert(def.count == 9 && menuPageItemAt(def, 1) == MENU_ITEM_NEW_WORLD_HORIZ_SIZE);
      assert(menuPageItemAt(def, 8) == MENU_ITEM_ENGINE_BACK);
    } else {
      assert(def.count <= 8);
      if (pg == MENU_PAGE_NEW_WORLD) for (int i=0;i<def.count;++i)
        assert(menuPageItemAt(def,i) != MENU_ITEM_NEW_WORLD_HORIZ_SIZE);
    }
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
  MenuPageDef main; assert(menuPageDefFor(MENU_PAGE_MAIN, main) && main.count == 7);
  const char* want[7] = { "Play Game", "Engine Settings", "Render Settings", "Display Settings", "Wi-Fi Settings", "Log Settings", "Others" };
  for (int i = 0; i < main.count; ++i) {
    char buf[20]; const char* n = menuNameForId(menuPageItemAt(main, i), buf, sizeof(buf));
    assert(n && strcmp(n, want[i]) == 0);
    MenuDescriptor d = {}; assert(menuDescriptorForId(menuPageItemAt(main, i), d) && d.action == MENU_ACTION_ENTER_MENU);
  }
  // The display is detected at runtime. OLED-only has two extra controls.
  MenuPageDef disp;
  g_display.mode = DISPLAY_OLED;
  assert(menuPageDefFor(MENU_PAGE_DISPLAY_SETTINGS, disp));
  assert(disp.count == 7 && menuPageItemAt(disp, 4) == MENU_ITEM_DISPLAY_BRIGHTNESS);
  assert(menuPageItemAt(disp, 5) == MENU_ITEM_DISPLAY_INVERT);
  g_display.mode = DISPLAY_TFT;
  assert(menuPageDefFor(MENU_PAGE_DISPLAY_SETTINGS, disp));
  assert(disp.count == 5 && menuPageItemAt(disp, 1) == MENU_ITEM_DISPLAY_INTERLACE);
  assert(menuPageItemAt(disp, 2) == MENU_ITEM_DISPLAY_SKY_TIME);
  assert(menuPageItemAt(disp, 3) == MENU_ITEM_RENDER_CROSSHAIR);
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
