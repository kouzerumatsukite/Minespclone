#pragma once

// Static, flash-resident menu metadata types.
// This header intentionally does not alter menu construction or dispatch yet.

#include <stddef.h>
#include <stdint.h>
#include <string.h>

#if defined(ARDUINO_ARCH_ESP8266) || defined(ARDUINO_ARCH_ESP32) || defined(__AVR__)
  #include <pgmspace.h>
#else
  // Host builds use ordinary addressable memory for PROGMEM test fixtures.
  #ifndef PROGMEM
    #define PROGMEM
  #endif
#endif

// Page identity is separate from item identity: a page owns a list of items,
// while an item is one selectable row within that page.
enum MenuPageId : uint8_t {
  MENU_PAGE_NONE = 0,
  MENU_PAGE_MAIN,
  MENU_PAGE_PLAY_GAME,
  MENU_PAGE_NEW_WORLD,
  MENU_PAGE_ENGINE_SETTINGS,
  MENU_PAGE_RENDER_SETTINGS,
  MENU_PAGE_DISPLAY_SETTINGS,
  MENU_PAGE_WIFI_SETTINGS,
  MENU_PAGE_LOG_SETTINGS,
  MENU_PAGE_LOG_FILES,
  MENU_PAGE_LOG_WIPE_CONFIRM,
  MENU_PAGE_LOG_CATEGORIES,
  MENU_PAGE_LOG_STORAGE,        // V63be
  MENU_PAGE_LOG_TRIM_CONFIRM,   // V63be
  MENU_PAGE_WIFI_MODE,          // V63cg
  MENU_PAGE_OTHERS,             // V63ct: About, Experimental, Reset
  MENU_PAGE_EXPERIMENTAL,       // V63ct
  MENU_PAGE_ERASE_CONFIRM,      // V63cu: shared Cancel / Erase page for the three resets
  MENU_PAGE_OLED_SPECIAL,       // V63dz: Experimental > OLED Special Mode
  MENU_PAGE_LOG_CONVERT,        // V63gf: Log storage > Convert logs
  MENU_PAGE_OLED2_SETTINGS,     // V63ia: OLED Special Mode > Grey Settings (the tuning rows, no grey mode)
  MENU_PAGE_CHUNK_LOADING       // V64i: Engine Settings > Chunk Loading (Load order, Unknown chunks, V64 switches)
};

// Stable identity for individual menu entries. IDs are not cursor positions.
enum MenuItemId : uint16_t {
  MENU_ITEM_NONE = 0,

  MENU_ITEM_MAIN_PLAY_GAME,
  MENU_ITEM_MAIN_ENGINE_SETTINGS,
  MENU_ITEM_MAIN_RENDER_SETTINGS,
  MENU_ITEM_MAIN_DISPLAY_SETTINGS,
  MENU_ITEM_MAIN_WIFI_SETTINGS,
  MENU_ITEM_MAIN_LOG_SETTINGS,

  MENU_ITEM_PLAY_SAVE_SLOT,
  MENU_ITEM_PLAY_RUN_MODE,
  MENU_ITEM_PLAY_CONTINUE_WORLD,
  MENU_ITEM_PLAY_NEW_WORLD,
  MENU_ITEM_PLAY_BACK,

  MENU_ITEM_NEW_WORLD_PRESET,
  MENU_ITEM_NEW_WORLD_SEED,
  MENU_ITEM_NEW_WORLD_HORIZ_SIZE,
  MENU_ITEM_NEW_WORLD_GROUND_HEIGHT,
  MENU_ITEM_NEW_WORLD_WATER_LEVEL,
  MENU_ITEM_NEW_WORLD_START,
  MENU_ITEM_NEW_WORLD_BACK,

  MENU_ITEM_ENGINE_SLAB_POOL,
  MENU_ITEM_ENGINE_REGION_CACHE,
  MENU_ITEM_ENGINE_CHUNK_STEPS,
  MENU_ITEM_ENGINE_RETRY_STEPS,
  MENU_ITEM_ENGINE_BACK,

  MENU_ITEM_RENDER_FOV,
  MENU_ITEM_RENDER_RAY_STEPS,
  MENU_ITEM_RENDER_FOG,
  MENU_ITEM_RENDER_CROSSHAIR,
  MENU_ITEM_RENDER_RENDERER,
  MENU_ITEM_RENDER_PACKET_RAYS,
  MENU_ITEM_RENDER_BACK,

  MENU_ITEM_DISPLAY_OUTPUT_MODE,
  MENU_ITEM_DISPLAY_INTERLACE,
  MENU_ITEM_DISPLAY_BRIGHTNESS,
  MENU_ITEM_DISPLAY_INVERT,
  MENU_ITEM_DISPLAY_BACK,

  MENU_ITEM_WIFI_MODE,
  MENU_ITEM_WIFI_SCAN,
  MENU_ITEM_WIFI_RECONNECT,
  MENU_ITEM_WIFI_BACK,

  MENU_ITEM_LOG_SHOW_SESSION,
  MENU_ITEM_LOG_RECORD,
  MENU_ITEM_LOG_WS,
  MENU_ITEM_LOG_BROWSE,
  MENU_ITEM_LOG_WIPE,
  MENU_ITEM_LOG_BACK,

  MENU_ITEM_LOG_FILE_ENTRY,
  MENU_ITEM_LOG_FILES_BACK,
  MENU_ITEM_LOG_WIPE_CANCEL,
  MENU_ITEM_LOG_WIPE_CONFIRM,

  // V63ba: logging switch, category page (order of the LOGCAT_ items = LogCategory in log_filter.h)
  MENU_ITEM_LOG_ENABLED,
  MENU_ITEM_LOG_CATEGORIES,
  MENU_ITEM_LOGCAT_CHUNK,
  MENU_ITEM_LOGCAT_SLOT,
  MENU_ITEM_LOGCAT_POOL,
  MENU_ITEM_LOGCAT_FPS,
  MENU_ITEM_LOGCAT_OLED,
  MENU_ITEM_LOGCAT_DEBUG,
  MENU_ITEM_LOGCAT_OTHER,
  MENU_ITEM_LOGCAT_BACK,

  MENU_ITEM_ENGINE_STREAM_BUDGET,  // V63bc

  // V63be: Log Storage page (limit, usage, flash free, wipe) and the trim confirmation
  MENU_ITEM_LOG_STORAGE,
  MENU_ITEM_LOG_LIMIT,
  MENU_ITEM_LOG_USAGE,
  MENU_ITEM_FLASH_FREE,
  MENU_ITEM_LOG_STORAGE_BACK,
  MENU_ITEM_LOG_TRIM_CANCEL,
  MENU_ITEM_LOG_TRIM_CONFIRM,
  // V63cg: Wi-Fi Mode page (one item per mode) and the portal/DNS switch
  MENU_ITEM_WIFI_MODE_APSTA,
  MENU_ITEM_WIFI_MODE_AP,
  MENU_ITEM_WIFI_MODE_STA,
  MENU_ITEM_WIFI_PORTAL,
  // V63ct: Others page
  MENU_ITEM_MAIN_OTHERS,
  MENU_ITEM_OTHERS_ABOUT,
  MENU_ITEM_OTHERS_EXPERIMENTAL,
  MENU_ITEM_OTHERS_RESET,
  MENU_ITEM_OTHERS_BACK,
  MENU_ITEM_EXPERIMENTAL_BACK,
  // V63cu: Experimental resets and their confirmation
  MENU_ITEM_EXP_RESET_SETTINGS,
  MENU_ITEM_EXP_RESET_SETTINGS_LOGS,
  MENU_ITEM_EXP_FACTORY_RESET,
  MENU_ITEM_ERASE_CANCEL,
  MENU_ITEM_ERASE_CONFIRM,
  MENU_ITEM_LOG_PX1_WINDOW,     // V63dg
  MENU_ITEM_LOG_PX1_TABLE,      // V63dh
  MENU_ITEM_EXP_PX1_BENCH,      // V63dk
  // V63dz: OLED Special Mode (OLED-only boards)
  MENU_ITEM_EXP_OLED_SPECIAL,
  MENU_ITEM_OLED2_GAMEPLAY,
  MENU_ITEM_OLED2_DEMO,
  MENU_ITEM_OLED2_BACK,
  MENU_ITEM_OLED2_PROBE,        // V63ee
  MENU_ITEM_OTHERS_MEMORY,      // V63ga: Memory diag
  // V63gf: Log storage > log conversion
  MENU_ITEM_LOG_COMPRESS_ALL,
  MENU_ITEM_LOG_COMPRESS_PICK,
  MENU_ITEM_LOG_RECOMPRESS_ALL,
  MENU_ITEM_LOG_UNCOMPRESS_ALL,
  MENU_ITEM_LOG_CONVERT,        // Log storage row that opens the page
  MENU_ITEM_LOG_CONVERT_BACK,
  MENU_ITEM_EXP_USB_HOST,       // V63gm: USB keyboard / mouse on/off
  MENU_ITEM_EXP_DEMO_MODE,      // V63gr: Demo mode Auto / Always / Off
  MENU_ITEM_RENDER_UNKNOWN,     // V64b (R1): Unknown chunks Air / Fog
  MENU_ITEM_ENGINE_LOAD_ORDER,  // V64d (R3): Load order View / Nearest
  MENU_ITEM_RENDER_CLOUDS,      // Sky clouds: Off / Fast / Fancy
  MENU_ITEM_RENDER_TEX_CACHE,   // V63ht: texture cache On / Off
  // V63ia: Grey Settings page. Its rows are the tuning demo's rows (oled2::Row), so they share one item id.
  MENU_ITEM_OLED2_SETTINGS,     // OLED Special Mode row that opens the page
  MENU_ITEM_OLED2_SET_ROW,      // any tuning row (which one: oled2::menuRowAt)
  MENU_ITEM_OLED2_SET_APPLY,
  MENU_ITEM_OLED2_SET_BACK,
  // V64i: Engine Settings > Chunk Loading. Load Order and Unknown chunks move here; one On / Off row per V64 part.
  MENU_ITEM_ENGINE_CHUNK_LOADING,   // Engine row that opens the page
  MENU_ITEM_CL_DEMAND,              // RES_F_DEMAND
  MENU_ITEM_CL_PREDICT,             // RES_F_PREDICT
  MENU_ITEM_CL_EVICT,               // RES_F_EVICT_VIEW
  MENU_ITEM_CL_PRESAVE,             // RES_F_PRESAVE
  MENU_ITEM_CL_COOLDOWN,            // RES_F_COOLDOWN
  MENU_ITEM_CL_BACK,
  MENU_ITEM_VIEW_DISTANCE,
  MENU_ITEM_CL_SWAP,                // V64bv: RES_F_SWAP, Chunk Loading's 8th switch row
  MENU_ITEM_CL_NEAR,                // V64cg: RES_F_NEAR
  MENU_ITEM_CL_BURIED,              // V64cg: RES_F_BURIED
  MENU_ITEM_NEW_WORLD_HEIGHT,
  MENU_ITEM_DISPLAY_SKY_TIME,
  MENU_ITEM_COUNT  // Keep last so validation covers newly appended items.
};

enum MenuAction : uint8_t {
  MENU_ACTION_NONE = 0,
  MENU_ACTION_ENTER_MENU,
  MENU_ACTION_EXECUTE,
  MENU_ACTION_ADJUST,
  MENU_ACTION_BACK
};

enum MenuParamType : uint8_t {
  MENU_PARAM_NONE = 0,
  MENU_PARAM_UINT16,
  MENU_PARAM_MENU_PAGE,
  MENU_PARAM_POINTER
};

union MenuActionValue {
  uint16_t number;
  MenuPageId page;
  const void* pointer;
};

struct MenuActionParam {
  MenuParamType type;
  MenuActionValue value;
};

// All strings referenced by a descriptor are expected to reside in flash
// alongside the descriptor. Runtime values remain outside this structure.
struct MenuDescriptor {
  MenuItemId id;
  const char* name;
  const char* description;  // May contain ANSI SGR sequences and '\\n'.
  MenuAction action;
  MenuActionParam parameter;
};

// Copy a complete descriptor out of flash before inspecting its fields.
// memcpy_P is supplied by the ESP pgmspace compatibility layer; on host,
// ordinary memcpy is sufficient because PROGMEM is empty.
static inline void menuDatabaseRead(const MenuDescriptor* source,
                                    MenuDescriptor& destination) {
#if defined(ARDUINO_ARCH_ESP8266) || defined(ARDUINO_ARCH_ESP32) || defined(__AVR__)
  memcpy_P(&destination, source, sizeof(MenuDescriptor));
#else
  memcpy(&destination, source, sizeof(MenuDescriptor));
#endif
}

// Read a flash-resident string one byte at a time. This avoids treating a
// PROGMEM string as an ordinary RAM pointer on ESP8266.
static inline char menuDatabaseReadChar(const char* source, size_t offset) {
#if defined(ARDUINO_ARCH_ESP8266) || defined(ARDUINO_ARCH_ESP32) || defined(__AVR__)
  return (char)pgm_read_byte(source + offset);
#else
  return source[offset];
#endif
}

static inline uint16_t menuDatabaseReadU16(const void* source) {
#if defined(ARDUINO_ARCH_ESP8266) || defined(ARDUINO_ARCH_ESP32) || defined(__AVR__)
  // Two byte reads, as fonts.h does: pgm_read_word on the first menu table read raised Exception 3
  // (LoadStoreError) at the table address on the ESP8266 (V63ak..V63ap hardware capture).
  const uint8_t* p = (const uint8_t*)source;
  return (uint16_t)((uint16_t)pgm_read_byte(p) | ((uint16_t)pgm_read_byte(p + 1) << 8));
#else
  return *(const uint16_t*)source;
#endif
}

// A page parameter is stored in MenuActionValue::number (the first union member) and read back from there.
#define MENU_PAGE_PARAM(p) { MENU_PARAM_MENU_PAGE, { (uint16_t)(p) } }
static inline MenuPageId menuParamPage(const MenuActionParam& p) { return (MenuPageId)p.value.number; }

static inline bool menuDatabaseIdValid(MenuItemId id) {
  return id > MENU_ITEM_NONE && id < MENU_ITEM_COUNT;
}
