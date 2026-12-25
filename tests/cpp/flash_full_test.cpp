// V63be flash-full handling. Build (from the project root):
//   g++ -std=c++17 -O1 tests/cpp/flash_full_test.cpp -o flash_full_test -lm
// Run from a scratch directory (creates ./saves). Results print to stderr with a "[T]" prefix.
// LittleFS usage is simulated: total = g_cap, used = bytes under ./saves (0 = usage unknown, guard off).
#define MINESPCLONE_TEST_HOOKS 1
#include "../../desktop/native_platform.h"
#include "../../firmware/minespclone/src/core/engine.h"
#include <random>
static int g_failures = 0;
#define CHECK(c) do { if (!(c)) { ++g_failures; std::fprintf(stderr, "[T]   CHECK FAILED line %d: %s\n", __LINE__, #c); } } while (0)

static uint32_t g_cap = 0;
static uint32_t duSaves() {
  uint64_t n = 0;
  std::error_code ec;
  if (!std::filesystem::exists("saves")) return 0;
  for (auto& e : std::filesystem::recursive_directory_iterator("saves", ec))
    if (e.is_regular_file()) n += e.file_size();
  return (uint32_t)n;
}
static bool testUsage(uint32_t& t, uint32_t& u) { if (!g_cap) return false; t = g_cap; u = duSaves(); return true; }
static void setFree(uint32_t freeBytes) { g_cap = duSaves() + freeBytes; flashguard::probe(); }
static bool fileExists(const char* p) { return std::filesystem::exists(std::string("saves") + p); }

static void freshWorld() {
  g_cap = 0; flashguard::probe();
  std::filesystem::remove_all("saves"); std::filesystem::create_directories("saves");
  regionstore::invalidateCache(); pending_verify = PendingVerify{};
  g_save.flash_full = false; g_save.backoff_active = false; g_save.fail_count = 0;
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
static void randomRecord(std::mt19937& rng, uint8_t* raw) { for (int i = 0; i < 256; ++i) raw[i] = (uint8_t)(rng() & 0x3F); }

int main() {
  flashguard::testUsage = testUsage;

  // 1. Gameplay save with free flash under the floor: refused before touching flash, flash-full mode on, edit kept.
  freshWorld();
  CHECK(worldSetVoxel(4 * 8 + 1, 8 + 1, 4 * 8 + 1, BLOCK_GLASS, false));
  int cx, cz, sy; findDirty(cx, cz, sy); CHECK(cx >= 0);
  const uint32_t before = duSaves();
  setFree(20 * 1024);
  CHECK(!saveColumnIfDirty(cx, cz));
  CHECK(saveFlashFull());
  CHECK(duSaves() == before);                        // nothing written
  CHECK((getRingColumn(cx, cz).dirty >> sy) & 1U);
  CHECK(!serviceDirtySaveQueue(millis() + 60000));    // background queue also fails fast
  // 2. Space comes back: the next probe (after the interval) clears the mode and the save goes through.
  setFree(1024 * 1024);
  CHECK(!saveColumnIfDirty(cx, cz));                  // still inside the probe interval: no flash access
  g_save.flash_full_probe_ms = millis() - 1;
  CHECK(saveColumnIfDirty(cx, cz));
  CHECK(!saveFlashFull());
  CHECK(getRingColumn(cx, cz).dirty == 0);

  // 3. Quit save while in flash-full mode: allowed below the floor, pre-compacts, saves and clears the mode.
  freshWorld();
  CHECK(worldSetVoxel(4 * 8 + 2, 8 + 2, 4 * 8 + 2, BLOCK_PLANKS, false));
  CHECK(saveFullWorldStateToFlash(false));            // first save creates overlays and meta
  CHECK(worldSetVoxel(4 * 8 + 3, 8 + 3, 4 * 8 + 3, BLOCK_PLANKS, false));
  setFree(40 * 1024);
  g_save.flash_full = true;
  CHECK(saveFullWorldStateToFlash(true));
  CHECK(!saveFlashFull());
  CHECK(saved_world_exists);
  CHECK(regionstore::dirtyRegionCount("/w0") == 0);   // compacted
  g_cap = 0; flashguard::probe();

  // 4. Region compaction with no room for the new snapshot: deferred, nothing written, data still readable.
  std::filesystem::remove_all("saves"); std::filesystem::create_directories("saves/w1");
  regionstore::invalidateCache();
  std::mt19937 rng(7);
  uint8_t raw[256], back[256];
  char pa[64], pb[64];
  regionstore::path(pa, sizeof pa, 1, 40, 40);        // region A (10,10): one key rewritten 100 times
  regionstore::path(pb, sizeof pb, 1, 0, 0);          // region B (0,0): 64 different keys
  const unsigned ka = regionstore::key(40, 0, 40);
  for (int i = 0; i < 100; ++i) { randomRecord(rng, raw); CHECK(regionstore::append(pa, ka, raw)); }
  uint8_t lastA[256]; memcpy(lastA, raw, 256);
  uint8_t keyB0[256] = {};
  for (unsigned k = 0; k < 64; ++k) { randomRecord(rng, raw); if (k == 5) memcpy(keyB0, raw, 256); CHECK(regionstore::append(pb, k, raw)); }
  char tb[64]; regionstore::variant(tb, pb, "_temp.r55");
  char db[64]; regionstore::variant(db, pb, "_dirty.r55");
  setFree(20 * 1024);                                 // B needs ~17 KB + 12 KB margin
  CHECK(!regionstore::compact(pb));
  CHECK(regionstore::lastCompactDeferred);
  CHECK(regionstore::lastCompactNeedBytes > 20 * 1024);
  CHECK(fileExists(db) && !fileExists(tb) && !fileExists(pb));
  CHECK(regionstore::scan(pb, 5, back) == 1 && !memcmp(back, keyB0, 256));
  std::fprintf(stderr, "[T] region B new snapshot needs %u B incl. margin; overlay A %u B\n",
               (unsigned)regionstore::lastCompactNeedBytes, (unsigned)duSaves());

  // 5. compactWorld: B (nearest) is deferred, A compacts and frees its 100-record overlay, a second pass gets B.
  setFree(20 * 1024);
  uint32_t deferred = 99; bool cancelled = true;
  CHECK(regionstore::compactWorld("/w1", 0, 0, nullptr, nullptr, &cancelled, &deferred));
  CHECK(!cancelled && deferred == 0);
  CHECK(regionstore::dirtyRegionCount("/w1") == 0);
  CHECK(regionstore::scan(pb, 5, back) == 1 && !memcmp(back, keyB0, 256));
  CHECK(regionstore::scan(pa, ka, back) == 1 && !memcmp(back, lastA, 256));

  // 6. No room at all: both regions deferred, compactWorld still succeeds (world stays snapshot + overlay).
  for (int i = 0; i < 3; ++i) { randomRecord(rng, raw); CHECK(regionstore::append(pa, ka, raw)); }
  memcpy(lastA, raw, 256);
  randomRecord(rng, raw); CHECK(regionstore::append(pb, 5, raw)); memcpy(keyB0, raw, 256);
  setFree(1024);
  deferred = 0;
  CHECK(regionstore::compactWorld("/w1", 0, 0, nullptr, nullptr, &cancelled, &deferred));
  CHECK(deferred == 2);
  CHECK(regionstore::dirtyRegionCount("/w1") == 2);
  CHECK(regionstore::scan(pb, 5, back) == 1 && !memcmp(back, keyB0, 256));
  CHECK(regionstore::scan(pa, ka, back) == 1 && !memcmp(back, lastA, 256));

  std::fprintf(stderr, "[T] flash full tests: %s (%d failed checks)\n", g_failures ? "FAIL" : "PASS", g_failures);
  return g_failures ? 1 : 0;
}
