// Heap probe (V63o+): counts C++ heap allocations made by the engine's chunk-load path on the desktop
// build, for (a) a chunk read from flash records and (b) a freshly generated chunk.
// Desktop numbers are NOT device numbers: native_platform.h uses std::filesystem/ifstream, the device
// uses LittleFS (whose File objects and caches allocate on the ESP heap). What this proves is the part
// that transfers: the ENGINE's own load path (region index, record decode, pool slot take, generator,
// logging call sites) performs no steady heap allocation of its own.
//   g++ -std=c++17 -O1 -fstack-usage tests/cpp/heap_probe_test.cpp -o heap_probe_test -lm
#define MINESPCLONE_TEST_HOOKS 1
#include "../../desktop/native_platform.h"
#include "../../firmware/minespclone/src/core/engine.h"
#include <cstdio>
#include <cstdlib>
#include <new>
#include <malloc.h>
#include <filesystem>

static bool g_track = false;
static size_t g_live = 0, g_peak = 0, g_allocs = 0, g_frees = 0, g_total = 0;
void* operator new(size_t n) {
  void* p = std::malloc(n ? n : 1);
  if (!p) throw std::bad_alloc();
  if (g_track) { ++g_allocs; g_total += n; g_live += malloc_usable_size(p); if (g_live > g_peak) g_peak = g_live; }
  return p;
}
void operator delete(void* p) noexcept {
  if (g_track && p) { ++g_frees; size_t u = malloc_usable_size(p); g_live = g_live >= u ? g_live - u : 0; }
  std::free(p);
}
void operator delete(void* p, size_t) noexcept { operator delete(p); }

struct Probe { size_t allocs, frees, total, peak, live; };
static Probe measure(int cx, int sy, int cz, LoadResult* out) {
  g_live = g_peak = g_allocs = g_frees = g_total = 0; g_track = true;
  *out = loadSubChunkResult(cx, sy, cz, "probe");
  g_track = false;
  return { g_allocs, g_frees, g_total, g_peak, g_live };
}
int main() {
  std::filesystem::remove_all("saves"); std::filesystem::create_directories("saves");
  regionstore::invalidateCache();
  setDefaultConfig(); cfg.max_pool_slots = 0;
  initTexturesAndPalette(); fs_ready = true;
  if (!initNewWorld()) { std::fprintf(stderr, "[H] init failed\n"); return 1; }
  for (int i = 0; i < 100; ++i) update3DChunkStreaming(4, "stream");
  // Persist a few columns so loads come from flash records.
  int saved = 0;
  for (int cz = 0; cz < active_cols_xz; ++cz) for (int cx = 0; cx < active_cols_xz; ++cx) {
    for (int sy = 0; sy < active_sub_y; ++sy) if ((getRingColumn(cx, cz).nonempty_mask >> sy) & 1U) {
      worldSetVoxel(cx * 8, sy * 8, cz * 8, BLOCK_STONE, false); break;
    }
    if (saveColumnIfDirty(cx, cz)) ++saved;
  }
  struct Row { const char* path; size_t n, allocsMax, peakMax, totalMax, liveMax; } rf{"flash record", 0,0,0,0,0}, gn{"generated", 0,0,0,0,0};
  for (int cz = 0; cz < active_cols_xz; ++cz) for (int cx = 0; cx < active_cols_xz; ++cx) for (int sy = 0; sy < active_sub_y; ++sy) {
    const bool fromFlash = ((getRingColumn(cx, cz).nonempty_mask >> sy) & 1U) != 0;
    if (!unloadSubChunk(cx, sy, cz)) continue;
    LoadResult r; Probe p = measure(cx, sy, cz, &r);
    if (r != LOAD_OK) continue;
    Row& row = fromFlash ? rf : gn;
    ++row.n; row.allocsMax = std::max(row.allocsMax, p.allocs); row.peakMax = std::max(row.peakMax, p.peak);
    row.totalMax = std::max(row.totalMax, p.total); row.liveMax = std::max(row.liveMax, p.live);
  }
  for (Row* r : {&rf, &gn})
    std::fprintf(stderr, "[H] %-13s loads=%zu  max allocs/load=%zu  max peak live=%zu B  max bytes requested=%zu B  max net live after=%zu B\n",
                 r->path, r->n, r->allocsMax, r->peakMax, r->totalMax, r->liveMax);
  std::fprintf(stderr, "[H] columns saved=%d, sizeof(SubChunk)=%zu, region cache entry=%zu B x %u\n", saved, sizeof(SubChunk),
               sizeof(regionstore::CacheEntry), (unsigned)REGION_CACHE_ENTRIES);
  return 0;
}
