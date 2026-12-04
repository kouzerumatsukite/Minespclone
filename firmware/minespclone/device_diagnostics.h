#pragma once

// ESP8266 crash forensics:
// - RTC breadcrumbs survive watchdog/software resets more reliably than RAM.
// - custom_crash_callback stores a compact postmortem snapshot without Serial,
//   heap allocation, Wi-Fi, display access, or yielding.
// - The Arduino core prints its normal exception / software-WDT stack dump.

#include <stdint.h>
#include <stddef.h>

#if defined(ESP8266)
#include <Arduino.h>
#include <user_interface.h>

namespace MinespcloneDiag {

static constexpr uint32_t RTC_CRASH_OFFSET = 32; // 128-byte byte offset; OTA-reserved first 128 bytes skipped.
static constexpr uint32_t RTC_STAGE_OFFSET = 64; // 256-byte byte offset.
static constexpr uint32_t RTC_HEAP_OFFSET = 68;  // 272-byte byte offset; follows the 16-byte stage record.
static constexpr uint32_t RTC_ADMIN_PRE_HEAP_OFFSET = 76;  // 304-byte byte offset.
static constexpr uint32_t RTC_ADMIN_POST_HEAP_OFFSET = 84; // 336-byte byte offset.
static constexpr uint32_t BREADCRUMB_MAGIC = 0x4D534243UL; // "MSBC"
static constexpr uint32_t CRASH_MAGIC = 0x4D534352UL;      // "MSCR"
static constexpr uint32_t CRASH_VERSION = 1;
static constexpr uint32_t HEAP_MAGIC = 0x4D534850UL; // "MSHP"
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
  STAGE_LOOP_ADMIN_RETURNED = 64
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

static_assert(sizeof(HeapSnapshot) == 32, "RTC heap snapshot layout changed");
static_assert(sizeof(Breadcrumb) == 16, "RTC breadcrumb must be 4-byte packed");
static_assert(sizeof(CrashRecord) == 124, "RTC crash record layout changed");

static uint32_t boot_id = 0;
static uint32_t current_stage = STAGE_UNKNOWN;

static uint32_t checksumWords(const uint32_t* words, size_t count) {
  uint32_t h = 2166136261UL;
  for (size_t i = 0; i < count; ++i) {
    h ^= words[i];
    h *= 16777619UL;
  }
  return h;
}

static const char* stageName(uint32_t stage) {
  switch (stage) {
    case STAGE_BOOT: return "BOOT";
    case STAGE_FILESYSTEM: return "FILESYSTEM_CONFIG";
    case STAGE_DISPLAY_INIT: return "DISPLAY_INIT";
    case STAGE_TEXTURE_INIT: return "TEXTURE_INIT";
    case STAGE_WIFI_INIT: return "WIFI_INIT";
    case STAGE_SPLASH_DRAW: return "SPLASH_DRAW";
    case STAGE_SPLASH_IDLE: return "SPLASH_IDLE";
    case STAGE_MENU_MAIN: return "MENU_MAIN";
    case STAGE_MENU_PLAY: return "MENU_PLAY";
    case STAGE_MENU_NEW_WORLD: return "MENU_NEW_WORLD";
    case STAGE_MENU_ENGINE: return "MENU_ENGINE";
    case STAGE_MENU_RENDER: return "MENU_RENDER";
    case STAGE_MENU_RENDER_DONE: return "MENU_RENDER_DONE";
    case STAGE_MENU_RENDER_SETTINGS: return "MENU_RENDER_SETTINGS";
    case STAGE_MENU_WIFI: return "MENU_WIFI";
    case STAGE_GAMEPLAY: return "GAMEPLAY";
    case STAGE_GAME_RENDER: return "GAME_RENDER";
    case STAGE_WIFI_DISCONNECT: return "WIFI_DISCONNECT";
    case STAGE_WIFI_SLEEP_MODE: return "WIFI_SLEEP_MODE";
    case STAGE_WIFI_PERSISTENCE: return "WIFI_PERSISTENCE";
    case STAGE_WIFI_MODE: return "WIFI_MODE";
    case STAGE_WIFI_SOFTAP: return "WIFI_SOFTAP";
    case STAGE_WIFI_AP_IP: return "WIFI_AP_IP";
    case STAGE_WIFI_STA_BEGIN: return "WIFI_STA_BEGIN";
    case STAGE_WIFI_CONFIG_DONE: return "WIFI_CONFIG_DONE";
    case STAGE_WIFI_WS_AUTH: return "WIFI_WS_AUTH";
    case STAGE_WIFI_WS_EVENT: return "WIFI_WS_EVENT";
    case STAGE_WIFI_HTTP_HANDLER: return "WIFI_HTTP_HANDLER";
    case STAGE_WIFI_ROOT_ROUTE: return "WIFI_ROOT_ROUTE";
    case STAGE_WIFI_BENCH_ROUTE: return "WIFI_BENCH_ROUTE";
    case STAGE_WIFI_ADMIN_ROUTES: return "WIFI_ADMIN_ROUTES";
    case STAGE_WIFI_HTTP_BEGIN: return "WIFI_HTTP_BEGIN";
    case STAGE_LOOP_WS_CLEANUP: return "LOOP_WS_CLEANUP";
    case STAGE_LOOP_WIFI_POLL: return "LOOP_WIFI_POLL";
    case STAGE_LOOP_ADMIN_SERVICE: return "LOOP_ADMIN_SERVICE";
    case STAGE_LOOP_CAMERA_COMMAND: return "LOOP_CAMERA_COMMAND";
    case STAGE_LOOP_SPLASH_WAIT: return "LOOP_SPLASH_WAIT";
    case STAGE_LOOP_MENU_SERVICE: return "LOOP_MENU_SERVICE";
    case STAGE_LOOP_MENU_INPUT: return "LOOP_MENU_INPUT";
    case STAGE_WIFI_SERVER_READY: return "WIFI_SERVER_READY";
    case STAGE_LOOP_SPLASH_YIELD: return "LOOP_SPLASH_YIELD";
    case STAGE_LOOP_MENU_YIELD: return "LOOP_MENU_YIELD";
    case STAGE_LOOP_SPLASH_RESUMED: return "LOOP_SPLASH_RESUMED";
    case STAGE_SPLASH_SNAPSHOT_DONE: return "SPLASH_SNAPSHOT_DONE";
    case STAGE_APP_LOOP_RETURNED: return "APP_LOOP_RETURNED";
    case STAGE_LOOP_END_SCHEDULED: return "LOOP_END_SCHEDULED";
    case STAGE_LOOP_END_SCHEDULED_DONE: return "LOOP_END_SCHEDULED_DONE";
    case STAGE_LOOP_END_RECURRENT: return "LOOP_END_RECURRENT";
    case STAGE_LOOP_END_DONE: return "LOOP_END_DONE";
    case STAGE_ADMIN_MAILBOX_TAKE: return "ADMIN_MAILBOX_TAKE";
    case STAGE_ADMIN_MAILBOX_READY: return "ADMIN_MAILBOX_READY";
    case STAGE_ADMIN_COMMAND_BEGIN: return "ADMIN_COMMAND_BEGIN";
    case STAGE_ADMIN_CMD_START_WORLD: return "ADMIN_CMD_START_WORLD";
    case STAGE_ADMIN_CMD_SAVE_WORLD: return "ADMIN_CMD_SAVE_WORLD";
    case STAGE_ADMIN_CMD_STOP_WORLD: return "ADMIN_CMD_STOP_WORLD";
    case STAGE_ADMIN_CMD_ENGINE_CONFIG: return "ADMIN_CMD_ENGINE_CONFIG";
    case STAGE_ADMIN_CMD_WIFI_CONFIG: return "ADMIN_CMD_WIFI_CONFIG";
    case STAGE_ADMIN_CMD_TOGGLE_WORLD: return "ADMIN_CMD_TOGGLE_WORLD";
    case STAGE_ADMIN_COMMAND_DONE: return "ADMIN_COMMAND_DONE";
    case STAGE_ADMIN_STATUS_THROTTLE: return "ADMIN_STATUS_THROTTLE";
    case STAGE_ADMIN_STATUS_FORMAT: return "ADMIN_STATUS_FORMAT";
    case STAGE_ADMIN_STATUS_PUBLISH: return "ADMIN_STATUS_PUBLISH";
    case STAGE_ADMIN_STATUS_DONE: return "ADMIN_STATUS_DONE";
    case STAGE_LOOP_ADMIN_RETURNED: return "LOOP_ADMIN_RETURNED";
    default: return "UNKNOWN";
  }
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
  if (emitLog) {
    Serial.printf("[TRACE] Stage: %s%s\n", stageName(stage), stored ? "" : " (RTC write failed)");
  }
}

// Quiet checkpoints are used around frequently repeated loop services. They
// still update the RTC breadcrumb but do not flood the serial log.
static void setStage(uint32_t stage) { storeStage(stage, true); }
static void setStageQuiet(uint32_t stage) { storeStage(stage, false); }

static uint32_t stageForAppState(uint8_t state) {
  switch (state) {
    case STATE_SPLASH: return STAGE_SPLASH_IDLE;
    case STATE_MENU_MAIN: return STAGE_MENU_MAIN;
    case STATE_MENU_PLAY: return STAGE_MENU_PLAY;
    case STATE_MENU_NEW_WORLD: return STAGE_MENU_NEW_WORLD;
    case STATE_MENU_ENGINE: return STAGE_MENU_ENGINE;
    case STATE_MENU_RENDER: return STAGE_MENU_RENDER_SETTINGS;
    case STATE_MENU_WIFI: return STAGE_MENU_WIFI;
    case STATE_PLAYING: return STAGE_GAMEPLAY;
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
  Serial.printf("[BOOT] Reset reason: %s\n", resetReason.c_str());
  Serial.printf("[BOOT] Reset info: %s\n", resetInfo.c_str());

  Breadcrumb previous;
  const bool havePrevious = readBreadcrumb(previous);
  if (havePrevious) {
    Serial.printf("[CRASH] Previous boot %lu stopped during %s (%lu)\n",
                  (unsigned long)previous.bootId,
                  stageName(previous.stage),
                  (unsigned long)previous.stage);
  } else {
    Serial.println("[CRASH] No valid previous RTC stage marker");
  }

  CrashRecord crash;
  if (havePrevious && readCrashRecord(crash) && crash.bootId == previous.bootId) {
    Serial.printf("[CRASH] Postmortem: reason=%lu cause=%lu EPC1=%08lx EXCVADDR=%08lx\n",
                  (unsigned long)crash.reason,
                  (unsigned long)crash.exccause,
                  (unsigned long)crash.epc1,
                  (unsigned long)crash.excvaddr);
    Serial.printf("[CRASH] Stage=%s stack=%08lx..%08lx words=%lu\n",
                  stageName(crash.stage),
                  (unsigned long)crash.stackStart,
                  (unsigned long)crash.stackEnd,
                  (unsigned long)crash.stackCount);
    for (uint32_t i = 0; i < crash.stackCount && i < STACK_WORDS; i += 4) {
      Serial.printf("[CRASH] %08lx: %08lx %08lx %08lx %08lx\n",
                    (unsigned long)(crash.stackStart + i * 4),
                    (unsigned long)crash.stackWords[i],
                    (unsigned long)(i + 1 < crash.stackCount ? crash.stackWords[i + 1] : 0),
                    (unsigned long)(i + 2 < crash.stackCount ? crash.stackWords[i + 2] : 0),
                    (unsigned long)(i + 3 < crash.stackCount ? crash.stackWords[i + 3] : 0));
    }
  } else {
    Serial.println("[CRASH] No matching software postmortem snapshot; use reset reason + last stage");
  }

  HeapSnapshot heap;
  if (havePrevious && readHeapSnapshot(heap) && heap.bootId == previous.bootId) {
    Serial.printf("[MEM] Last sample: %s at %lu ms | free=%lu B | max block=%lu B | fragmentation=%lu%%\n",
                  stageName(heap.stage),
                  (unsigned long)heap.sampleMillis,
                  (unsigned long)heap.freeHeap,
                  (unsigned long)heap.maxFreeBlock,
                  (unsigned long)heap.fragmentationPercent);
  } else {
    Serial.println("[MEM] No matching heap snapshot from previous boot");
  }

  HeapSnapshot adminPre, adminPost;
  if (havePrevious && readAdminPreHeapSnapshot(adminPre) && adminPre.bootId == previous.bootId) {
    Serial.printf("[MEM-ADMIN] Before: %s at %lu ms | free=%lu B | max block=%lu B | fragmentation=%lu%%\n",
                  stageName(adminPre.stage), (unsigned long)adminPre.sampleMillis,
                  (unsigned long)adminPre.freeHeap, (unsigned long)adminPre.maxFreeBlock,
                  (unsigned long)adminPre.fragmentationPercent);
  } else {
    Serial.println("[MEM-ADMIN] No matching pre-service sample");
  }
  if (havePrevious && readAdminPostHeapSnapshot(adminPost) && adminPost.bootId == previous.bootId) {
    Serial.printf("[MEM-ADMIN] After: %s at %lu ms | free=%lu B | max block=%lu B | fragmentation=%lu%%\n",
                  stageName(adminPost.stage), (unsigned long)adminPost.sampleMillis,
                  (unsigned long)adminPost.freeHeap, (unsigned long)adminPost.maxFreeBlock,
                  (unsigned long)adminPost.fragmentationPercent);
  } else {
    Serial.println("[MEM-ADMIN] No matching post-service sample");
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
  STAGE_LOOP_ADMIN_RETURNED = 64
};
static inline void beginBoot() {}
static inline void setStage(uint32_t) {}
static inline void setStageQuiet(uint32_t) {}
static inline void recordSplashHeapSnapshot(uint32_t) {}
static inline void recordAdminHeapSnapshot(uint32_t, bool) {}
static inline void trackAppState(uint8_t) {}
static inline uint32_t stageForAppState(uint8_t) { return STAGE_UNKNOWN; }
}
#endif
