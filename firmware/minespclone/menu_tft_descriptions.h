#pragma once

// Flash-resident static descriptions for the TFT menu.
#include "menu_database.h"

#define MENU_TFT_DESC(symbol, text) static const char symbol[] PROGMEM = text
MENU_TFT_DESC(menu_desc_main_play, "\033[36mOpen a saved world\033[0m or set up a world. Choose slot and mode before entering.");
MENU_TFT_DESC(menu_desc_main_engine, "\033[0mTune the sub-chunk and region cache. Controls memory use and streaming capacity.");
MENU_TFT_DESC(menu_desc_main_render, "\033[36mAdjust render and ray\033[0m traversal settings. Balance image detail against render speed.");
MENU_TFT_DESC(menu_desc_main_wifi, "\033[36mConfigure Wi-Fi\033[0m mode and reconnect. Network status remains pinned below.");
MENU_TFT_DESC(menu_desc_main_logs, "\033[36mConfigure log\033[0m recording, browse saved sessions, or view the live console. Manage stored log files.");
MENU_TFT_DESC(menu_desc_play_slot, "\033[36mWorld session\033[0m is saved in each slot. Slot is saved in flash.");
MENU_TFT_DESC(menu_desc_play_mode, "\033[36mLCD Only, LCD+Srv, or Server rendering. Controls gameplay rendering and sync.");
MENU_TFT_DESC(menu_desc_play_continue, "\033[36mLoad saved world session \033[0m from choosen slot.");
MENU_TFT_DESC(menu_desc_play_new, "\033[36mCreate new world.\033[0m The selected slot will be replaced on start.");
MENU_TFT_DESC(menu_desc_new_preset, "\033[36mChoose the preset\033[0m of terrain generation. Changes terrain shape and features.");
MENU_TFT_DESC(menu_desc_new_seed, "\033[36mDeterministic seed.\033[0m Same seed and version reproduce the same generated terrain.");
MENU_TFT_DESC(menu_desc_new_size, "\033[36mSet the loaded world\033[0m window width and depth. Larger windows use more pool memory.");
MENU_TFT_DESC(menu_desc_new_ground, "\033[36mSet the base terrain height\033[0m in blocks. Affects land height and sky room.");
MENU_TFT_DESC(menu_desc_new_water, "\033[36mSet water surface height\033[0m in blocks. Keep below the base ground height.");
MENU_TFT_DESC(menu_desc_new_start, "\033[36mGenerate and save the new world.\033[0m The selected save slot will be replaced.");
MENU_TFT_DESC(menu_desc_engine_pool, "\033[0mMaximum resident 8x8x8 sub-chunk slots. Auto uses full free heap; manual cap wins.");
MENU_TFT_DESC(menu_desc_engine_steps, "\033[36mChunk loads per game tick.\033[0m Higher fills the world faster but each tick takes longer. Default 4.");
MENU_TFT_DESC(menu_desc_engine_retry, "\033[36mRetries of failed chunks per tick.\033[0m Taken from the load steps. 0 turns retries off. Default 2.");
MENU_TFT_DESC(menu_desc_engine_cache, "\033[0mSet cached region entries.\033[0m More entries reduce disk reads but use RAM.");
MENU_TFT_DESC(menu_desc_render_fov, "\033[36mChanges camera projection.\033[0m Wider view shows more surroundings.");
MENU_TFT_DESC(menu_desc_render_steps, "\033[0mHigher values trace rays farther. More work per pixel; lower is faster.");
MENU_TFT_DESC(menu_desc_render_fog, "\033[0mBlend distant land into the sky color. A visual depth cue; geometry stays the same.");
MENU_TFT_DESC(menu_desc_render_crosshair, "\033[0mShow the aim marker at screen center. Useful for targeting and mining blocks.");
MENU_TFT_DESC(menu_desc_render_interlace, "\033[0mAlternate LCD lines between passes. Less work per pass; may show artifacts.");
MENU_TFT_DESC(menu_desc_render_renderer, "\033[0mChoose the voxel traversal strategy. Renderer mode controls pitch, caching, and lane memory.");
MENU_TFT_DESC(menu_desc_render_packet, "\033[0mRays processed as a single packet. Wide packets need more lane memory.");
MENU_TFT_DESC(menu_desc_wifi_mode, "\033[36mChoose WiFi operating mode.\033[0m STA connects to other WiFi, AP provides local control access.");
MENU_TFT_DESC(menu_desc_wifi_scan, "\033[36mFind nearby\033[0m wireless networks and select one. Enter its password with the TFT keyboard.");
MENU_TFT_DESC(menu_desc_wifi_reconnect, "\033[0mRetry the saved station\033[0m connection now. STA/AP status stays visible below.");
MENU_TFT_DESC(menu_desc_logs_show, "\033[36mOpen the live rolling console history.\033[36m Arrow keys scroll; Select returns here.");
MENU_TFT_DESC(menu_desc_logs_record, "\033[36mAppend logs to flash\033[0m as a separate session. Setting is remembered across reboots.");
MENU_TFT_DESC(menu_desc_logs_ws, "\033[36mSend live log lines to web clients\033[0m over the WebSocket. Turn off to save heap and Wi-Fi time. Remembered across reboots.");
MENU_TFT_DESC(menu_desc_logs_browse, "\033[36mBrowse saved session log\033[0m files on LittleFS. Newest sessions appear first.");
MENU_TFT_DESC(menu_desc_logs_wipe, "\033[36mDelete all saved session log\033[0m files. A confirmation is required before wiping.");
MENU_TFT_DESC(menu_desc_log_empty, "\033[36mNo recorded sessions\033[0m were found in /logs.");
MENU_TFT_DESC(menu_desc_log_entry, "\033[36mOpen this saved log in full-screen.\033[0m Arrow to scroll, select to return.");
MENU_TFT_DESC(menu_desc_wipe_cancel, "\033[36mKeep all recorded\033[0m session logs.");
MENU_TFT_DESC(menu_desc_wipe_confirm, "\033[36mPermanently delete all\033[0m saved session logs. The recording setting will remain unchanged.");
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
  { MENU_ITEM_ENGINE_CHUNK_STEPS, nullptr, menu_desc_engine_steps, MENU_ACTION_NONE, { MENU_PARAM_NONE, { 0 } } },
  { MENU_ITEM_ENGINE_RETRY_STEPS, nullptr, menu_desc_engine_retry, MENU_ACTION_NONE, { MENU_PARAM_NONE, { 0 } } },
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
  { MENU_ITEM_LOG_WS, nullptr, menu_desc_logs_ws, MENU_ACTION_NONE, { MENU_PARAM_NONE, { 0 } } },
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
