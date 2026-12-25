// Deferred save read-back (V63af). Build:
//   g++ -std=c++17 -O1 tests/cpp/deferred_verify_test.cpp -o deferred_verify_test -lm
// Run from a scratch directory (creates ./saves). Results print to stderr with a "[T]" prefix.
#define MINESPCLONE_TEST_HOOKS 1
#include "../../desktop/native_platform.h"
#include "../../firmware/minespclone/src/core/engine.h"
static int g_failures = 0;
#define CHECK(c) do { if (!(c)) { ++g_failures; std::fprintf(stderr, "[T]   CHECK FAILED line %d: %s\n", __LINE__, #c); } } while (0)

static uint32_t testNow;
static uint32_t testClock() { return testNow; }
static bool serviceAt(uint32_t t) { testNow=t; return serviceDirtySaveQueue(t); }

static void freshWorld() {
  testNow=0; g_test_now_hook=testClock;
  std::filesystem::remove_all("saves"); std::filesystem::create_directories("saves");
  regionstore::invalidateCache(); pending_verify = PendingVerify{};
  setDefaultConfig(); cfg.max_pool_slots = 0;
  initTexturesAndPalette(); fs_ready = true;
  CHECK(initNewWorld());
  for (int i = 0; i < 100; ++i) update3DChunkStreaming(4, "test");
}
static void findDirty(int &cx, int &cz, int &sy) {
  cx = cz = sy = -1;
  for (int z = 0; z < active_cols_xz && cx < 0; ++z) for (int x = 0; x < active_cols_xz && cx < 0; ++x) {
    const uint8_t d = getRingColumn(x, z).dirty;
    if (d) { cx = x; cz = z; for (int s = 0; s < active_sub_y; ++s) if ((d >> s) & 1U) { sy = s; break; } }
  }
}
int main() {
  // 1. First service call appends only: dirty stays set, a verify is pending, nothing is cleared yet.
  freshWorld();
  CHECK(worldSetVoxel(4 * 8 + 1, 8 + 1, 4 * 8 + 1, BLOCK_PLANKS, false));
  int cx, cz, sy; findDirty(cx, cz, sy); CHECK(cx >= 0);
  uint32_t t = 100000;
  CHECK(serviceAt(t));
  CHECK(pending_verify.active);
  CHECK((getRingColumn(cx, cz).dirty >> sy) & 1U);
  // 2. Too early: nothing happens. After the delay the verify runs and clears the dirty bit.
  CHECK(!serviceAt(t + 10));
  CHECK(pending_verify.active);
  CHECK(serviceAt(t + 5000));
  CHECK(!pending_verify.active);
  CHECK(((getRingColumn(cx, cz).dirty >> sy) & 1U) == 0);
  // 3. A synchronous save while verify is pending (eviction path) finishes it; the stale verify is dropped.
  freshWorld();
  CHECK(worldSetVoxel(4 * 8 + 2, 8 + 2, 4 * 8 + 2, BLOCK_PLANKS, false));
  findDirty(cx, cz, sy);
  CHECK(serviceAt(200000) && pending_verify.active);
  CHECK(saveColumnIfDirty(cx, cz));
  CHECK(getRingColumn(cx, cz).dirty == 0);
  CHECK(!serviceAt(200000 + 5000) || !pending_verify.active);
  CHECK(getRingColumn(cx, cz).dirty == 0);
  // 4. Edit between append and verify: the older record is committed but the chunk stays dirty.
  freshWorld();
  CHECK(worldSetVoxel(4 * 8 + 3, 8 + 3, 4 * 8 + 3, BLOCK_PLANKS, false));
  findDirty(cx, cz, sy);
  CHECK(serviceAt(300000) && pending_verify.active);
  CHECK(worldSetVoxel(4 * 8 + 5, 8 + 5, 4 * 8 + 5, BLOCK_GLASS, false));
  serviceAt(300000 + 5000);
  CHECK((getRingColumn(cx, cz).dirty >> sy) & 1U);
  // 5. Corrupted record on flash: verify fails, chunk stays dirty (will be rewritten).
  freshWorld();
  CHECK(worldSetVoxel(4 * 8 + 1, 8 + 1, 4 * 8 + 1, BLOCK_PLANKS, false));
  findDirty(cx, cz, sy);
  CHECK(serviceAt(400000) && pending_verify.active);
  pending_verify.crc ^= 0xFFFFFFFFu;                // simulate: stored bytes differ from what was written
  serviceAt(400000 + 5000);
  CHECK((getRingColumn(cx, cz).dirty >> sy) & 1U);
  CHECK(!pending_verify.active);
  // 6. (V63bd) Append fails on a corrupt region log: stage is recorded, saves back off and fail fast, edits stay dirty.
  freshWorld();
  g_save.backoff_active = false; g_save.fail_count = 0;
  CHECK(worldSetVoxel(4 * 8 + 1, 8 + 1, 4 * 8 + 1, BLOCK_PLANKS, false));
  findDirty(cx, cz, sy); CHECK(cx >= 0);
  {
    const int32_t gx = (stream_offset_x >> 3) + cx, gz = (stream_offset_z >> 3) + cz;
    char path[64], d[64]; regionstore::path(path, sizeof(path), cfg.world_slot, gx, gz);
    regionstore::variant(d, path, "_dirty.r55");
    const std::string q = std::string("saves") + d;   // native platform maps "/w0/..." to ./saves/w0/...
    std::FILE* f = std::fopen(q.c_str(), "wb");
    CHECK(f != nullptr);
    if (f) { const char junk[40] = "this is not a region record at all...."; std::fwrite(junk, 1, sizeof junk, f); std::fclose(f); }
    regionstore::invalidateCache();
  }
  CHECK(!saveColumnIfDirty(cx, cz));
  CHECK(regionstore::lastAppendFail == 3);           // corrupt-log
  CHECK(g_save.backoff_active && g_save.fail_count == 1);
  CHECK(!saveColumnIfDirty(cx, cz));                 // fails fast inside the backoff window, no new attempt
  CHECK(g_save.fail_count == 1);
  CHECK((getRingColumn(cx, cz).dirty >> sy) & 1U);   // edit kept in RAM
  g_save.backoff_until_ms = millis() - 1;              // window over: a real attempt again
  CHECK(!saveColumnIfDirty(cx, cz));
  CHECK(g_save.fail_count == 2);
  g_save.backoff_active = false;
  std::fprintf(stderr, "[T] deferred verify tests: %s (%d failed checks)\n", g_failures ? "FAIL" : "PASS", g_failures);
  return g_failures ? 1 : 0;
}
