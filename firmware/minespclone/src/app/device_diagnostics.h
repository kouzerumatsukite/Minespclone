#pragma once
#include "../core/text_copy.h"   // V63ey: literal copies without unaligned loads

// ESP8266 crash forensics:
// - RTC breadcrumbs survive watchdog/software resets more reliably than RAM.
// - custom_crash_callback stores a compact postmortem snapshot without Serial,
//   heap allocation, Wi-Fi, display access, or yielding.
// - The Arduino core prints its normal exception / software-WDT stack dump.

#include <stdint.h>
#include <stddef.h>

#include "../core/platform_flash.h" // platformSerialPrintf / platformSnprintf / platformFlash: literals stay in flash on ESP8266

#if defined(ESP8266)
#include <Arduino.h>
#include <user_interface.h>

namespace MinespcloneDiag {

static constexpr uint32_t RTC_CRASH_OFFSET = 32; // 128-byte byte offset; OTA-reserved first 128 bytes skipped.
static constexpr uint32_t RTC_STAGE_OFFSET = 64; // 256-byte byte offset.
static constexpr uint32_t RTC_HEAP_OFFSET = 68;  // 272-byte byte offset; follows the 16-byte stage record.
static constexpr uint32_t RTC_ADMIN_PRE_HEAP_OFFSET = 76;  // 304-byte byte offset.
static constexpr uint32_t RTC_ADMIN_POST_HEAP_OFFSET = 84; // 336-byte byte offset.
static constexpr uint32_t RTC_STORAGE_OFFSET = 92; // 368-byte byte offset; 68-byte storage-operation record.
static constexpr uint32_t RTC_CONT_STACK_OFFSET = 109; // 436-byte byte offset; follows storage record.
static constexpr uint32_t BREADCRUMB_MAGIC = 0x4D534243UL; // "MSBC"
static constexpr uint32_t CRASH_MAGIC = 0x4D534352UL;      // "MSCR"
static constexpr uint32_t CRASH_VERSION = 1;
static constexpr uint32_t HEAP_MAGIC = 0x4D534850UL; // "MSHP"
static constexpr uint32_t CONT_STACK_MAGIC = 0x4D53434DUL; // "MSCM"; V62m outermost-only stack probe
static constexpr unsigned STACK_WORDS = 16;

enum Stage : uint32_t {
  STAGE_UNKNOWN = 0,
  STAGE_BOOT = 1,
  STAGE_FILESYSTEM = 2,
  STAGE_DISPLAY_INIT = 3,
  STAGE_TEXTURE_INIT = 4,
  STAGE_WIFI_INIT = 5,
  STAGE_SPLASH_DRAW = 6,
  STAGE_SPLASH_IDLE = 7,
  STAGE_MENU_MAIN = 8,
  STAGE_MENU_PLAY = 9,
  STAGE_MENU_NEW_WORLD = 10,
  STAGE_MENU_ENGINE = 11,
  STAGE_MENU_RENDER = 12,
  STAGE_MENU_RENDER_DONE = 13,
  STAGE_MENU_RENDER_SETTINGS = 14,
  STAGE_MENU_WIFI = 15,
  STAGE_GAMEPLAY = 16,
  STAGE_GAME_RENDER = 17,
  STAGE_WIFI_DISCONNECT = 18,
  STAGE_WIFI_SLEEP_MODE = 19,
  STAGE_WIFI_PERSISTENCE = 20,
  STAGE_WIFI_MODE = 21,
  STAGE_WIFI_SOFTAP = 22,
  STAGE_WIFI_AP_IP = 23,
  STAGE_WIFI_STA_BEGIN = 24,
  STAGE_WIFI_CONFIG_DONE = 25,
  STAGE_WIFI_WS_AUTH = 26,
  STAGE_WIFI_WS_EVENT = 27,
  STAGE_WIFI_HTTP_HANDLER = 28,
  STAGE_WIFI_ROOT_ROUTE = 29,
  STAGE_WIFI_BENCH_ROUTE = 30,
  STAGE_WIFI_ADMIN_ROUTES = 31,
  STAGE_WIFI_HTTP_BEGIN = 32,
  STAGE_LOOP_WS_CLEANUP = 33,
  STAGE_LOOP_WIFI_POLL = 34,
  STAGE_LOOP_ADMIN_SERVICE = 35,
  STAGE_LOOP_CAMERA_COMMAND = 36,
  STAGE_LOOP_SPLASH_WAIT = 37,
  STAGE_LOOP_MENU_SERVICE = 38,
  STAGE_LOOP_MENU_INPUT = 39,
  STAGE_WIFI_SERVER_READY = 40,
  STAGE_LOOP_SPLASH_YIELD = 41,
  STAGE_LOOP_MENU_YIELD = 42,
  STAGE_LOOP_SPLASH_RESUMED = 43,
  STAGE_SPLASH_SNAPSHOT_DONE = 44,
  STAGE_APP_LOOP_RETURNED = 45,
  STAGE_LOOP_END_SCHEDULED = 46,
  STAGE_LOOP_END_SCHEDULED_DONE = 47,
  STAGE_LOOP_END_RECURRENT = 48,
  STAGE_LOOP_END_DONE = 49,
  STAGE_ADMIN_MAILBOX_TAKE = 50,
  STAGE_ADMIN_MAILBOX_READY = 51,
  STAGE_ADMIN_COMMAND_BEGIN = 52,
  STAGE_ADMIN_CMD_START_WORLD = 53,
  STAGE_ADMIN_CMD_SAVE_WORLD = 54,
  STAGE_ADMIN_CMD_STOP_WORLD = 55,
  STAGE_ADMIN_CMD_ENGINE_CONFIG = 56,
  STAGE_ADMIN_CMD_WIFI_CONFIG = 57,
  STAGE_ADMIN_CMD_TOGGLE_WORLD = 58,
  STAGE_ADMIN_COMMAND_DONE = 59,
  STAGE_ADMIN_STATUS_THROTTLE = 60,
  STAGE_ADMIN_STATUS_FORMAT = 61,
  STAGE_ADMIN_STATUS_PUBLISH = 62,
  STAGE_ADMIN_STATUS_DONE = 63,
  STAGE_LOOP_ADMIN_RETURNED = 64,
  STAGE_MENU_RENDER_PREPARE = 65,
  STAGE_MENU_RENDER_CLEAR = 66,
  STAGE_MENU_RENDER_HEADER = 67,
  STAGE_MENU_RENDER_TITLE = 68,
  STAGE_MENU_RENDER_LOG = 69,
  STAGE_MENU_RENDER_ITEMS = 70,
  STAGE_MENU_RENDER_DESCRIPTION = 71,
  STAGE_MENU_RENDER_CONSOLE = 72,
  STAGE_MENU_RENDER_PAGE = 73,
  STAGE_LOOP_MENU_RESUMED = 74,
  STAGE_GAME_RENDER_HDDA = 75,
  STAGE_GAME_RENDER_VERTICAL_SWEEP = 76,
  STAGE_GAME_RENDER_PLANE_SWEEP = 77,
  STAGE_GAME_RENDER_DONE = 78,
  STAGE_LOOP_GAME_YIELD = 79,
  STAGE_LOOP_GAME_RESUMED = 80,
  STAGE_STACK_PROBE_ADMIN_SERVICE = 81,
  STAGE_STACK_PROBE_PLANE_RELEASE = 82,
  STAGE_STACK_PROBE_MENU_STATUS = 83,
  STAGE_STACK_PROBE_MENU_INPUT = 84,
  STAGE_STACK_PROBE_MENU_RENDER = 85,
  STAGE_STACK_PROBE_GAME_RENDER = 86,
  STAGE_STACK_PROBE_LOOP_END = 87,
  STAGE_STACK_PROBE_STOP_WORLD_SAVE = 88,
  STAGE_STACK_PROBE_SAVE_DISCOVERY = 89,
  STAGE_STACK_PROBE_SAVE_MAP_BUILD = 90,
  STAGE_STACK_PROBE_SAVE_COLUMN_FLUSH = 91,
  STAGE_STACK_PROBE_SAVE_POOL_RELEASE = 92,
  STAGE_STACK_PROBE_SAVE_MAP_REFRESH = 93,
  STAGE_STACK_PROBE_SAVE_META_ATOMIC = 94,
  STAGE_STACK_PROBE_SAVE_DIRTY_COUNT = 95,
  STAGE_STACK_PROBE_SAVE_COMPACT_WORLD = 96,
  STAGE_STACK_PROBE_COMPACT_WORLD_COLLECT = 97,
  STAGE_STACK_PROBE_COMPACT_WORLD_SORT = 98,
  STAGE_STACK_PROBE_COMPACT_ONE_REGION = 99,
  STAGE_STACK_PROBE_REGION_COMPACT_SCAN = 100,
  STAGE_STACK_PROBE_REGION_COMPACT_WRITE = 101,
  STAGE_STACK_PROBE_REGION_COMPACT_FINISH = 102,
  STAGE_STACK_PROBE_REGION_COMPACT_VERIFY = 103,
  STAGE_STACK_PROBE_REGION_COMPACT_COMMIT = 104,
  STAGE_STACK_PROBE_COMPACT_WORLD_COUNT = 105,
  STAGE_STACK_PROBE_COMPACT_PROGRESS = 106
};

enum StorageOperation : uint32_t {
  STORAGE_OP_NONE = 0,
  STORAGE_OP_OPEN = 1,
  STORAGE_OP_EXISTS = 2,
  STORAGE_OP_MKDIR = 3,
  STORAGE_OP_WRITE = 4,
  STORAGE_OP_READ = 5,
  STORAGE_OP_FLUSH = 6,
  STORAGE_OP_CLOSE = 7,
  STORAGE_OP_SIZE = 8,
  STORAGE_OP_SEEK = 9,
  STORAGE_OP_REMOVE = 10,
  STORAGE_OP_RENAME = 11,
  STORAGE_OP_DIR_OPEN = 12,
  STORAGE_OP_DIR_NEXT = 13,
  STORAGE_OP_RMDIR = 14,
  STORAGE_OP_TRUNCATE = 15
};

enum StorageContext : uint32_t {
  STORAGE_CTX_NONE = 0,
  STORAGE_CTX_SAVE_PREPARE = 1,
  STORAGE_CTX_META_PREPARE = 2,
  STORAGE_CTX_META_WRITE = 3,
  STORAGE_CTX_META_FINISH = 4,
  STORAGE_CTX_META_VERIFY = 5,
  STORAGE_CTX_META_COMMIT = 6,
  STORAGE_CTX_REGION_APPEND_SCAN = 7,
  STORAGE_CTX_REGION_APPEND_WRITE = 8,
  STORAGE_CTX_REGION_APPEND_FINISH = 9,
  STORAGE_CTX_REGION_COMPACT_SCAN = 10,
  STORAGE_CTX_REGION_COMPACT_WRITE = 11,
  STORAGE_CTX_REGION_COMPACT_FINISH = 12,
  STORAGE_CTX_REGION_COMPACT_VERIFY = 13,
  STORAGE_CTX_REGION_COMPACT_COMMIT = 14,
  STORAGE_CTX_SAVE_DISCOVERY = 15,
  STORAGE_CTX_REGION_COMPACT_PROGRESS_MAP = 16,
  STORAGE_CTX_REGION_APPEND_REPAIR = 17
};

struct Breadcrumb {
  uint32_t magic;
  uint32_t bootId;
  uint32_t stage;
  uint32_t checksum;
};

struct CrashRecord {
  uint32_t magic;
  uint32_t version;
  uint32_t bootId;
  uint32_t reason;
  uint32_t exccause;
  uint32_t epc1;
  uint32_t epc2;
  uint32_t epc3;
  uint32_t excvaddr;
  uint32_t depc;
  uint32_t stackStart;
  uint32_t stackEnd;
  uint32_t stage;
  uint32_t stackCount;
  uint32_t stackWords[STACK_WORDS];
  uint32_t checksum;
};

struct HeapSnapshot {
  uint32_t magic;
  uint32_t bootId;
  uint32_t stage;
  uint32_t sampleMillis;
  uint32_t freeHeap;
  uint32_t maxFreeBlock;
  uint32_t fragmentationPercent;
  uint32_t checksum;
};

struct ContStackSnapshot {
  uint32_t magic;
  uint32_t bootId;
  uint32_t stage;
  uint32_t priorFreeBytes;    // Previous painted-stack watermark before this isolated probe.
  uint32_t baselineFreeBytes; // Free bytes immediately after ESP.resetFreeContStack().
  uint32_t afterFreeBytes;    // Free bytes after the measured routine returned.
  uint32_t sampleMillis;
  uint32_t checksum;
};

struct StorageOperationRecord {
  uint32_t magic;
  uint32_t bootId;
  uint32_t sequence;
  uint32_t operation;
  uint32_t context;
  uint32_t phase; // 1 = operation entered; 2 = operation returned.
  uint32_t requested;
  uint32_t result;
  uint32_t startMillis;
  uint32_t elapsedMicros;
  uint32_t pathHash;
  uint32_t auxPathHash;
  char path[16];
  uint32_t checksum;
};

static_assert(sizeof(HeapSnapshot) == 32, "RTC heap snapshot layout changed");
static_assert(sizeof(StorageOperationRecord) == 68, "RTC storage operation layout changed");
static_assert(sizeof(ContStackSnapshot) == 32, "RTC continuation-stack probe layout changed");
static_assert(RTC_CONT_STACK_OFFSET + sizeof(ContStackSnapshot) / sizeof(uint32_t) <= 128,
              "RTC continuation-stack probe exceeds user memory");
static_assert(sizeof(Breadcrumb) == 16, "RTC breadcrumb must be 4-byte packed");
static_assert(sizeof(CrashRecord) == 124, "RTC crash record layout changed");

// Reused RTC staging buffer: keep the 32-byte snapshot off the constrained
// continuation stack while recording a just-measured routine.
static ContStackSnapshot contStackProbeScratch = {};
// Only the outermost probe may repaint the continuation stack. Nested probe
// scopes are phase breadcrumbs; repainting again would invalidate the parent
// probe's baseline and make its after-value incomparable.
static bool contStackProbeActive = false;
static void setStageQuiet(uint32_t stage);
static uint32_t getCurrentStage();
static inline void setContStackProbeActive(bool active) { contStackProbeActive = active; }

struct ContStackProbeScope {
  bool root;
  uint32_t parentStage;

  explicit ContStackProbeScope(uint32_t stage)
      : root(!contStackProbeActive), parentStage(getCurrentStage()) {
    if (root) contStackProbeActive = true;
    setStageQuiet(stage);
  }

  ~ContStackProbeScope() {
    // Also clears a root probe if its body returns early. On an early return,
    // intentionally leave the active phase breadcrumb in RTC.
    if (root) contStackProbeActive = false;
  }

  bool measuresStack() const { return root; }
  void complete() const { setStageQuiet(parentStage); }
};

static uint32_t boot_id = 0;
static uint32_t current_stage = STAGE_UNKNOWN;
// V63dr: the last stage printed by [TRACE]. Loud stages alternate with quiet loop stages, so comparing with
// current_stage printed e.g. MENU_RENDER on every OLED redraw; a loud stage now prints only when it differs from the
// last one printed. The RTC breadcrumb still follows every change.
static uint32_t last_logged_stage = 0xFFFFFFFFUL;
static uint32_t storage_context = STORAGE_CTX_NONE;
static uint32_t storage_sequence = 0;
static StorageOperationRecord active_storage_record = {};
static constexpr uint32_t STORAGE_MAGIC = 0x4D535354UL; // "MSST"
static constexpr uint32_t STORAGE_PHASE_BEGIN = 1;
static constexpr uint32_t STORAGE_PHASE_DONE = 2;
static constexpr uint32_t STORAGE_RESULT_UNKNOWN = 0xFFFFFFFFUL;
static constexpr uint32_t STORAGE_RESULT_ERROR = 0xFFFFFFFEUL;

static uint32_t checksumWords(const uint32_t* words, size_t count) {
  uint32_t h = 2166136261UL;
  for (size_t i = 0; i < count; ++i) {
    h ^= words[i];
    h *= 16777619UL;
  }
  return h;
}

// V63fh (SRAM hunt): GCC turns these switches into pointer tables in .rodata, i.e. DRAM on the ESP8266
// (CSWTCH: 424 + 68 + 60 B in the V63ff build). Compiled as plain branches the tables are gone; the texts are in flash.
#pragma GCC push_options
#pragma GCC optimize("no-tree-switch-conversion")
static const char* stageNameP(uint32_t stage) {
  switch (stage) {
    case STAGE_BOOT: return platformFlashP("BOOT");
    case STAGE_FILESYSTEM: return platformFlashP("FILESYSTEM_CONFIG");
    case STAGE_DISPLAY_INIT: return platformFlashP("DISPLAY_INIT");
    case STAGE_TEXTURE_INIT: return platformFlashP("TEXTURE_INIT");
    case STAGE_WIFI_INIT: return platformFlashP("WIFI_INIT");
    case STAGE_SPLASH_DRAW: return platformFlashP("SPLASH_DRAW");
    case STAGE_SPLASH_IDLE: return platformFlashP("SPLASH_IDLE");
    case STAGE_MENU_MAIN: return platformFlashP("MENU_MAIN");
    case STAGE_MENU_PLAY: return platformFlashP("MENU_PLAY");
    case STAGE_MENU_NEW_WORLD: return platformFlashP("MENU_NEW_WORLD");
    case STAGE_MENU_ENGINE: return platformFlashP("MENU_ENGINE");
    case STAGE_MENU_RENDER: return platformFlashP("MENU_RENDER");
    case STAGE_MENU_RENDER_DONE: return platformFlashP("MENU_RENDER_DONE");
    case STAGE_MENU_RENDER_SETTINGS: return platformFlashP("MENU_RENDER_SETTINGS");
    case STAGE_MENU_WIFI: return platformFlashP("MENU_WIFI");
    case STAGE_GAMEPLAY: return platformFlashP("GAMEPLAY");
    case STAGE_GAME_RENDER: return platformFlashP("GAME_RENDER");
    case STAGE_WIFI_DISCONNECT: return platformFlashP("WIFI_DISCONNECT");
    case STAGE_WIFI_SLEEP_MODE: return platformFlashP("WIFI_SLEEP_MODE");
    case STAGE_WIFI_PERSISTENCE: return platformFlashP("WIFI_PERSISTENCE");
    case STAGE_WIFI_MODE: return platformFlashP("WIFI_MODE");
    case STAGE_WIFI_SOFTAP: return platformFlashP("WIFI_SOFTAP");
    case STAGE_WIFI_AP_IP: return platformFlashP("WIFI_AP_IP");
    case STAGE_WIFI_STA_BEGIN: return platformFlashP("WIFI_STA_BEGIN");
    case STAGE_WIFI_CONFIG_DONE: return platformFlashP("WIFI_CONFIG_DONE");
    case STAGE_WIFI_WS_AUTH: return platformFlashP("WIFI_WS_AUTH");
    case STAGE_WIFI_WS_EVENT: return platformFlashP("WIFI_WS_EVENT");
    case STAGE_WIFI_HTTP_HANDLER: return platformFlashP("WIFI_HTTP_HANDLER");
    case STAGE_WIFI_ROOT_ROUTE: return platformFlashP("WIFI_ROOT_ROUTE");
    case STAGE_WIFI_BENCH_ROUTE: return platformFlashP("WIFI_BENCH_ROUTE");
    case STAGE_WIFI_ADMIN_ROUTES: return platformFlashP("WIFI_ADMIN_ROUTES");
    case STAGE_WIFI_HTTP_BEGIN: return platformFlashP("WIFI_HTTP_BEGIN");
    case STAGE_LOOP_WS_CLEANUP: return platformFlashP("LOOP_WS_CLEANUP");
    case STAGE_LOOP_WIFI_POLL: return platformFlashP("LOOP_WIFI_POLL");
    case STAGE_LOOP_ADMIN_SERVICE: return platformFlashP("LOOP_ADMIN_SERVICE");
    case STAGE_LOOP_CAMERA_COMMAND: return platformFlashP("LOOP_CAMERA_COMMAND");
    case STAGE_LOOP_SPLASH_WAIT: return platformFlashP("LOOP_SPLASH_WAIT");
    case STAGE_LOOP_MENU_SERVICE: return platformFlashP("LOOP_MENU_SERVICE");
    case STAGE_LOOP_MENU_INPUT: return platformFlashP("LOOP_MENU_INPUT");
    case STAGE_WIFI_SERVER_READY: return platformFlashP("WIFI_SERVER_READY");
    case STAGE_LOOP_SPLASH_YIELD: return platformFlashP("LOOP_SPLASH_YIELD");
    case STAGE_LOOP_MENU_YIELD: return platformFlashP("LOOP_MENU_YIELD");
    case STAGE_LOOP_SPLASH_RESUMED: return platformFlashP("LOOP_SPLASH_RESUMED");
    case STAGE_SPLASH_SNAPSHOT_DONE: return platformFlashP("SPLASH_SNAPSHOT_DONE");
    case STAGE_APP_LOOP_RETURNED: return platformFlashP("APP_LOOP_RETURNED");
    case STAGE_LOOP_END_SCHEDULED: return platformFlashP("LOOP_END_SCHEDULED");
    case STAGE_LOOP_END_SCHEDULED_DONE: return platformFlashP("LOOP_END_SCHEDULED_DONE");
    case STAGE_LOOP_END_RECURRENT: return platformFlashP("LOOP_END_RECURRENT");
    case STAGE_LOOP_END_DONE: return platformFlashP("LOOP_END_DONE");
    case STAGE_ADMIN_MAILBOX_TAKE: return platformFlashP("ADMIN_MAILBOX_TAKE");
    case STAGE_ADMIN_MAILBOX_READY: return platformFlashP("ADMIN_MAILBOX_READY");
    case STAGE_ADMIN_COMMAND_BEGIN: return platformFlashP("ADMIN_COMMAND_BEGIN");
    case STAGE_ADMIN_CMD_START_WORLD: return platformFlashP("ADMIN_CMD_START_WORLD");
    case STAGE_ADMIN_CMD_SAVE_WORLD: return platformFlashP("ADMIN_CMD_SAVE_WORLD");
    case STAGE_ADMIN_CMD_STOP_WORLD: return platformFlashP("ADMIN_CMD_STOP_WORLD");
    case STAGE_ADMIN_CMD_ENGINE_CONFIG: return platformFlashP("ADMIN_CMD_ENGINE_CONFIG");
    case STAGE_ADMIN_CMD_WIFI_CONFIG: return platformFlashP("ADMIN_CMD_WIFI_CONFIG");
    case STAGE_ADMIN_CMD_TOGGLE_WORLD: return platformFlashP("ADMIN_CMD_TOGGLE_WORLD");
    case STAGE_ADMIN_COMMAND_DONE: return platformFlashP("ADMIN_COMMAND_DONE");
    case STAGE_ADMIN_STATUS_THROTTLE: return platformFlashP("ADMIN_STATUS_THROTTLE");
    case STAGE_ADMIN_STATUS_FORMAT: return platformFlashP("ADMIN_STATUS_FORMAT");
    case STAGE_ADMIN_STATUS_PUBLISH: return platformFlashP("ADMIN_STATUS_PUBLISH");
    case STAGE_ADMIN_STATUS_DONE: return platformFlashP("ADMIN_STATUS_DONE");
    case STAGE_LOOP_ADMIN_RETURNED: return platformFlashP("LOOP_ADMIN_RETURNED");
    case STAGE_MENU_RENDER_PREPARE: return platformFlashP("MENU_RENDER_PREPARE");
    case STAGE_MENU_RENDER_CLEAR: return platformFlashP("MENU_RENDER_CLEAR");
    case STAGE_MENU_RENDER_HEADER: return platformFlashP("MENU_RENDER_HEADER");
    case STAGE_MENU_RENDER_TITLE: return platformFlashP("MENU_RENDER_TITLE");
    case STAGE_MENU_RENDER_LOG: return platformFlashP("MENU_RENDER_LOG");
    case STAGE_MENU_RENDER_ITEMS: return platformFlashP("MENU_RENDER_ITEMS");
    case STAGE_MENU_RENDER_DESCRIPTION: return platformFlashP("MENU_RENDER_DESCRIPTION");
    case STAGE_MENU_RENDER_CONSOLE: return platformFlashP("MENU_RENDER_CONSOLE");
    case STAGE_MENU_RENDER_PAGE: return platformFlashP("MENU_RENDER_PAGE");
    case STAGE_LOOP_MENU_RESUMED: return platformFlashP("LOOP_MENU_RESUMED");
    case STAGE_GAME_RENDER_HDDA: return platformFlashP("GAME_RENDER_HDDA");
    case STAGE_GAME_RENDER_VERTICAL_SWEEP: return platformFlashP("GAME_RENDER_VERTICAL_SWEEP");
    case STAGE_GAME_RENDER_PLANE_SWEEP: return platformFlashP("GAME_RENDER_PLANE_SWEEP");
    case STAGE_GAME_RENDER_DONE: return platformFlashP("GAME_RENDER_DONE");
    case STAGE_LOOP_GAME_YIELD: return platformFlashP("LOOP_GAME_YIELD");
    case STAGE_LOOP_GAME_RESUMED: return platformFlashP("LOOP_GAME_RESUMED");
    case STAGE_STACK_PROBE_ADMIN_SERVICE: return platformFlashP("STACK_PROBE_ADMIN_SERVICE");
    case STAGE_STACK_PROBE_PLANE_RELEASE: return platformFlashP("STACK_PROBE_PLANE_RELEASE");
    case STAGE_STACK_PROBE_MENU_STATUS: return platformFlashP("STACK_PROBE_MENU_STATUS");
    case STAGE_STACK_PROBE_MENU_INPUT: return platformFlashP("STACK_PROBE_MENU_INPUT");
    case STAGE_STACK_PROBE_MENU_RENDER: return platformFlashP("STACK_PROBE_MENU_RENDER");
    case STAGE_STACK_PROBE_GAME_RENDER: return platformFlashP("STACK_PROBE_GAME_RENDER");
    case STAGE_STACK_PROBE_LOOP_END: return platformFlashP("STACK_PROBE_LOOP_END");
    case STAGE_STACK_PROBE_STOP_WORLD_SAVE: return platformFlashP("STACK_PROBE_STOP_WORLD_SAVE");
    case STAGE_STACK_PROBE_SAVE_DISCOVERY: return platformFlashP("STACK_PROBE_SAVE_DISCOVERY");
    case STAGE_STACK_PROBE_SAVE_MAP_BUILD: return platformFlashP("STACK_PROBE_SAVE_MAP_BUILD");
    case STAGE_STACK_PROBE_SAVE_COLUMN_FLUSH: return platformFlashP("STACK_PROBE_SAVE_COLUMN_FLUSH");
    case STAGE_STACK_PROBE_SAVE_POOL_RELEASE: return platformFlashP("STACK_PROBE_SAVE_POOL_RELEASE");
    case STAGE_STACK_PROBE_SAVE_MAP_REFRESH: return platformFlashP("STACK_PROBE_SAVE_MAP_REFRESH");
    case STAGE_STACK_PROBE_SAVE_META_ATOMIC: return platformFlashP("STACK_PROBE_SAVE_META_ATOMIC");
    case STAGE_STACK_PROBE_SAVE_DIRTY_COUNT: return platformFlashP("STACK_PROBE_SAVE_DIRTY_COUNT");
    case STAGE_STACK_PROBE_SAVE_COMPACT_WORLD: return platformFlashP("STACK_PROBE_SAVE_COMPACT_WORLD");
    case STAGE_STACK_PROBE_COMPACT_WORLD_COLLECT: return platformFlashP("STACK_PROBE_COMPACT_WORLD_COLLECT");
    case STAGE_STACK_PROBE_COMPACT_WORLD_SORT: return platformFlashP("STACK_PROBE_COMPACT_WORLD_SORT");
    case STAGE_STACK_PROBE_COMPACT_ONE_REGION: return platformFlashP("STACK_PROBE_COMPACT_ONE_REGION");
    case STAGE_STACK_PROBE_REGION_COMPACT_SCAN: return platformFlashP("STACK_PROBE_REGION_COMPACT_SCAN");
    case STAGE_STACK_PROBE_REGION_COMPACT_WRITE: return platformFlashP("STACK_PROBE_REGION_COMPACT_WRITE");
    case STAGE_STACK_PROBE_REGION_COMPACT_FINISH: return platformFlashP("STACK_PROBE_REGION_COMPACT_FINISH");
    case STAGE_STACK_PROBE_REGION_COMPACT_VERIFY: return platformFlashP("STACK_PROBE_REGION_COMPACT_VERIFY");
    case STAGE_STACK_PROBE_REGION_COMPACT_COMMIT: return platformFlashP("STACK_PROBE_REGION_COMPACT_COMMIT");
    case STAGE_STACK_PROBE_COMPACT_WORLD_COUNT: return platformFlashP("STACK_PROBE_COMPACT_WORLD_COUNT");
    case STAGE_STACK_PROBE_COMPACT_PROGRESS: return platformFlashP("STACK_PROBE_COMPACT_PROGRESS");
    default: return platformFlashP("UNKNOWN");
  }
}

static const char* stageName(uint32_t stage) {
  static char buf[40]; // single caller per printf; one buffer per table
  platformFlashCopy(buf, sizeof(buf), stageNameP(stage));
  return buf;
}

static const char* storageOperationNameP(uint32_t operation) {
  switch (operation) {
    case STORAGE_OP_OPEN: return platformFlashP("OPEN");
    case STORAGE_OP_EXISTS: return platformFlashP("EXISTS");
    case STORAGE_OP_MKDIR: return platformFlashP("MKDIR");
    case STORAGE_OP_WRITE: return platformFlashP("WRITE");
    case STORAGE_OP_READ: return platformFlashP("READ");
    case STORAGE_OP_FLUSH: return platformFlashP("FLUSH");
    case STORAGE_OP_CLOSE: return platformFlashP("CLOSE");
    case STORAGE_OP_SIZE: return platformFlashP("SIZE");
    case STORAGE_OP_SEEK: return platformFlashP("SEEK");
    case STORAGE_OP_REMOVE: return platformFlashP("REMOVE");
    case STORAGE_OP_RENAME: return platformFlashP("RENAME");
    case STORAGE_OP_DIR_OPEN: return platformFlashP("DIR_OPEN");
    case STORAGE_OP_DIR_NEXT: return platformFlashP("DIR_NEXT");
    case STORAGE_OP_RMDIR: return platformFlashP("RMDIR");
    case STORAGE_OP_TRUNCATE: return platformFlashP("TRUNCATE");
    default: return platformFlashP("UNKNOWN");
  }
}

static const char* storageOperationName(uint32_t operation) {
  static char buf[16]; // single caller per printf; one buffer per table
  platformFlashCopy(buf, sizeof(buf), storageOperationNameP(operation));
  return buf;
}

static const char* storageContextNameP(uint32_t context) {
  switch (context) {
    case STORAGE_CTX_SAVE_PREPARE: return platformFlashP("SAVE_PREPARE");
    case STORAGE_CTX_META_PREPARE: return platformFlashP("META_PREPARE");
    case STORAGE_CTX_META_WRITE: return platformFlashP("META_WRITE");
    case STORAGE_CTX_META_FINISH: return platformFlashP("META_FINISH");
    case STORAGE_CTX_META_VERIFY: return platformFlashP("META_VERIFY");
    case STORAGE_CTX_META_COMMIT: return platformFlashP("META_COMMIT");
    case STORAGE_CTX_REGION_APPEND_SCAN: return platformFlashP("REGION_APPEND_SCAN");
    case STORAGE_CTX_REGION_APPEND_WRITE: return platformFlashP("REGION_APPEND_WRITE");
    case STORAGE_CTX_REGION_APPEND_FINISH: return platformFlashP("REGION_APPEND_FINISH");
    case STORAGE_CTX_REGION_COMPACT_SCAN: return platformFlashP("REGION_COMPACT_SCAN");
    case STORAGE_CTX_REGION_COMPACT_WRITE: return platformFlashP("REGION_COMPACT_WRITE");
    case STORAGE_CTX_REGION_COMPACT_FINISH: return platformFlashP("REGION_COMPACT_FINISH");
    case STORAGE_CTX_REGION_COMPACT_VERIFY: return platformFlashP("REGION_COMPACT_VERIFY");
    case STORAGE_CTX_REGION_COMPACT_COMMIT: return platformFlashP("REGION_COMPACT_COMMIT");
    case STORAGE_CTX_SAVE_DISCOVERY: return platformFlashP("SAVE_DISCOVERY");
    case STORAGE_CTX_REGION_COMPACT_PROGRESS_MAP: return platformFlashP("REGION_COMPACT_PROGRESS_MAP");
    case STORAGE_CTX_REGION_APPEND_REPAIR: return platformFlashP("REGION_APPEND_REPAIR");
    default: return platformFlashP("NONE");
  }
}

#pragma GCC pop_options

static const char* storageContextName(uint32_t context) {
  static char buf[32]; // single caller per printf; one buffer per table
  platformFlashCopy(buf, sizeof(buf), storageContextNameP(context));
  return buf;
}

static uint32_t storagePathHash(const char* path) {
  if (!path) return 0;
  uint32_t h = 2166136261UL;
  while (*path) { h ^= (uint8_t)*path++; h *= 16777619UL; }
  return h;
}

static void setStorageContext(uint32_t context) { storage_context = context; }
static uint32_t getStorageContext() { return storage_context; }

static void writeStorageOperationRecord() {
  active_storage_record.checksum = checksumWords(
      reinterpret_cast<const uint32_t*>(&active_storage_record),
      (sizeof(active_storage_record) / sizeof(uint32_t)) - 1);
  ESP.rtcUserMemoryWrite(RTC_STORAGE_OFFSET,
                         reinterpret_cast<uint32_t*>(&active_storage_record),
                         sizeof(active_storage_record));
}

static uint32_t beginStorageOperation(uint32_t operation, uint32_t requested,
                                      const char* path, const char* auxPath = nullptr) {
  StorageOperationRecord record = {};
  record.magic = STORAGE_MAGIC;
  record.bootId = boot_id;
  record.sequence = ++storage_sequence;
  record.operation = operation;
  record.context = storage_context;
  record.phase = STORAGE_PHASE_BEGIN;
  record.requested = requested;
  record.result = STORAGE_RESULT_UNKNOWN;
  record.startMillis = millis();
  record.elapsedMicros = 0;
  record.pathHash = storagePathHash(path);
  record.auxPathHash = storagePathHash(auxPath);
  if (path) {
    size_t i = 0;
    for (; i + 1 < sizeof(record.path) && path[i]; ++i) record.path[i] = path[i];
    record.path[i] = 0;
  }
  active_storage_record = record;
  writeStorageOperationRecord();
  return micros(); // Exclude the RTC begin-record write from the measured API duration.
}

static void endStorageOperation(uint32_t startedMicros, uint32_t result) {
  if (!active_storage_record.magic || active_storage_record.phase != STORAGE_PHASE_BEGIN) return;
  active_storage_record.phase = STORAGE_PHASE_DONE;
  active_storage_record.result = result;
  active_storage_record.elapsedMicros = (uint32_t)(micros() - startedMicros);
  writeStorageOperationRecord();
}

static bool readStorageOperationRecord(StorageOperationRecord& out) {
  if (!ESP.rtcUserMemoryRead(RTC_STORAGE_OFFSET,
                             reinterpret_cast<uint32_t*>(&out), sizeof(out))) return false;
  return out.magic == STORAGE_MAGIC &&
         out.phase >= STORAGE_PHASE_BEGIN && out.phase <= STORAGE_PHASE_DONE &&
         out.checksum == checksumWords(reinterpret_cast<const uint32_t*>(&out),
                                       (sizeof(out) / sizeof(uint32_t)) - 1);
}

static bool readBreadcrumb(Breadcrumb& out) {
  if (!ESP.rtcUserMemoryRead(RTC_STAGE_OFFSET,
                             reinterpret_cast<uint32_t*>(&out), sizeof(out)))
    return false;
  return out.magic == BREADCRUMB_MAGIC &&
         out.checksum == checksumWords(reinterpret_cast<const uint32_t*>(&out), 3);
}

static bool readCrashRecord(CrashRecord& out) {
  if (!ESP.rtcUserMemoryRead(RTC_CRASH_OFFSET,
                             reinterpret_cast<uint32_t*>(&out), sizeof(out)))
    return false;
  return out.magic == CRASH_MAGIC &&
         out.version == CRASH_VERSION &&
         out.stackCount <= STACK_WORDS &&
         out.checksum == checksumWords(reinterpret_cast<const uint32_t*>(&out),
                                        (sizeof(out) / sizeof(uint32_t)) - 1);
}

static bool readHeapSnapshotAt(uint32_t offset, HeapSnapshot& out) {
  if (!ESP.rtcUserMemoryRead(offset,
                             reinterpret_cast<uint32_t*>(&out), sizeof(out)))
    return false;
  return out.magic == HEAP_MAGIC &&
         out.checksum == checksumWords(reinterpret_cast<const uint32_t*>(&out), 7);
}

static bool readHeapSnapshot(HeapSnapshot& out) {
  return readHeapSnapshotAt(RTC_HEAP_OFFSET, out);
}

static bool readAdminPreHeapSnapshot(HeapSnapshot& out) {
  return readHeapSnapshotAt(RTC_ADMIN_PRE_HEAP_OFFSET, out);
}

static bool readAdminPostHeapSnapshot(HeapSnapshot& out) {
  return readHeapSnapshotAt(RTC_ADMIN_POST_HEAP_OFFSET, out);
}

static bool readContStackSnapshot(ContStackSnapshot& out) {
  if (!ESP.rtcUserMemoryRead(RTC_CONT_STACK_OFFSET,
                             reinterpret_cast<uint32_t*>(&out), sizeof(out))) return false;
  return out.magic == CONT_STACK_MAGIC &&
         out.checksum == checksumWords(reinterpret_cast<const uint32_t*>(&out), 7);
}

static int contStackProbeIndex(uint32_t stage) {
  return stage >= STAGE_STACK_PROBE_ADMIN_SERVICE &&
         stage <= STAGE_STACK_PROBE_COMPACT_PROGRESS
      ? (int)(stage - STAGE_STACK_PROBE_ADMIN_SERVICE) : -1;
}

// A probe is bracketed at its call site: capture the old watermark, repaint
// from the current continuation SP, capture the new baseline, run one routine,
// then sample again immediately after it returns. The difference between
// baseline and after is the additional depth reached by that routine (subject
// to the core's 64-byte repaint safety margin).
static void recordContStackProbe(uint32_t stage, uint32_t priorFreeBytes,
                                 uint32_t baselineFreeBytes, uint32_t afterFreeBytes) {
  static uint32_t bestAfterByStage[26];
  static bool stageBaselinesInitialized = false;
  static uint32_t lowestRecordedAfterBytes = 0xFFFFFFFFUL;
  if (!stageBaselinesInitialized) {
    for (unsigned i = 0; i < 26; ++i) bestAfterByStage[i] = 0xFFFFFFFFUL;
    stageBaselinesInitialized = true;
  }

  const int index = contStackProbeIndex(stage);
  const bool stageImproved = index >= 0 && afterFreeBytes < bestAfterByStage[index];
  if (stageImproved) bestAfterByStage[index] = afterFreeBytes;

  // Persist the deepest completed probe before doing any formatted serial I/O.
  if (afterFreeBytes < lowestRecordedAfterBytes) {
    ContStackSnapshot& snapshot = contStackProbeScratch;
    snapshot.magic = CONT_STACK_MAGIC;
    snapshot.bootId = boot_id;
    snapshot.stage = stage;
    snapshot.priorFreeBytes = priorFreeBytes;
    snapshot.baselineFreeBytes = baselineFreeBytes;
    snapshot.afterFreeBytes = afterFreeBytes;
    snapshot.sampleMillis = millis();
    snapshot.checksum = checksumWords(reinterpret_cast<const uint32_t*>(&snapshot), 7);
    if (ESP.rtcUserMemoryWrite(RTC_CONT_STACK_OFFSET,
                               reinterpret_cast<uint32_t*>(&snapshot), sizeof(snapshot))) {
      lowestRecordedAfterBytes = afterFreeBytes;
    }
  }

  // Avoid formatted printing at an already dangerous stack watermark. The
  // previous-boot RTC report still preserves the numerical result.
  if (stageImproved && afterFreeBytes >= 512U) {
    const uint32_t additionalBytes = baselineFreeBytes > afterFreeBytes
        ? baselineFreeBytes - afterFreeBytes : 0U;
    platformSerialPrintf("[STACK-PROBE] %s prior=%lu B baseline=%lu B after=%lu B peak_extra=%lu B\n",
                  stageName(stage),
                  (unsigned long)priorFreeBytes,
                  (unsigned long)baselineFreeBytes,
                  (unsigned long)afterFreeBytes,
                  (unsigned long)additionalBytes);
  }
}

// Capture a persistent heap sample near the splash yield boundary. Separate
// one-second limits for the before/after sides preserve the final boundary
// reached without writing RTC memory on every fast loop iteration.
static void recordSplashHeapSnapshot(uint32_t stage) {
  static uint32_t lastYieldSampleMs = 0;
  static uint32_t lastResumedSampleMs = 0;
  uint32_t* lastSampleMs = nullptr;
  if (stage == STAGE_LOOP_SPLASH_YIELD) lastSampleMs = &lastYieldSampleMs;
  else if (stage == STAGE_LOOP_SPLASH_RESUMED) lastSampleMs = &lastResumedSampleMs;
  else return;

  const uint32_t now = millis();
  if ((uint32_t)(now - *lastSampleMs) < 1000U) return;
  *lastSampleMs = now;

  HeapSnapshot snapshot;
  snapshot.magic = HEAP_MAGIC;
  snapshot.bootId = boot_id;
  snapshot.stage = stage;
  snapshot.sampleMillis = now;
  snapshot.freeHeap = ESP.getFreeHeap();
  snapshot.maxFreeBlock = ESP.getMaxFreeBlockSize();
  if (snapshot.freeHeap) {
    const uint32_t largestRatio = (uint32_t)(
        ((uint64_t)snapshot.maxFreeBlock * 100ULL) / snapshot.freeHeap);
    snapshot.fragmentationPercent = largestRatio >= 100U ? 0U : 100U - largestRatio;
  } else {
    snapshot.fragmentationPercent = 0;
  }
  snapshot.checksum = checksumWords(reinterpret_cast<const uint32_t*>(&snapshot), 7);
  ESP.rtcUserMemoryWrite(RTC_HEAP_OFFSET,
                         reinterpret_cast<uint32_t*>(&snapshot), sizeof(snapshot));
}

// Keep separate, throttled heap samples immediately before and after the
// admin service. The two RTC slots let the next boot compare the last
// completed service with the most recent entry that may have reset mid-call.
static void recordAdminHeapSnapshot(uint32_t stage, bool beforeService) {
  static uint32_t lastBeforeSampleMs = 0;
  static uint32_t lastAfterSampleMs = 0;
  uint32_t* lastSampleMs = beforeService ? &lastBeforeSampleMs : &lastAfterSampleMs;
  const uint32_t now = millis();
  if ((uint32_t)(now - *lastSampleMs) < 1000U) return;
  *lastSampleMs = now;

  HeapSnapshot snapshot;
  snapshot.magic = HEAP_MAGIC;
  snapshot.bootId = boot_id;
  snapshot.stage = stage;
  snapshot.sampleMillis = now;
  snapshot.freeHeap = ESP.getFreeHeap();
  snapshot.maxFreeBlock = ESP.getMaxFreeBlockSize();
  if (snapshot.freeHeap) {
    const uint32_t largestRatio = (uint32_t)(
        ((uint64_t)snapshot.maxFreeBlock * 100ULL) / snapshot.freeHeap);
    snapshot.fragmentationPercent = largestRatio >= 100U ? 0U : 100U - largestRatio;
  } else {
    snapshot.fragmentationPercent = 0;
  }
  snapshot.checksum = checksumWords(reinterpret_cast<const uint32_t*>(&snapshot), 7);
  const uint32_t offset = beforeService ? RTC_ADMIN_PRE_HEAP_OFFSET
                                        : RTC_ADMIN_POST_HEAP_OFFSET;
  ESP.rtcUserMemoryWrite(offset, reinterpret_cast<uint32_t*>(&snapshot), sizeof(snapshot));
}

static void storeStage(uint32_t stage, bool emitLog) {
  if (stage == current_stage) return;
  current_stage = stage;

  Breadcrumb crumb;
  crumb.magic = BREADCRUMB_MAGIC;
  crumb.bootId = boot_id;
  crumb.stage = stage;
  crumb.checksum = checksumWords(reinterpret_cast<const uint32_t*>(&crumb), 3);

  const bool stored = ESP.rtcUserMemoryWrite(
      RTC_STAGE_OFFSET, reinterpret_cast<uint32_t*>(&crumb), sizeof(crumb));
  if (emitLog && (stage != last_logged_stage || !stored)) {
    last_logged_stage = stage;
    platformSerialPrintf("[TRACE] Stage: %s%s\n", stageName(stage), stored ? "" : " (RTC write failed)");
  }
}

// Quiet checkpoints are used around frequently repeated loop services. They
// still update the RTC breadcrumb but do not flood the serial log.
static void setStage(uint32_t stage) { storeStage(stage, true); }
static void setStageQuiet(uint32_t stage) { storeStage(stage, false); }
static uint32_t getCurrentStage() { return current_stage; }

static uint32_t stageForAppState(uint8_t state) {
  // Numeric values mirror AppState in device_session.h. Keeping this mapping
  // numeric allows the diagnostics header to be included by device_platform.h
  // before the application-state enum is declared.
  switch (state) {
    case 0: return STAGE_SPLASH_IDLE;
    case 1: return STAGE_MENU_MAIN;
    case 2: return STAGE_MENU_PLAY;
    case 3: return STAGE_MENU_NEW_WORLD;
    case 4: return STAGE_MENU_ENGINE;
    case 5: return STAGE_MENU_RENDER_SETTINGS;
    case 6: return STAGE_MENU_WIFI;
    case 7: return STAGE_GAMEPLAY;
    // 8..21: the log, display, Wi-Fi mode, Others, Experimental, confirm, OLED special, (V63gf) convert-logs and
    // (V63ia) Grey Settings pages; 22 (V64i) Engine > Chunk Loading
    // (V63dw: 11..18 were missing and traced as "UNKNOWN"; device_session.h asserts the last value).
    case 8: case 9: case 10: case 11: case 12: case 13: case 14: case 15: case 16: case 17: case 18: case 19: case 20: case 21:
      return STAGE_MENU_MAIN;
    case 22: return STAGE_MENU_ENGINE;
    default: return STAGE_UNKNOWN;
  }
}

static void trackAppState(uint8_t state) {
  static uint8_t previousState = 0xFF;
  if (state == previousState) return;
  previousState = state;
  setStage(stageForAppState(state));
}

static void beginBoot() {
  const String resetReason = ESP.getResetReason();
  const String resetInfo = ESP.getResetInfo();
  platformSerialPrintf("[BOOT] Minespclone " MINESPCLONE_VERSION " (built " __DATE__ " " __TIME__ ") | Reset reason: %s\n", resetReason.c_str());
  platformSerialPrintf("[BOOT] Reset info: %s\n", resetInfo.c_str());
  platformSerialPrintf("[BOOT] CPU %lu MHz, flash %lu MHz\n", (unsigned long)ESP.getCpuFreqMHz(),
                       (unsigned long)(ESP.getFlashChipSpeed() / 1000000UL));

  Breadcrumb previous;
  const bool havePrevious = readBreadcrumb(previous);
  if (havePrevious) {
    platformSerialPrintf("[CRASH] Previous boot %lu stopped during %s (%lu)\n",
                  (unsigned long)previous.bootId,
                  stageName(previous.stage),
                  (unsigned long)previous.stage);
  } else {
    Serial.println(F("[CRASH] No valid previous RTC stage marker"));
  }

  CrashRecord crash;
  if (havePrevious && readCrashRecord(crash) && crash.bootId == previous.bootId) {
    platformSerialPrintf("[CRASH] Postmortem: reason=%lu cause=%lu EPC1=%08lx EXCVADDR=%08lx\n",
                  (unsigned long)crash.reason,
                  (unsigned long)crash.exccause,
                  (unsigned long)crash.epc1,
                  (unsigned long)crash.excvaddr);
    platformSerialPrintf("[CRASH] Stage=%s stack=%08lx..%08lx words=%lu\n",
                  stageName(crash.stage),
                  (unsigned long)crash.stackStart,
                  (unsigned long)crash.stackEnd,
                  (unsigned long)crash.stackCount);
    for (uint32_t i = 0; i < crash.stackCount && i < STACK_WORDS; i += 4) {
      platformSerialPrintf("[CRASH] %08lx: %08lx %08lx %08lx %08lx\n",
                    (unsigned long)(crash.stackStart + i * 4),
                    (unsigned long)crash.stackWords[i],
                    (unsigned long)(i + 1 < crash.stackCount ? crash.stackWords[i + 1] : 0),
                    (unsigned long)(i + 2 < crash.stackCount ? crash.stackWords[i + 2] : 0),
                    (unsigned long)(i + 3 < crash.stackCount ? crash.stackWords[i + 3] : 0));
    }
  } else {
    Serial.println(F("[CRASH] No matching software postmortem snapshot; use reset reason + last stage"));
  }

  HeapSnapshot heap;
  if (havePrevious && readHeapSnapshot(heap) && heap.bootId == previous.bootId) {
    platformSerialPrintf("[MEM] Last sample: %s at %lu ms | free=%lu B | max block=%lu B | fragmentation=%lu%%\n",
                  stageName(heap.stage),
                  (unsigned long)heap.sampleMillis,
                  (unsigned long)heap.freeHeap,
                  (unsigned long)heap.maxFreeBlock,
                  (unsigned long)heap.fragmentationPercent);
  } else {
    Serial.println(F("[MEM] No matching heap snapshot from previous boot"));
  }

  ContStackSnapshot contStack;
  if (havePrevious && readContStackSnapshot(contStack) && contStack.bootId == previous.bootId) {
    const uint32_t additionalBytes = contStack.baselineFreeBytes > contStack.afterFreeBytes
        ? contStack.baselineFreeBytes - contStack.afterFreeBytes : 0U;
    platformSerialPrintf("[STACK-PROBE] Deepest isolated call: %s | prior=%lu B baseline=%lu B after=%lu B | peak_extra=%lu B | t=%lu ms\n",
                  stageName(contStack.stage),
                  (unsigned long)contStack.priorFreeBytes,
                  (unsigned long)contStack.baselineFreeBytes,
                  (unsigned long)contStack.afterFreeBytes,
                  (unsigned long)additionalBytes,
                  (unsigned long)contStack.sampleMillis);
  } else {
    Serial.println(F("[STACK-PROBE] No matching isolated probe from previous boot"));
  }

  HeapSnapshot adminPre, adminPost;
  if (havePrevious && readAdminPreHeapSnapshot(adminPre) && adminPre.bootId == previous.bootId) {
    platformSerialPrintf("[MEM-ADMIN] Before: %s at %lu ms | free=%lu B | max block=%lu B | fragmentation=%lu%%\n",
                  stageName(adminPre.stage), (unsigned long)adminPre.sampleMillis,
                  (unsigned long)adminPre.freeHeap, (unsigned long)adminPre.maxFreeBlock,
                  (unsigned long)adminPre.fragmentationPercent);
  } else {
    Serial.println(F("[MEM-ADMIN] No matching pre-service sample"));
  }
  if (havePrevious && readAdminPostHeapSnapshot(adminPost) && adminPost.bootId == previous.bootId) {
    platformSerialPrintf("[MEM-ADMIN] After: %s at %lu ms | free=%lu B | max block=%lu B | fragmentation=%lu%%\n",
                  stageName(adminPost.stage), (unsigned long)adminPost.sampleMillis,
                  (unsigned long)adminPost.freeHeap, (unsigned long)adminPost.maxFreeBlock,
                  (unsigned long)adminPost.fragmentationPercent);
  } else {
    Serial.println(F("[MEM-ADMIN] No matching post-service sample"));
  }

  StorageOperationRecord storage;
  if (havePrevious && readStorageOperationRecord(storage) && storage.bootId == previous.bootId) {
    const char* phase = storage.phase == STORAGE_PHASE_BEGIN ? "IN-FLIGHT" : "COMPLETED";
    char resultText[16];
    if (storage.result == STORAGE_RESULT_UNKNOWN) textCopy(resultText, sizeof resultText, "unknown");
    else if (storage.result == STORAGE_RESULT_ERROR) textCopy(resultText, sizeof resultText, "error(-1)");
    else platformSnprintf(resultText, sizeof(resultText), "%lu", (unsigned long)storage.result);
    platformSerialPrintf("[STORAGE] Last op: %s | context=%s | op=%s | requested=%lu | result=%s | elapsed=%lu us | t=%lu ms | path=%s | hash=%08lx\n",
                  phase, storageContextName(storage.context), storageOperationName(storage.operation),
                  (unsigned long)storage.requested, resultText,
                  (unsigned long)storage.elapsedMicros, (unsigned long)storage.startMillis,
                  storage.path, (unsigned long)storage.pathHash);
    if (storage.auxPathHash) {
      platformSerialPrintf("[STORAGE] Secondary path hash=%08lx\n", (unsigned long)storage.auxPathHash);
    }
  } else {
    Serial.println(F("[STORAGE] No matching storage-operation record"));
  }

  boot_id = havePrevious ? previous.bootId + 1U : 1U;
  if (!boot_id) boot_id = 1U;
  current_stage = STAGE_UNKNOWN;
  setStage(STAGE_BOOT);
}

} // namespace MinespcloneDiag

// Strong override of the ESP8266 Arduino Core's weak crash hook.
// The core has already emitted its normal stack dump before calling this.
extern "C" void custom_crash_callback(struct rst_info* info,
                                       uint32_t stack,
                                       uint32_t stack_end) {
  using namespace MinespcloneDiag;

  CrashRecord record;
  record.magic = CRASH_MAGIC;
  record.version = CRASH_VERSION;
  record.bootId = boot_id;
  record.reason = info ? info->reason : 0xFFFFFFFFUL;
  record.exccause = info ? info->exccause : 0;
  record.epc1 = info ? info->epc1 : 0;
  record.epc2 = info ? info->epc2 : 0;
  record.epc3 = info ? info->epc3 : 0;
  record.excvaddr = info ? info->excvaddr : 0;
  record.depc = info ? info->depc : 0;
  record.stackStart = stack;
  record.stackEnd = stack_end;
  record.stage = current_stage;
  record.stackCount = 0;

  for (unsigned i = 0; i < STACK_WORDS; ++i) record.stackWords[i] = 0;

  // Only dereference stack addresses inside ESP8266 DRAM and with a sane span.
  // This snapshot is supplementary; the Arduino core prints the full stack.
  if ((stack & 3U) == 0 &&
      stack >= 0x3FFE8000UL &&
      stack < 0x40000000UL &&
      stack_end > stack &&
      stack_end <= 0x40000000UL) {
    uint32_t available = (stack_end - stack) / sizeof(uint32_t);
    if (available > STACK_WORDS) available = STACK_WORDS;
    const volatile uint32_t* source = reinterpret_cast<const volatile uint32_t*>(stack);
    for (uint32_t i = 0; i < available; ++i) {
      record.stackWords[i] = source[i];
    }
    record.stackCount = available;
  }

  record.checksum = checksumWords(reinterpret_cast<const uint32_t*>(&record),
                                  (sizeof(record) / sizeof(uint32_t)) - 1);
  ESP.rtcUserMemoryWrite(RTC_CRASH_OFFSET,
                         reinterpret_cast<uint32_t*>(&record), sizeof(record));
}

#else

namespace MinespcloneDiag {
enum Stage : uint32_t {
  STAGE_UNKNOWN = 0, STAGE_BOOT = 1, STAGE_FILESYSTEM = 2, STAGE_DISPLAY_INIT = 3,
  STAGE_TEXTURE_INIT = 4, STAGE_WIFI_INIT = 5, STAGE_SPLASH_DRAW = 6,
  STAGE_SPLASH_IDLE = 7, STAGE_MENU_MAIN = 8, STAGE_MENU_PLAY = 9,
  STAGE_MENU_NEW_WORLD = 10, STAGE_MENU_ENGINE = 11, STAGE_MENU_RENDER = 12,
  STAGE_MENU_RENDER_DONE = 13, STAGE_MENU_RENDER_SETTINGS = 14,
  STAGE_MENU_WIFI = 15, STAGE_GAMEPLAY = 16, STAGE_GAME_RENDER = 17,
  STAGE_WIFI_DISCONNECT = 18, STAGE_WIFI_SLEEP_MODE = 19, STAGE_WIFI_PERSISTENCE = 20,
  STAGE_WIFI_MODE = 21, STAGE_WIFI_SOFTAP = 22, STAGE_WIFI_AP_IP = 23,
  STAGE_WIFI_STA_BEGIN = 24, STAGE_WIFI_CONFIG_DONE = 25, STAGE_WIFI_WS_AUTH = 26,
  STAGE_WIFI_WS_EVENT = 27, STAGE_WIFI_HTTP_HANDLER = 28, STAGE_WIFI_ROOT_ROUTE = 29,
  STAGE_WIFI_BENCH_ROUTE = 30, STAGE_WIFI_ADMIN_ROUTES = 31, STAGE_WIFI_HTTP_BEGIN = 32,
  STAGE_LOOP_WS_CLEANUP = 33, STAGE_LOOP_WIFI_POLL = 34, STAGE_LOOP_ADMIN_SERVICE = 35,
  STAGE_LOOP_CAMERA_COMMAND = 36, STAGE_LOOP_SPLASH_WAIT = 37,
  STAGE_LOOP_MENU_SERVICE = 38, STAGE_LOOP_MENU_INPUT = 39,
  STAGE_WIFI_SERVER_READY = 40, STAGE_LOOP_SPLASH_YIELD = 41,
  STAGE_LOOP_MENU_YIELD = 42, STAGE_LOOP_SPLASH_RESUMED = 43,
  STAGE_SPLASH_SNAPSHOT_DONE = 44, STAGE_APP_LOOP_RETURNED = 45,
  STAGE_LOOP_END_SCHEDULED = 46, STAGE_LOOP_END_SCHEDULED_DONE = 47,
  STAGE_LOOP_END_RECURRENT = 48, STAGE_LOOP_END_DONE = 49,
  STAGE_ADMIN_MAILBOX_TAKE = 50, STAGE_ADMIN_MAILBOX_READY = 51,
  STAGE_ADMIN_COMMAND_BEGIN = 52, STAGE_ADMIN_CMD_START_WORLD = 53,
  STAGE_ADMIN_CMD_SAVE_WORLD = 54, STAGE_ADMIN_CMD_STOP_WORLD = 55,
  STAGE_ADMIN_CMD_ENGINE_CONFIG = 56, STAGE_ADMIN_CMD_WIFI_CONFIG = 57,
  STAGE_ADMIN_CMD_TOGGLE_WORLD = 58, STAGE_ADMIN_COMMAND_DONE = 59,
  STAGE_ADMIN_STATUS_THROTTLE = 60, STAGE_ADMIN_STATUS_FORMAT = 61,
  STAGE_ADMIN_STATUS_PUBLISH = 62, STAGE_ADMIN_STATUS_DONE = 63,
  STAGE_LOOP_ADMIN_RETURNED = 64,
  STAGE_MENU_RENDER_PREPARE = 65, STAGE_MENU_RENDER_CLEAR = 66,
  STAGE_MENU_RENDER_HEADER = 67, STAGE_MENU_RENDER_TITLE = 68,
  STAGE_MENU_RENDER_LOG = 69, STAGE_MENU_RENDER_ITEMS = 70,
  STAGE_MENU_RENDER_DESCRIPTION = 71, STAGE_MENU_RENDER_CONSOLE = 72,
  STAGE_MENU_RENDER_PAGE = 73, STAGE_LOOP_MENU_RESUMED = 74,
  STAGE_GAME_RENDER_HDDA = 75, STAGE_GAME_RENDER_VERTICAL_SWEEP = 76,
  STAGE_GAME_RENDER_PLANE_SWEEP = 77, STAGE_GAME_RENDER_DONE = 78,
  STAGE_LOOP_GAME_YIELD = 79, STAGE_LOOP_GAME_RESUMED = 80,
  STAGE_STACK_PROBE_ADMIN_SERVICE = 81, STAGE_STACK_PROBE_PLANE_RELEASE = 82,
  STAGE_STACK_PROBE_MENU_STATUS = 83, STAGE_STACK_PROBE_MENU_INPUT = 84,
  STAGE_STACK_PROBE_MENU_RENDER = 85, STAGE_STACK_PROBE_GAME_RENDER = 86,
  STAGE_STACK_PROBE_LOOP_END = 87,
  STAGE_STACK_PROBE_STOP_WORLD_SAVE = 88,
  STAGE_STACK_PROBE_SAVE_DISCOVERY = 89,
  STAGE_STACK_PROBE_SAVE_MAP_BUILD = 90,
  STAGE_STACK_PROBE_SAVE_COLUMN_FLUSH = 91,
  STAGE_STACK_PROBE_SAVE_POOL_RELEASE = 92,
  STAGE_STACK_PROBE_SAVE_MAP_REFRESH = 93,
  STAGE_STACK_PROBE_SAVE_META_ATOMIC = 94,
  STAGE_STACK_PROBE_SAVE_DIRTY_COUNT = 95,
  STAGE_STACK_PROBE_SAVE_COMPACT_WORLD = 96,
  STAGE_STACK_PROBE_COMPACT_WORLD_COLLECT = 97,
  STAGE_STACK_PROBE_COMPACT_WORLD_SORT = 98,
  STAGE_STACK_PROBE_COMPACT_ONE_REGION = 99,
  STAGE_STACK_PROBE_REGION_COMPACT_SCAN = 100,
  STAGE_STACK_PROBE_REGION_COMPACT_WRITE = 101,
  STAGE_STACK_PROBE_REGION_COMPACT_FINISH = 102,
  STAGE_STACK_PROBE_REGION_COMPACT_VERIFY = 103,
  STAGE_STACK_PROBE_REGION_COMPACT_COMMIT = 104,
  STAGE_STACK_PROBE_COMPACT_WORLD_COUNT = 105,
  STAGE_STACK_PROBE_COMPACT_PROGRESS = 106
};
enum StorageOperation : uint32_t {
  STORAGE_OP_NONE = 0, STORAGE_OP_OPEN = 1, STORAGE_OP_EXISTS = 2,
  STORAGE_OP_MKDIR = 3, STORAGE_OP_WRITE = 4, STORAGE_OP_READ = 5,
  STORAGE_OP_FLUSH = 6, STORAGE_OP_CLOSE = 7, STORAGE_OP_SIZE = 8,
  STORAGE_OP_SEEK = 9, STORAGE_OP_REMOVE = 10, STORAGE_OP_RENAME = 11,
  STORAGE_OP_DIR_OPEN = 12, STORAGE_OP_DIR_NEXT = 13, STORAGE_OP_RMDIR = 14,
  STORAGE_OP_TRUNCATE = 15
};
enum StorageContext : uint32_t {
  STORAGE_CTX_NONE = 0, STORAGE_CTX_SAVE_PREPARE = 1, STORAGE_CTX_META_PREPARE = 2,
  STORAGE_CTX_META_WRITE = 3, STORAGE_CTX_META_FINISH = 4, STORAGE_CTX_META_VERIFY = 5,
  STORAGE_CTX_META_COMMIT = 6, STORAGE_CTX_REGION_APPEND_SCAN = 7,
  STORAGE_CTX_REGION_APPEND_WRITE = 8, STORAGE_CTX_REGION_APPEND_FINISH = 9,
  STORAGE_CTX_REGION_COMPACT_SCAN = 10, STORAGE_CTX_REGION_COMPACT_WRITE = 11,
  STORAGE_CTX_REGION_COMPACT_FINISH = 12, STORAGE_CTX_REGION_COMPACT_VERIFY = 13,
  STORAGE_CTX_REGION_COMPACT_COMMIT = 14, STORAGE_CTX_SAVE_DISCOVERY = 15,
  STORAGE_CTX_REGION_COMPACT_PROGRESS_MAP = 16, STORAGE_CTX_REGION_APPEND_REPAIR = 17
};
static constexpr uint32_t STORAGE_RESULT_UNKNOWN = 0xFFFFFFFFUL;
static constexpr uint32_t STORAGE_RESULT_ERROR = 0xFFFFFFFEUL;
static inline void beginBoot() {}
static inline void setStorageContext(uint32_t) {}
static inline uint32_t getStorageContext() { return STORAGE_CTX_NONE; }
static inline uint32_t beginStorageOperation(uint32_t, uint32_t, const char*, const char* = nullptr) { return 0; }
static inline void endStorageOperation(uint32_t, uint32_t) {}
static inline void setStage(uint32_t) {}
static inline void setStageQuiet(uint32_t) {}
static inline uint32_t getCurrentStage() { return STAGE_UNKNOWN; }
static inline void recordSplashHeapSnapshot(uint32_t) {}
static inline void recordAdminHeapSnapshot(uint32_t, bool) {}
static inline void recordContStackProbe(uint32_t, uint32_t, uint32_t, uint32_t) {}
static inline void trackAppState(uint8_t) {}
static inline uint32_t stageForAppState(uint8_t) { return STAGE_UNKNOWN; }
}
#endif

// Call-site stack probe used by storage/save code. The scratch values have
// static storage so the instrumentation does not add automatic locals to the
// constrained ESP8266 continuation stack. RTC stage breadcrumb is written
// before the measured operation, so a fault before return still identifies it.
#if defined(ESP8266)
#define MINESPCLONE_STACK_PROBE(stage, ...) do { \
  static uint32_t minespcloneProbePrior = 0; \
  static uint32_t minespcloneProbeBaseline = 0; \
  static uint32_t minespcloneProbeAfter = 0; \
  MinespcloneDiag::ContStackProbeScope minespcloneProbeScope((stage)); \
  if (minespcloneProbeScope.measuresStack()) { \
    minespcloneProbePrior = ESP.getFreeContStack(); \
    ESP.resetFreeContStack(); \
    minespcloneProbeBaseline = ESP.getFreeContStack(); \
  } \
  __VA_ARGS__; \
  if (minespcloneProbeScope.measuresStack()) { \
    minespcloneProbeAfter = ESP.getFreeContStack(); \
    MinespcloneDiag::recordContStackProbe((stage), minespcloneProbePrior, \
        minespcloneProbeBaseline, minespcloneProbeAfter); \
  } \
  minespcloneProbeScope.complete(); \
} while (0)
#else
#define MINESPCLONE_STACK_PROBE(stage, ...) do { __VA_ARGS__; } while (0)
#endif
