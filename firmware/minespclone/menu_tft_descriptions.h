#pragma once

// Flash-resident static descriptions for the TFT menu.
#include "menu_database.h"

#define MENU_TFT_DESC(symbol, text) static const char symbol[] PROGMEM = text
MENU_TFT_DESC(menu_desc_main_play, "\033[36mOpen a saved world\033[0m or set up a world.\nChoose slot and mode before entering.");
MENU_TFT_DESC(menu_desc_main_engine, "Tune the sub-chunk and region cache.\nControls memory use and streaming capacity.");
MENU_TFT_DESC(menu_desc_main_render, "Adjust camera and ray traversal settings.\nBalance image detail against render speed.");
MENU_TFT_DESC(menu_desc_main_wifi, "Configure Wi-Fi mode and reconnect.\nNetwork status remains pinned below.");
MENU_TFT_DESC(menu_desc_main_logs, "Configure log recording, browse saved sessions, or view the live console.\nManage stored log files.");
MENU_TFT_DESC(menu_desc_play_slot, "Choose one of three separate slots.\nTerrain and player are stored per slot.");
MENU_TFT_DESC(menu_desc_play_mode, "LCD Only, LCD+Srv, or Server rendering.\nControls gameplay rendering and sync.");
MENU_TFT_DESC(menu_desc_play_continue, "Load saved terrain and player position.\nNeeds valid metadata and enough pool memory.");
MENU_TFT_DESC(menu_desc_play_new, "Choose terrain type before generation.\nThe selected slot is replaced on start.");
MENU_TFT_DESC(menu_desc_new_preset, "Choose the terrain generation preset.\nChanges terrain shape and features.");
MENU_TFT_DESC(menu_desc_new_seed, "Deterministic seed.\nSame seed and version reproduce the same generated terrain.");
MENU_TFT_DESC(menu_desc_new_size, "Set the loaded world window width and depth.\nLarger windows use more pool memory.");
MENU_TFT_DESC(menu_desc_new_ground, "Set the base terrain height in blocks.\nAffects land height and sky room.");
MENU_TFT_DESC(menu_desc_new_water, "Set water surface height in blocks.\nKeep below the base ground height.");
MENU_TFT_DESC(menu_desc_new_start, "Generate and save the new world.\nThe selected save slot will be replaced.");
MENU_TFT_DESC(menu_desc_engine_pool, "Maximum resident 8x8x8 sub-chunk slots.\nAuto uses free heap; manual cap wins.");
MENU_TFT_DESC(menu_desc_engine_cache, "Set cached region entries.\nMore entries reduce disk reads but use RAM.");
MENU_TFT_DESC(menu_desc_render_fov, "Wider view shows more surroundings.\nChanges camera projection.");
MENU_TFT_DESC(menu_desc_render_steps, "Higher values trace rays farther.\nMore work per pixel; lower is faster.");
MENU_TFT_DESC(menu_desc_render_fog, "Blend distant land into the sky color.\nA visual depth cue; geometry stays the same.");
MENU_TFT_DESC(menu_desc_render_crosshair, "Show the aim marker at screen center.\nUseful for targeting and mining blocks.");
MENU_TFT_DESC(menu_desc_render_interlace, "Alternate LCD lines between passes.\nLess work per pass; may show artifacts.");
MENU_TFT_DESC(menu_desc_render_renderer, "Choose the voxel traversal strategy.\nRenderer mode controls pitch, caching, and lane memory.");
MENU_TFT_DESC(menu_desc_render_packet, "Rays processed as a single packet.\nWide packets need more lane memory.");
MENU_TFT_DESC(menu_desc_wifi_mode, "Choose AP/station operating mode.\nAP provides local control access.");
MENU_TFT_DESC(menu_desc_wifi_scan, "Find nearby wireless networks and select one.\nEnter its password with the TFT keyboard.");
MENU_TFT_DESC(menu_desc_wifi_reconnect, "Retry the saved station connection now.\nSTA/AP status stays visible below.");
MENU_TFT_DESC(menu_desc_logs_show, "Open the live rolling console history.\nArrow keys scroll; Select returns here.");
MENU_TFT_DESC(menu_desc_logs_record, "Append logs to flash as a separate session.\nSetting is remembered across reboots.");
MENU_TFT_DESC(menu_desc_logs_browse, "Browse saved session log files on LittleFS.\nNewest sessions appear first.");
MENU_TFT_DESC(menu_desc_logs_wipe, "Delete all saved session log files.\nA confirmation is required before wiping.");
MENU_TFT_DESC(menu_desc_log_empty, "No recorded sessions were found in /logs.");
MENU_TFT_DESC(menu_desc_log_entry, "Open this saved log in the full-screen scrollable viewer.\nSelect returns to the files list.");
MENU_TFT_DESC(menu_desc_wipe_cancel, "Keep all recorded session logs.");
MENU_TFT_DESC(menu_desc_wipe_confirm, "Permanently delete all saved session logs.\nThe recording setting will remain unchanged.");
#undef MENU_TFT_DESC

static const MenuDescriptor menu_tft_descriptions[] PROGMEM = {
  { MENU_ITEM_MAIN_PLAY_GAME, nullptr, menu_desc_main_play, MENU_ACTION_NONE, { MENU_PARAM_NONE, { 0 } } },
  { MENU_ITEM_MAIN_ENGINE_SETTINGS, nullptr, menu_desc_main_engine, MENU_ACTION_NONE, { MENU_PARAM_NONE, { 0 } } },
  { MENU_ITEM_MAIN_RENDER_SETTINGS, nullptr, menu_desc_main_render, MENU_ACTION_NONE, { MENU_PARAM_NONE, { 0 } } },
  { MENU_ITEM_MAIN_WIFI_SETTINGS, nullptr, menu_desc_main_wifi, MENU_ACTION_NONE, { MENU_PARAM_NONE, { 0 } } },
  { MENU_ITEM_MAIN_LOG_SETTINGS, nullptr, menu_desc_main_logs, MENU_ACTION_NONE, { MENU_PARAM_NONE, { 0 } } },
  { MENU_ITEM_PLAY_SAVE_SLOT, nullptr, menu_desc_play_slot, MENU_ACTION_NONE, { MENU_PARAM_NONE, { 0 } } },
  { MENU_ITEM_PLAY_RUN_MODE, nullptr, menu_desc_play_mode, MENU_ACTION_NONE, { MENU_PARAM_NONE, { 0 } } },
  { MENU_ITEM_PLAY_CONTINUE_WORLD, nullptr, menu_desc_play_continue, MENU_ACTION_NONE, { MENU_PARAM_NONE, { 0 } } },
  { MENU_ITEM_PLAY_NEW_WORLD, nullptr, menu_desc_play_new, MENU_ACTION_NONE, { MENU_PARAM_NONE, { 0 } } },
  { MENU_ITEM_NEW_WORLD_PRESET, nullptr, menu_desc_new_preset, MENU_ACTION_NONE, { MENU_PARAM_NONE, { 0 } } },
  { MENU_ITEM_NEW_WORLD_SEED, nullptr, menu_desc_new_seed, MENU_ACTION_NONE, { MENU_PARAM_NONE, { 0 } } },
  { MENU_ITEM_NEW_WORLD_HORIZ_SIZE, nullptr, menu_desc_new_size, MENU_ACTION_NONE, { MENU_PARAM_NONE, { 0 } } },
  { MENU_ITEM_NEW_WORLD_GROUND_HEIGHT, nullptr, menu_desc_new_ground, MENU_ACTION_NONE, { MENU_PARAM_NONE, { 0 } } },
  { MENU_ITEM_NEW_WORLD_WATER_LEVEL, nullptr, menu_desc_new_water, MENU_ACTION_NONE, { MENU_PARAM_NONE, { 0 } } },
  { MENU_ITEM_NEW_WORLD_START, nullptr, menu_desc_new_start, MENU_ACTION_NONE, { MENU_PARAM_NONE, { 0 } } },
  { MENU_ITEM_ENGINE_SLAB_POOL, nullptr, menu_desc_engine_pool, MENU_ACTION_NONE, { MENU_PARAM_NONE, { 0 } } },
  { MENU_ITEM_ENGINE_REGION_CACHE, nullptr, menu_desc_engine_cache, MENU_ACTION_NONE, { MENU_PARAM_NONE, { 0 } } },
  { MENU_ITEM_RENDER_FOV, nullptr, menu_desc_render_fov, MENU_ACTION_NONE, { MENU_PARAM_NONE, { 0 } } },
  { MENU_ITEM_RENDER_RAY_STEPS, nullptr, menu_desc_render_steps, MENU_ACTION_NONE, { MENU_PARAM_NONE, { 0 } } },
  { MENU_ITEM_RENDER_FOG, nullptr, menu_desc_render_fog, MENU_ACTION_NONE, { MENU_PARAM_NONE, { 0 } } },
  { MENU_ITEM_RENDER_CROSSHAIR, nullptr, menu_desc_render_crosshair, MENU_ACTION_NONE, { MENU_PARAM_NONE, { 0 } } },
  { MENU_ITEM_RENDER_INTERLACE, nullptr, menu_desc_render_interlace, MENU_ACTION_NONE, { MENU_PARAM_NONE, { 0 } } },
  { MENU_ITEM_RENDER_RENDERER, nullptr, menu_desc_render_renderer, MENU_ACTION_NONE, { MENU_PARAM_NONE, { 0 } } },
  { MENU_ITEM_RENDER_PACKET_RAYS, nullptr, menu_desc_render_packet, MENU_ACTION_NONE, { MENU_PARAM_NONE, { 0 } } },
  { MENU_ITEM_WIFI_MODE, nullptr, menu_desc_wifi_mode, MENU_ACTION_NONE, { MENU_PARAM_NONE, { 0 } } },
  { MENU_ITEM_WIFI_SCAN, nullptr, menu_desc_wifi_scan, MENU_ACTION_NONE, { MENU_PARAM_NONE, { 0 } } },
  { MENU_ITEM_WIFI_RECONNECT, nullptr, menu_desc_wifi_reconnect, MENU_ACTION_NONE, { MENU_PARAM_NONE, { 0 } } },
  { MENU_ITEM_LOG_SHOW_SESSION, nullptr, menu_desc_logs_show, MENU_ACTION_NONE, { MENU_PARAM_NONE, { 0 } } },
  { MENU_ITEM_LOG_RECORD, nullptr, menu_desc_logs_record, MENU_ACTION_NONE, { MENU_PARAM_NONE, { 0 } } },
  { MENU_ITEM_LOG_BROWSE, nullptr, menu_desc_logs_browse, MENU_ACTION_NONE, { MENU_PARAM_NONE, { 0 } } },
  { MENU_ITEM_LOG_WIPE, nullptr, menu_desc_logs_wipe, MENU_ACTION_NONE, { MENU_PARAM_NONE, { 0 } } },
  { MENU_ITEM_LOG_FILE_ENTRY, nullptr, menu_desc_log_entry, MENU_ACTION_NONE, { MENU_PARAM_NONE, { 0 } } },
  { MENU_ITEM_LOG_WIPE_CANCEL, nullptr, menu_desc_wipe_cancel, MENU_ACTION_NONE, { MENU_PARAM_NONE, { 0 } } },
  { MENU_ITEM_LOG_WIPE_CONFIRM, nullptr, menu_desc_wipe_confirm, MENU_ACTION_NONE, { MENU_PARAM_NONE, { 0 } } }
};

static const char* menuTftDescriptionForId(MenuItemId id) {
  for (unsigned i = 0; i < sizeof(menu_tft_descriptions) / sizeof(menu_tft_descriptions[0]); ++i) {
    MenuDescriptor entry = {};
    menuDatabaseRead(&menu_tft_descriptions[i], entry);
    if (entry.id == id) return entry.description;
  }
  return nullptr;
}
