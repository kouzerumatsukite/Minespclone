// V63cp: spawn preload on an Auto pool that is a few slots short (owner report: Log to Flash on, TFT, Auto pool,
// "Spawn preload FAILED ... free=4/20"). The engine must ask the device layer to free heap once, rebuild the pool
// and retry; without anything to free it must fail cleanly and say why.
//   g++ -std=c++17 -O1 tests/cpp/spawn_pool_retry_test.cpp -o spawn_pool_retry_test -lm
#define MINESPCLONE_TEST_HOOKS 1
#include "../../desktop/native_platform.h"
#include "../../firmware/minespclone/src/core/engine.h"
#include <cstdio>
#include <filesystem>

static int fails = 0;
#define CHECK(c) do { if (!(c)) { ++fails; std::fprintf(stderr, "[SPAWN-POOL] FAIL line %d: %s\n", __LINE__, #c); } } while (0)

static uint32_t g_heap = 0;                 // simulated free heap (excluding the pool)
static uint32_t heapHook() { return g_heap; }
static uint32_t g_release_to = 0;           // heap after the release hook ran
static int g_release_calls = 0;
static bool releaseHook() { ++g_release_calls; if (!g_release_to) return false; g_heap = g_release_to; return true; }

static uint32_t heapForSlots(int slots) { return POOL_ALLOCATION_FREE_HEAP_FLOOR_BYTES + (uint32_t)slots * sizeof(SubChunk) + 16U; }
static void freshBoot(bool wipeSaves) {
  free(subchunk_pool); subchunk_pool = nullptr; allocated_pool_capacity = 0; active_pool_slots = 0;
  g_test_heap_hook = nullptr; world_pool_release_hook = nullptr; g_release_calls = 0; g_release_to = 0;
  if (wipeSaves) { std::filesystem::remove_all("saves"); std::filesystem::create_directories("saves"); }
  regionstore::invalidateCache();
  setDefaultConfig(); cfg.max_pool_slots = 0;
  initTexturesAndPalette(); fs_ready = true;
}

int main() {
  // 1. Plenty of heap: measure how many data slots the spawn area takes.
  freshBoot(true);
  CHECK(initNewWorld());
  const int used = active_pool_slots - poolFreeCount();
  std::printf("[SPAWN-POOL] spawn area uses %d data slots (+%d kept for edits)\n", used, RESERVED_EDIT_SLOTS);
  CHECK(used + RESERVED_EDIT_SLOTS - 1 >= 16);   // the short pool below must still be a valid (>= 16) pool

  // 2. One slot short, nothing to release: fails, flags the shortage, pool left intact.
  freshBoot(true);
  g_heap = heapForSlots(used + RESERVED_EDIT_SLOTS - 1); g_test_heap_hook = heapHook;
  CHECK(!initNewWorld());
  CHECK(spawn_preload_pool_short);
  CHECK(active_pool_slots == used + RESERVED_EDIT_SLOTS - 1);

  // 3. Same, with a release hook that frees nothing: called once, still fails.
  freshBoot(true);
  g_heap = heapForSlots(used + RESERVED_EDIT_SLOTS - 1); g_test_heap_hook = heapHook;
  world_pool_release_hook = releaseHook;
  CHECK(!initNewWorld());
  CHECK(g_release_calls == 1);

  // 4. The hook frees enough heap (the PX1 writer): the pool regrows and the world starts.
  freshBoot(true);
  g_heap = heapForSlots(used + RESERVED_EDIT_SLOTS - 1); g_test_heap_hook = heapHook;
  world_pool_release_hook = releaseHook; g_release_to = heapForSlots(used + RESERVED_EDIT_SLOTS + 7);
  CHECK(initNewWorld());
  CHECK(g_release_calls == 1);
  CHECK(active_pool_slots == used + RESERVED_EDIT_SLOTS + 7);
  CHECK(poolFreeCount() >= RESERVED_EDIT_SLOTS);

  // 5. Continue that saved world under the same shortage: same retry path.
  freshBoot(false);
  g_heap = heapForSlots(used + RESERVED_EDIT_SLOTS - 1); g_test_heap_hook = heapHook;
  world_pool_release_hook = releaseHook; g_release_to = heapForSlots(used + RESERVED_EDIT_SLOTS + 7);
  CHECK(continueSavedWorld());
  CHECK(g_release_calls == 1);

  // 6. Enough heap from the start: the hook is never called.
  freshBoot(true);
  g_heap = heapForSlots(used + RESERVED_EDIT_SLOTS + 2); g_test_heap_hook = heapHook;
  world_pool_release_hook = releaseHook; g_release_to = heapForSlots(60);
  CHECK(initNewWorld());
  CHECK(g_release_calls == 0);

  // 7. A manual pool is never regrown (freeing heap cannot add slots to it).
  freshBoot(true);
  cfg.max_pool_slots = (uint8_t)(used + RESERVED_EDIT_SLOTS - 1);
  world_pool_release_hook = releaseHook; g_release_to = heapForSlots(60);
  CHECK(!initNewWorld());
  CHECK(g_release_calls == 0);

  // 8. V63ds: a manual pool whose cap is bigger than the heap allowed (owner: cap 28, got 20 with Log to Flash on) is
  //    regrown like an Auto pool once the hook frees heap, up to its cap.
  freshBoot(true);
  cfg.max_pool_slots = (uint8_t)(used + RESERVED_EDIT_SLOTS + 7);
  g_heap = heapForSlots(used + RESERVED_EDIT_SLOTS - 1); g_test_heap_hook = heapHook;
  world_pool_release_hook = releaseHook; g_release_to = heapForSlots(60);
  CHECK(initNewWorld());
  CHECK(g_release_calls == 1);
  CHECK(active_pool_slots == (int)cfg.max_pool_slots);   // up to the cap, not past it

  // 9. V63ds: a New World that fails keeps the world that was in the slot (was: deleted before the preload).
  freshBoot(true);
  CHECK(initNewWorld());                                  // world A, saved
  const uint32_t seedA = worldSeed;
  CHECK(std::filesystem::exists("saves/w0/meta.bin"));
  free(subchunk_pool); subchunk_pool = nullptr; allocated_pool_capacity = 0; active_pool_slots = 0;
  g_test_heap_hook = nullptr; world_pool_release_hook = nullptr; regionstore::invalidateCache();
  // World B (another seed): measure its spawn needs in slot 1, then try it in slot 0 one slot short.
  cfg.world_slot = 1; worldSeed = seedA ^ 0x5A5A5A5AU;
  CHECK(initNewWorld());
  const int usedB = active_pool_slots - poolFreeCount();
  free(subchunk_pool); subchunk_pool = nullptr; allocated_pool_capacity = 0; active_pool_slots = 0; regionstore::invalidateCache();
  cfg.world_slot = 0; worldSeed = seedA ^ 0x5A5A5A5AU;
  g_heap = heapForSlots(usedB + RESERVED_EDIT_SLOTS - 1 < 16 ? 16 : usedB + RESERVED_EDIT_SLOTS - 1); g_test_heap_hook = heapHook;
  CHECK(!initNewWorld());
  CHECK(!world_ignore_stored_regions);
  CHECK(std::filesystem::exists("saves/w0/meta.bin"));    // A is still on flash ...
  g_test_heap_hook = nullptr;
  { SavedWorldMeta m = {}; CHECK(readSavedWorldMeta(m) && m.seed == seedA); }
  CHECK(continueSavedWorld());                            // ... and continues
  CHECK(worldSeed == seedA);
  // And a New World that succeeds replaces it: the old seed is gone from the slot.
  free(subchunk_pool); subchunk_pool = nullptr; allocated_pool_capacity = 0; active_pool_slots = 0; regionstore::invalidateCache();
  worldSeed = seedA ^ 0x5A5A5A5AU;
  CHECK(initNewWorld());
  { SavedWorldMeta m = {}; CHECK(readSavedWorldMeta(m) && m.seed == (seedA ^ 0x5A5A5A5AU)); }

  std::filesystem::remove_all("saves");
  if (fails) { std::fprintf(stderr, "[SPAWN-POOL] %d failed\n", fails); return 1; }
  std::printf("[SPAWN-POOL] ok\n");
  return 0;
}
