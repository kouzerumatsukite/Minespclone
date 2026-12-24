#pragma once
// Flash-resident page tables: which items a menu page shows, in order. Names, descriptions and actions are in
// menu_tft_descriptions.h (one MenuDescriptor per item id). Pages whose list is dynamic (saved log files) are not here.
#include "menu_database.h"
#include "../render/display_mode.h"

struct MenuPageDef { uint8_t page; uint8_t count; const MenuItemId* items; };

// V64h (V63ho merge): menuBuildItems fills items[8] / values[8][20]. Since V63ia a longer page is built as an 8-row
// window around the cursor (menuWindowBaseFor), so a page may hold more rows; V64bv: Chunk Loading has 9. The check
// keeps lists to a size the window and the 8-entry label pool (indexed i & 7 within the window) were tested with.
#define MENU_ITEMS(sym, ...) static const MenuItemId sym[] PROGMEM = { __VA_ARGS__ }; \
  static_assert(sizeof(sym) / sizeof(sym[0]) <= 16, #sym " has more than 16 rows")
MENU_ITEMS(menu_items_main, MENU_ITEM_MAIN_PLAY_GAME, MENU_ITEM_MAIN_ENGINE_SETTINGS, MENU_ITEM_MAIN_RENDER_SETTINGS,
           MENU_ITEM_MAIN_DISPLAY_SETTINGS, MENU_ITEM_MAIN_WIFI_SETTINGS, MENU_ITEM_MAIN_LOG_SETTINGS, MENU_ITEM_MAIN_OTHERS);
MENU_ITEMS(menu_items_play, MENU_ITEM_PLAY_SAVE_SLOT, MENU_ITEM_PLAY_RUN_MODE, MENU_ITEM_PLAY_CONTINUE_WORLD,
           MENU_ITEM_PLAY_NEW_WORLD, MENU_ITEM_PLAY_BACK);
MENU_ITEMS(menu_items_new_world, MENU_ITEM_VIEW_DISTANCE, MENU_ITEM_NEW_WORLD_PRESET, MENU_ITEM_NEW_WORLD_SEED,
           MENU_ITEM_NEW_WORLD_GROUND_HEIGHT, MENU_ITEM_NEW_WORLD_WATER_LEVEL, MENU_ITEM_NEW_WORLD_HEIGHT,
           MENU_ITEM_NEW_WORLD_START, MENU_ITEM_NEW_WORLD_BACK);
// The streaming window is an engine setting, independent of the save.
MENU_ITEMS(menu_items_engine,
  MENU_ITEM_VIEW_DISTANCE, MENU_ITEM_NEW_WORLD_HORIZ_SIZE, MENU_ITEM_ENGINE_SLAB_POOL, MENU_ITEM_ENGINE_REGION_CACHE,
  MENU_ITEM_ENGINE_CHUNK_STEPS, MENU_ITEM_ENGINE_STREAM_BUDGET, MENU_ITEM_ENGINE_RETRY_STEPS,
  MENU_ITEM_ENGINE_CHUNK_LOADING, MENU_ITEM_ENGINE_BACK);
// V64i: Load order and Unknown chunks (on Engine since V64h) join the V64 switches on their own page.
MENU_ITEMS(menu_items_chunk_loading, MENU_ITEM_ENGINE_LOAD_ORDER, MENU_ITEM_RENDER_UNKNOWN, MENU_ITEM_CL_DEMAND,
           MENU_ITEM_CL_PREDICT, MENU_ITEM_CL_EVICT, MENU_ITEM_CL_PRESAVE, MENU_ITEM_CL_COOLDOWN, MENU_ITEM_CL_SWAP,
           MENU_ITEM_CL_NEAR, MENU_ITEM_CL_BURIED, MENU_ITEM_CL_BACK);
// V63ht: Texture cache joins Render (pages hold 8 rows), Crosshair moves to Display.
MENU_ITEMS(menu_items_render, MENU_ITEM_RENDER_FOV, MENU_ITEM_RENDER_RAY_STEPS, MENU_ITEM_RENDER_FOG, MENU_ITEM_RENDER_CLOUDS, MENU_ITEM_RENDER_TEX_CACHE,
           MENU_ITEM_RENDER_RENDERER, MENU_ITEM_RENDER_BACK);
MENU_ITEMS(menu_items_render_sweep, MENU_ITEM_RENDER_FOV, MENU_ITEM_RENDER_RAY_STEPS, MENU_ITEM_RENDER_FOG, MENU_ITEM_RENDER_CLOUDS, MENU_ITEM_RENDER_TEX_CACHE,
           MENU_ITEM_RENDER_RENDERER, MENU_ITEM_RENDER_PACKET_RAYS, MENU_ITEM_RENDER_BACK);
// Only the OLED game output has brightness and invert; interlace is shared (traces every second column/row per
// frame). V63bs: both lists exist; menuPageDefFor() picks the TFT one unless the game is on the OLED.
MENU_ITEMS(menu_items_display, MENU_ITEM_DISPLAY_OUTPUT_MODE, MENU_ITEM_DISPLAY_INTERLACE, MENU_ITEM_DISPLAY_SKY_TIME, MENU_ITEM_RENDER_CROSSHAIR, MENU_ITEM_DISPLAY_BRIGHTNESS, MENU_ITEM_DISPLAY_INVERT, MENU_ITEM_DISPLAY_BACK);
MENU_ITEMS(menu_items_display_tft, MENU_ITEM_DISPLAY_OUTPUT_MODE, MENU_ITEM_DISPLAY_INTERLACE, MENU_ITEM_DISPLAY_SKY_TIME, MENU_ITEM_RENDER_CROSSHAIR, MENU_ITEM_DISPLAY_BACK);
MENU_ITEMS(menu_items_wifi, MENU_ITEM_WIFI_MODE, MENU_ITEM_WIFI_PORTAL, MENU_ITEM_WIFI_SCAN, MENU_ITEM_WIFI_RECONNECT, MENU_ITEM_WIFI_BACK);
// V63cg: Wi-Fi Mode page. Three items in cfg.wifi_mode order (0 AP+STA, 1 AP, 2 STA); the cursor starts on the
// current one and picking it again only returns, so entering by accident changes nothing.
MENU_ITEMS(menu_items_wifi_mode, MENU_ITEM_WIFI_MODE_APSTA, MENU_ITEM_WIFI_MODE_AP, MENU_ITEM_WIFI_MODE_STA);
MENU_ITEMS(menu_items_log, MENU_ITEM_LOG_ENABLED, MENU_ITEM_LOG_RECORD, MENU_ITEM_LOG_WS, MENU_ITEM_LOG_CATEGORIES,
           MENU_ITEM_LOG_SHOW_SESSION, MENU_ITEM_LOG_BROWSE, MENU_ITEM_LOG_STORAGE, MENU_ITEM_LOG_BACK);
MENU_ITEMS(menu_items_log_categories, MENU_ITEM_LOGCAT_CHUNK, MENU_ITEM_LOGCAT_SLOT, MENU_ITEM_LOGCAT_POOL, MENU_ITEM_LOGCAT_FPS,
           MENU_ITEM_LOGCAT_OLED, MENU_ITEM_LOGCAT_DEBUG, MENU_ITEM_LOGCAT_OTHER, MENU_ITEM_LOGCAT_BACK);
MENU_ITEMS(menu_items_wipe, MENU_ITEM_LOG_WIPE_CANCEL, MENU_ITEM_LOG_WIPE_CONFIRM);
MENU_ITEMS(menu_items_log_storage, MENU_ITEM_LOG_LIMIT, MENU_ITEM_LOG_PX1_WINDOW, MENU_ITEM_LOG_PX1_TABLE, MENU_ITEM_LOG_USAGE, MENU_ITEM_FLASH_FREE,
           MENU_ITEM_LOG_CONVERT, MENU_ITEM_LOG_WIPE, MENU_ITEM_LOG_STORAGE_BACK);   // V63gf: + Convert logs (pages hold 8 rows)
MENU_ITEMS(menu_items_log_convert, MENU_ITEM_LOG_COMPRESS_ALL, MENU_ITEM_LOG_COMPRESS_PICK, MENU_ITEM_LOG_RECOMPRESS_ALL,
           MENU_ITEM_LOG_UNCOMPRESS_ALL, MENU_ITEM_LOG_CONVERT_BACK);
MENU_ITEMS(menu_items_log_trim, MENU_ITEM_LOG_TRIM_CANCEL, MENU_ITEM_LOG_TRIM_CONFIRM);
// V63ct: Others (About opens a scrollable text screen; Reset restarts the board) and an empty Experimental page.
MENU_ITEMS(menu_items_others, MENU_ITEM_OTHERS_ABOUT, MENU_ITEM_OTHERS_MEMORY, MENU_ITEM_OTHERS_EXPERIMENTAL, MENU_ITEM_OTHERS_RESET, MENU_ITEM_OTHERS_BACK);
// V63cu: three resets, each through the shared confirmation page (menu_erase_level says which one).
MENU_ITEMS(menu_items_experimental, MENU_ITEM_EXP_PX1_BENCH, MENU_ITEM_EXP_USB_HOST, MENU_ITEM_EXP_DEMO_MODE, MENU_ITEM_EXP_RESET_SETTINGS, MENU_ITEM_EXP_RESET_SETTINGS_LOGS, MENU_ITEM_EXP_FACTORY_RESET,
           MENU_ITEM_EXPERIMENTAL_BACK);
// V63dz: on OLED-only boards Experimental also has OLED Special Mode (menuPageDefFor picks this list).
MENU_ITEMS(menu_items_experimental_oled, MENU_ITEM_EXP_PX1_BENCH, MENU_ITEM_EXP_OLED_SPECIAL, MENU_ITEM_EXP_USB_HOST, MENU_ITEM_EXP_DEMO_MODE, MENU_ITEM_EXP_RESET_SETTINGS,
           MENU_ITEM_EXP_RESET_SETTINGS_LOGS, MENU_ITEM_EXP_FACTORY_RESET, MENU_ITEM_EXPERIMENTAL_BACK);
// V63ea: every grey-mode setting is adjusted inside the tuning demo (its HUD); V63ia: or on Grey Settings, the same
// rows as an ordinary menu page (a dynamic page, so not listed here: see menuTftItemIdForIndex).
MENU_ITEMS(menu_items_oled_special, MENU_ITEM_OLED2_GAMEPLAY, MENU_ITEM_OLED2_DEMO, MENU_ITEM_OLED2_SETTINGS, MENU_ITEM_OLED2_PROBE, MENU_ITEM_OLED2_BACK);
MENU_ITEMS(menu_items_erase_confirm, MENU_ITEM_ERASE_CANCEL, MENU_ITEM_ERASE_CONFIRM);
#undef MENU_ITEMS

#define MENU_PAGE_DEF(p, arr) { (uint8_t)(p), (uint8_t)(sizeof(arr) / sizeof(arr[0])), arr }
static const MenuPageDef menu_page_defs[] PROGMEM = {
  MENU_PAGE_DEF(MENU_PAGE_MAIN, menu_items_main),
  MENU_PAGE_DEF(MENU_PAGE_PLAY_GAME, menu_items_play),
  MENU_PAGE_DEF(MENU_PAGE_NEW_WORLD, menu_items_new_world),
  MENU_PAGE_DEF(MENU_PAGE_ENGINE_SETTINGS, menu_items_engine),
  MENU_PAGE_DEF(MENU_PAGE_CHUNK_LOADING, menu_items_chunk_loading),   // V64i
  MENU_PAGE_DEF(MENU_PAGE_RENDER_SETTINGS, menu_items_render),
  MENU_PAGE_DEF(MENU_PAGE_DISPLAY_SETTINGS, menu_items_display),
  MENU_PAGE_DEF(MENU_PAGE_WIFI_SETTINGS, menu_items_wifi),
  MENU_PAGE_DEF(MENU_PAGE_LOG_SETTINGS, menu_items_log),
  MENU_PAGE_DEF(MENU_PAGE_LOG_WIPE_CONFIRM, menu_items_wipe),
  MENU_PAGE_DEF(MENU_PAGE_LOG_CATEGORIES, menu_items_log_categories),
  MENU_PAGE_DEF(MENU_PAGE_LOG_STORAGE, menu_items_log_storage),
  MENU_PAGE_DEF(MENU_PAGE_LOG_TRIM_CONFIRM, menu_items_log_trim),
  MENU_PAGE_DEF(MENU_PAGE_WIFI_MODE, menu_items_wifi_mode),
  MENU_PAGE_DEF(MENU_PAGE_OTHERS, menu_items_others),
  MENU_PAGE_DEF(MENU_PAGE_EXPERIMENTAL, menu_items_experimental),
  MENU_PAGE_DEF(MENU_PAGE_ERASE_CONFIRM, menu_items_erase_confirm),
  MENU_PAGE_DEF(MENU_PAGE_OLED_SPECIAL, menu_items_oled_special),
  MENU_PAGE_DEF(MENU_PAGE_LOG_CONVERT, menu_items_log_convert),   // V63gf
};
#undef MENU_PAGE_DEF

static inline bool menuPageDefFor(MenuPageId page, MenuPageDef& out, bool sweep = false) {
  for (unsigned i = 0; i < sizeof(menu_page_defs) / sizeof(menu_page_defs[0]); ++i) {
#if defined(ARDUINO_ARCH_ESP8266) || defined(ARDUINO_ARCH_ESP32) || defined(__AVR__)
    memcpy_P(&out, &menu_page_defs[i], sizeof(out));
#else
    out = menu_page_defs[i];
#endif
    if (out.page == (uint8_t)page) {
      if (page == MENU_PAGE_RENDER_SETTINGS && sweep) {
        out.items = menu_items_render_sweep;
        out.count = (uint8_t)(sizeof(menu_items_render_sweep) / sizeof(menu_items_render_sweep[0]));
      }
      if (page == MENU_PAGE_DISPLAY_SETTINGS && !displayOledOnly()) {
        out.items = menu_items_display_tft;
        out.count = (uint8_t)(sizeof(menu_items_display_tft) / sizeof(menu_items_display_tft[0]));
      }
      if (page == MENU_PAGE_EXPERIMENTAL && displayOledOnly()) {
        out.items = menu_items_experimental_oled;
        out.count = (uint8_t)(sizeof(menu_items_experimental_oled) / sizeof(menu_items_experimental_oled[0]));
      }
      return true;
    }
  }
  return false;
}
static inline MenuItemId menuPageItemAt(const MenuPageDef& def, int index) {
  if (index < 0 || index >= def.count) return MENU_ITEM_NONE;
  return (MenuItemId)menuDatabaseReadU16(&def.items[index]);
}
