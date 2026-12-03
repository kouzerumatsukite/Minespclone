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
static constexpr uint32_t BREADCRUMB_MAGIC = 0x4D534243UL; // "MSBC"
static constexpr uint32_t CRASH_MAGIC = 0x4D534352UL;      // "MSCR"
static constexpr uint32_t CRASH_VERSION = 1;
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
  STAGE_GAME_RENDER = 17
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

static void setStage(uint32_t stage) {
  if (stage == current_stage) return;
  current_stage = stage;

  Breadcrumb crumb;
  crumb.magic = BREADCRUMB_MAGIC;
  crumb.bootId = boot_id;
  crumb.stage = stage;
  crumb.checksum = checksumWords(reinterpret_cast<const uint32_t*>(&crumb), 3);

  const bool stored = ESP.rtcUserMemoryWrite(
      RTC_STAGE_OFFSET, reinterpret_cast<uint32_t*>(&crumb), sizeof(crumb));
  Serial.printf("[TRACE] Stage: %s%s\n", stageName(stage), stored ? "" : " (RTC write failed)");
}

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
  STAGE_MENU_WIFI = 15, STAGE_GAMEPLAY = 16, STAGE_GAME_RENDER = 17
};
static inline void beginBoot() {}
static inline void setStage(uint32_t) {}
static inline void trackAppState(uint8_t) {}
static inline uint32_t stageForAppState(uint8_t) { return STAGE_UNKNOWN; }
}
#endif
