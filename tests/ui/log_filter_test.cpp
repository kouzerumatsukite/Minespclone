// Host test for log_filter.h: tag -> category, logging switch, category mask, error lines always pass.
#include "../../firmware/minespclone/src/core/log_filter.h"
#include <cstdio>
static int bad = 0;
static void expect(bool c, const char* what) { if (!c) { printf("FAIL %s\n", what); ++bad; } }
int main() {
  expect(logCategoryOf("[chunk] generated 1,2,3", false) == LOGCAT_CHUNK, "chunk");
  expect(logCategoryOf("[region] generated", false) == LOGCAT_CHUNK, "region");
  expect(logCategoryOf("[slot] released", false) == LOGCAT_SLOT, "slot");
  expect(logCategoryOf("[pool] evicted", false) == LOGCAT_POOL, "pool");
  expect(logCategoryOf("[POOL] used=35", false) == LOGCAT_POOL, "POOL");
  expect(logCategoryOf("[Pool] 39/39", false) == LOGCAT_POOL, "Pool");
  expect(logCategoryOf("[RESIDENCY] frames=10", false) == LOGCAT_POOL, "residency");   // V64a
  expect(logCategoryOf("[FPS] 12 fps", false) == LOGCAT_FPS, "fps");
  expect(logCategoryOf("[RENDER-SPLIT] trace", false) == LOGCAT_FPS, "split");
  expect(logCategoryOf("[OLED-TIME] render", false) == LOGCAT_OLED, "oled-time");
  expect(logCategoryOf("[OLED] init", false) == LOGCAT_OLED, "oled");
  expect(logCategoryOf("[TRACE] Stage: MENU_RENDER", false) == LOGCAT_DEBUG, "trace");
  expect(logCategoryOf("[MEM-ADMIN] x", false) == LOGCAT_DEBUG, "mem-admin");
  expect(logCategoryOf("\n[ESP8266] Init", false) == LOGCAT_OTHER, "esp");
  expect(logCategoryOf("plain text", false) == LOGCAT_OTHER, "untagged");
  expect(logCategoryOf("[chunkz] x", false) == LOGCAT_OTHER, "prefix not a match");
  expect(logCategoryOf("[ch] x", false) == LOGCAT_OTHER, "short not a match");
  expect(logAllowed("[slot] x", false), "default on");
  log_category_mask &= (uint8_t)~(1U << LOGCAT_SLOT);
  expect(!logAllowed("[slot] x", false), "slot off");
  expect(logAllowed("[chunk] x", false), "chunk still on");
  expect(logAllowed("[slot] ERROR | x", false), "error passes");
  log_enabled = false;
  expect(!logAllowed("[chunk] x", false), "global off");
  expect(logAllowed("[LOG] Could not save: write FAILED", false), "fail passes global off");
  expect(logAllowed("[CRASH] previous boot", false), "crash passes");
  printf("[LOG-FILTER] %s\n", bad ? "FAILED" : "ok");
  return bad ? 1 : 0;
}
