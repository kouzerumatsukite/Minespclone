#pragma once

// Arduino ESP32 exposes the initialized external heap through ESP-IDF.
#if defined(MINESPCLONE_TEST_PSRAM) && defined(MINESPCLONE_TEST_HOOKS)
#define MINESPCLONE_PSRAM_HEAP 1
#elif defined(ESP32) && defined(ARDUINO_ARCH_ESP32) && !defined(MINESPCLONE_NOSDK32)
#include <esp_heap_caps.h>
#define MINESPCLONE_PSRAM_HEAP 1
#else
#define MINESPCLONE_PSRAM_HEAP 0
#endif
#include "../core/platform_flash.h"
#include "../core/iram_tiers.h"
#include "pool.h"
#include "world_console.h"
#include "voxels.h"
#include "gen_jobs.h"
#include "streaming.h"
#include "pool_lifecycle.h"
