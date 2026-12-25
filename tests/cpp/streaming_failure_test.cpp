// Regression tests for chunk-streaming failure handling (V63o).
//
// Build (from the project root):
//   g++ -std=c++17 -O1 tests/cpp/streaming_failure_test.cpp -o streaming_failure_test -lm
// Run from a scratch directory (it creates and wipes ./saves). The engine is chatty on stdout;
// results are printed to stderr with a "[T]" prefix:   ./streaming_failure_test > /dev/null
//
// Uses only the MINESPCLONE_TEST_HOOKS seams (read status, column-save failure, clock, free heap)
// and observable engine state, so the same file also runs against a tree that has the seams but
// not the fix, where it must FAIL.
#define MINESPCLONE_TEST_HOOKS 1
#include "../../desktop/native_platform.h"
#include "../../firmware/minespclone/src/core/engine.h"

#include <fstream>

static int g_failures = 0;
#define CHECK(cond) do { if (!(cond)) { ++g_failures; \
  std::fprintf(stderr, "[T]   CHECK FAILED line %d: %s\n", __LINE__, #cond); } } while (0)

static const int DECODE_ERR = -2;  // undecodable record
static const int IO_ERR     = -1;  // storage failure
static const uint32_t HEAP_OK  = 512u * 1024u * 1024u;
static const uint32_t HEAP_LOW = 1000u;

// ---- hook state ----------------------------------------------------------------------------
static uint32_t g_now = 1000000;
static uint32_t g_heap = HEAP_OK;
static uint32_t nowHook() { return g_now; }
static uint32_t heapHook() { return g_heap; }

struct ReadFault { bool on; int32_t gx; int sy; int32_t gz; int status; unsigned hits; };
static ReadFault g_rf;
static int readHook(int32_t gx, int sy, int32_t gz) {
  if (g_rf.on && gx == g_rf.gx && sy == g_rf.sy && gz == g_rf.gz) { ++g_rf.hits; return g_rf.status; }
  return 0;
}
// Multi-failure fault set (stress scenarios): exact chunk keys and/or whole regions.
struct Key { int32_t gx; int sy; int32_t gz; };
static std::vector<Key> g_fset;
static int g_fset_status = IO_ERR;
static unsigned g_fset_hits = 0, g_read_calls = 0;
static bool inFaultSet(int32_t gx, int sy, int32_t gz) {
  for (const Key& k : g_fset) if (k.gx == gx && k.sy == sy && k.gz == gz) return true;
  return false;
}
static int multiReadHook(int32_t gx, int sy, int32_t gz) {
  ++g_read_calls;
  if (inFaultSet(gx, sy, gz)) { ++g_fset_hits; return g_fset_status; }
  return 0;
}
static int g_sf_cx = -1, g_sf_cz = -1;
static unsigned g_sf_hits = 0;
static bool g_sf_all = false;
static bool saveHook(int cx, int cz) {
  if (g_sf_all) { ++g_sf_hits; return true; }
  if (cx == g_sf_cx && cz == g_sf_cz) { ++g_sf_hits; return true; }
  return false;
}

// ---- helpers -------------------------------------------------------------------------------
static int totalSub() { return active_cols_xz * active_cols_xz * active_sub_y; }
static int countResident() {
  int n = 0;
  for (int cz = 0; cz < active_cols_xz; ++cz) for (int cx = 0; cx < active_cols_xz; ++cx)
    for (int sy = 0; sy < active_sub_y; ++sy) if (chunkSubChunkIsResident(getRingColumn(cx, cz), sy)) ++n;
  return n;
}
static int gxOf(int cx) { return (stream_offset_x >> 3) + cx; }
static int gzOf(int cz) { return (stream_offset_z >> 3) + cz; }
static bool residentGlobal(int32_t gx, int sy, int32_t gz) {
  const int cx = gx - (stream_offset_x >> 3), cz = gz - (stream_offset_z >> 3);
  if ((unsigned)cx >= (unsigned)active_cols_xz || (unsigned)cz >= (unsigned)active_cols_xz) return false;
  return chunkSubChunkIsResident(getRingColumn(cx, cz), sy);
}
static void unloadAll() {
  for (int cz = 0; cz < active_cols_xz; ++cz) for (int cx = 0; cx < active_cols_xz; ++cx)
    for (int sy = 0; sy < active_sub_y; ++sy) CHECK(unloadSubChunk(cx, sy, cz));
}
static void tick(int n, uint32_t stepMs = 100) {
  for (int i = 0; i < n; ++i) { g_now += stepMs; update3DChunkStreaming(4, "stream"); }
}
static uint64_t dirHash() {  // FNV-1a over every file name and byte under ./saves
  std::vector<std::string> names;
  std::error_code ec;
  for (std::filesystem::recursive_directory_iterator it("saves", ec), end; !ec && it != end; it.increment(ec))
    if (it->is_regular_file(ec)) names.push_back(it->path().generic_string());
  std::sort(names.begin(), names.end());
  uint64_t h = 1469598103934665603ULL;
  auto mix = [&](unsigned char c) { h = (h ^ c) * 1099511628211ULL; };
  for (const auto& n : names) {
    for (char c : n) mix((unsigned char)c);
    std::ifstream f(n, std::ios::binary);
    char ch; while (f.get(ch)) mix((unsigned char)ch);
  }
  return h;
}
static void newWorld(int poolSlots) {
  g_test_now_hook = nullptr; g_test_heap_hook = nullptr;
  g_test_read_hook = nullptr; g_test_save_fail_hook = nullptr;
  std::filesystem::remove_all("saves"); std::filesystem::create_directories("saves");
  regionstore::invalidateCache();
  setDefaultConfig(); cfg.max_pool_slots = (uint8_t)poolSlots;
  res_features = (uint8_t)(RES_F_ALL & ~RES_F_BURIED);   // V64cg: these checks stream the whole window, buried ground too
  initTexturesAndPalette(); fs_ready = true;
  const bool ok = initNewWorld();
  CHECK(ok);
  g_rf = ReadFault{}; g_sf_cx = g_sf_cz = -1; g_sf_hits = 0; g_heap = HEAP_OK;
  g_now = 1000000; g_stream_stats = StreamStats{};
  g_test_now_hook = nowHook; g_test_heap_hook = heapHook;
  g_test_read_hook = readHook; g_test_save_fail_hook = saveHook;
}
struct Pos { int cx, sy, cz; };
static Pos playerChunk() {
  return { ((int)player.x) >> 3, ((int)(player.y + 1.0f)) >> 3, ((int)player.z) >> 3 };
}
static void failChunk(int32_t gx, int sy, int32_t gz, int status) {
  g_rf.on = true; g_rf.gx = gx; g_rf.sy = sy; g_rf.gz = gz; g_rf.status = status; g_rf.hits = 0;
}

// ---- scenarios -----------------------------------------------------------------------------
// The original field report: a failing chunk in an already-full world must not make the streamer
// evict healthy chunks (it used to treat every failed load as pool exhaustion).
static void failureInLoadedWorld() {
  newWorld(0); tick(100);
  CHECK(countResident() == totalSub());
  const Pos p = playerChunk();
  CHECK(unloadSubChunk(p.cx + 1, p.sy, p.cz));
  failChunk(gxOf(p.cx + 1), p.sy, gzOf(p.cz), IO_ERR);
  const int res0 = countResident();
  const uint32_t ev0 = g_pool_diag.evictions;
  tick(300);
  std::fprintf(stderr, "[T]   resident %d->%d hits=%u evictions=%u free=%d\n", res0, countResident(),
               g_rf.hits, (unsigned)(g_pool_diag.evictions - ev0), poolFreeCount());
  CHECK(g_pool_diag.evictions == ev0);
  CHECK(countResident() == res0);
  CHECK(g_rf.hits >= 1 && g_rf.hits <= 12);
}

// One undecodable (checksum-valid) record next to the player: bounded retries, then a clean
// regeneration; nothing else is starved or evicted, and nothing is written to flash.
static void decodeError() {
  newWorld(0); unloadAll();
  const Pos p = playerChunk();
  const int gx = gxOf(p.cx + 1), gz = gzOf(p.cz);
  failChunk(gx, p.sy, gz, DECODE_ERR);
  const uint64_t before = dirHash();
  const uint32_t ev0 = g_pool_diag.evictions;
  tick(200);
  std::fprintf(stderr, "[T]   resident=%d/%d hits=%u evictions=%u\n", countResident(), totalSub(),
               g_rf.hits, (unsigned)(g_pool_diag.evictions - ev0));
  CHECK(countResident() == totalSub());                 // the other 99 were not starved
  CHECK(residentGlobal(gx, p.sy, gz));                  // bad chunk regenerated
  CHECK(g_rf.hits >= 1 && g_rf.hits <= 3);              // bounded retries
  CHECK(g_pool_diag.evictions == ev0);                    // a load failure never evicts
  CHECK(getRingColumn(p.cx + 1, p.cz).dirty == 0);      // regenerated slab is clean
  CHECK(dirHash() == before);                           // stored record untouched: no flash writes
}

// End to end, no read hook: a real record on flash whose checksum is valid but whose payload the
// codec rejects. It is regenerated clean, left untouched on flash, and a later edit + save replaces it.
static void craftUndecodableRecord(int32_t gx, int sy, int32_t gz) {
  char path[64], dirty[64];
  regionstore::path(path, sizeof(path), cfg.world_slot, gx, gz);
  regionstore::variant(dirty, path, "_dirty.r55");
  regionstore::Record r; std::memset(&r, 0, sizeof(r));
  const unsigned k = regionstore::key(gx, sy, gz);
  r.buf[0] = 0x00; r.buf[1] = 0x00; r.n = 2;           // codec mode 00 is reserved: decode() fails
  r.h[0] = 'M'; r.h[1] = 'R'; r.h[2] = (uint8_t)k; r.h[3] = 1; r.h[4] = (uint8_t)r.n; r.h[5] = (uint8_t)(r.n >> 8);
  regionstore::put32(r.h + 6, regionstore::checksum(k, r.buf, r.n));
  std::ofstream f(nativePath(dirty), std::ios::binary | std::ios::app);
  f.write((const char*)r.h, 10); f.write((const char*)r.buf, r.n);
  f.close();
  regionstore::invalidateCache();
}
static void realCorruptRecord() {
  newWorld(0); unloadAll();
  const Pos p = playerChunk();
  const int cx = p.cx + 1, cz = p.cz, gx = gxOf(cx), gz = gzOf(cz);
  craftUndecodableRecord(gx, p.sy, gz);
  uint8_t probe[256];
  const int status = regionstore::scan(
      (char*)(std::string("/w0/r_") + std::to_string(regionstore::regionCoord(gx)) + "_" +
              std::to_string(regionstore::regionCoord(gz)) + ".r55").c_str(),
      regionstore::key(gx, p.sy, gz), probe);
  std::fprintf(stderr, "[T]   scan status of the crafted record = %d (expect -2)\n", status);
  const uint64_t before = dirHash();
  const uint32_t ev0 = g_pool_diag.evictions;
  tick(200);
  CHECK(countResident() == totalSub());                 // regenerated, nothing starved
  CHECK(residentGlobal(gx, p.sy, gz));
  CHECK(g_pool_diag.evictions == ev0);
  CHECK(getRingColumn(cx, cz).dirty == 0);              // regenerated clean
  CHECK(dirHash() == before);                           // bad record still on flash, nothing written
  // The player edits the regenerated chunk; the save replaces the bad record for good.
  const int wx = cx * 8 + 3, wy = p.sy * 8 + 3, wz = cz * 8 + 3;
  CHECK(worldSetVoxel(wx, wy, wz, BLOCK_PLANKS, false));
  CHECK(saveColumnIfDirty(cx, cz));
  CHECK(getRingColumn(cx, cz).dirty == 0);
  CHECK(unloadSubChunk(cx, p.sy, cz));
  tick(5);
  CHECK(residentGlobal(gx, p.sy, gz));
  CHECK(worldGetVoxel(wx, wy, wz) == BLOCK_PLANKS);     // reloaded from the new record, edit intact
}

// Storage I/O failure: never regenerate (the record may be fine), back off, recover after repair.
static void storageError() {
  newWorld(0); unloadAll();
  const Pos p = playerChunk();
  const int gx = gxOf(p.cx + 1), gz = gzOf(p.cz);
  failChunk(gx, p.sy, gz, IO_ERR);
  const uint32_t ev0 = g_pool_diag.evictions;
  tick(1200);                                           // 120 simulated seconds
  std::fprintf(stderr, "[T]   resident=%d/%d hits=%u evictions=%u\n", countResident(), totalSub(),
               g_rf.hits, (unsigned)(g_pool_diag.evictions - ev0));
  CHECK(countResident() == totalSub() - 1);
  CHECK(!residentGlobal(gx, p.sy, gz));                 // never replaced by generated data
  CHECK(g_rf.hits >= 3 && g_rf.hits <= 12);             // exponential backoff, not one retry per tick
  CHECK(g_pool_diag.evictions == ev0);
  g_rf.on = false; g_now += 31000; tick(1);             // storage repaired, cooldown expired
  CHECK(residentGlobal(gx, p.sy, gz));
}

// After a regeneration and a repair, a fresh failure must start counting from scratch.
static void repairAndRefail() {
  newWorld(0); unloadAll();
  const Pos p = playerChunk();
  const int gx = gxOf(p.cx + 1), gz = gzOf(p.cz);
  failChunk(gx, p.sy, gz, DECODE_ERR);
  tick(200);
  CHECK(residentGlobal(gx, p.sy, gz));                  // regenerated
  CHECK(unloadSubChunk(p.cx + 1, p.sy, p.cz));
  g_rf.on = false; g_now += 31000; tick(1);
  CHECK(residentGlobal(gx, p.sy, gz));                  // repaired record loads again
  CHECK(unloadSubChunk(p.cx + 1, p.sy, p.cz));
  g_rf.on = true; const unsigned h = g_rf.hits; tick(1);
  CHECK(g_rf.hits == h + 2);                            // one attempt = read + one re-read, then regenerate
  CHECK(residentGlobal(gx, p.sy, gz));                  // a fresh decode failure regenerates again, state is stateless
}

// Failure bookkeeping follows the chunk, not the ring slot, across a window shift.
static void ringShift() {
  newWorld(0); unloadAll();
  const Pos p = playerChunk();
  const int gx = gxOf(p.cx + 1), gz = gzOf(p.cz);
  failChunk(gx, p.sy, gz, IO_ERR);
  tick(50);
  CHECK(!residentGlobal(gx, p.sy, gz));
  CHECK(unloadSubChunk(p.cx + 2, p.sy, p.cz));          // neighbour G+1 becomes a pending load
  CHECK(!residentGlobal(gx + 1, p.sy, gz));
  const bool shifted = shiftWorldRing(+1, 0);
  CHECK(shifted);
  if (shifted) player.x -= CHUNK_W;
  const unsigned h0 = g_rf.hits;
  tick(20);
  CHECK(residentGlobal(gx + 1, p.sy, gz));              // G+1 now sits in G's old ring slot: not blocked
  CHECK(!residentGlobal(gx, p.sy, gz));                 // G itself is still backing off
  CHECK(g_rf.hits - h0 <= 1);
  g_rf.on = false; g_now += 31000; tick(1);
  CHECK(residentGlobal(gx, p.sy, gz));
}

// Between hard floor and emergency floor: streaming keeps working (pool reuse), one load per tick.
static void heapSoft() {
  newWorld(0); tick(100);
  CHECK(unloadSubChunk(0, 0, 0));
  g_heap = EMERGENCY_FREE_HEAP_BYTES - 100U;
  CHECK(g_heap > STREAM_HARD_FREE_HEAP_BYTES);
  const uint32_t w0 = g_test_heap_low_warnings;
  tick(5);
  CHECK(chunkSubChunkIsResident(getRingColumn(0, 0), 0)); // loaded despite soft-low heap
  CHECK(g_test_heap_low_warnings == w0);                  // no pause warning in the soft band
  CHECK(g_world_retry.fail_count == 0);                           // retry lane stays idle in the soft band
  g_heap = HEAP_OK;
}

// User setting "Retry Steps": 0 turns the retry lane off; a nonzero value is capped by the tick budget.
static void retrySetting() {
  newWorld(0); tick(100);
  const Pos p = playerChunk();
  CHECK(unloadSubChunk(p.cx + 1, p.sy, p.cz));
  failChunk(gxOf(p.cx + 1), p.sy, gzOf(p.cz), IO_ERR);
  stream_retry_per_tick = 0;
  tick(400);                                            // 40 s: way past every retry interval
  CHECK(g_stream_stats.steps_retry == 0);               // retries off: the failed chunk is never retried
  CHECK(g_world_retry.fail_count >= 1);
  stream_retry_per_tick = STREAM_RETRY_DEFAULT;
  g_rf.on = false;                                      // repaired
  tick(400);
  CHECK(g_stream_stats.steps_retry >= 1);               // retries on again: it comes back
  CHECK(g_world_retry.fail_count == 0);
  CHECK(chunkSubChunkIsResident(getRingColumn(p.cx + 1, p.cz), p.sy));
  // Budget is never above the setting.
  stream_retry_per_tick = 1;
  CHECK(unloadSubChunk(p.cx + 1, p.sy, p.cz));
  tick(5);
  stream_retry_per_tick = STREAM_RETRY_DEFAULT;
}

// Low free heap while the pool stays allocated: residency must not erode.
static void heapLow() {
  newWorld(0); tick(100);
  CHECK(countResident() == totalSub());
  CHECK(unloadSubChunk(0, 0, 0));                       // something pending, so loads would normally run
  const int res0 = countResident(), free0 = poolFreeCount();
  const uint32_t ev0 = g_pool_diag.evictions, w0 = g_test_heap_low_warnings;
  g_heap = HEAP_LOW;
  tick(300);                                            // 30 simulated seconds
  std::fprintf(stderr, "[T]   resident %d->%d free %d->%d evictions=%u warnings=%u\n", res0,
               countResident(), free0, poolFreeCount(), (unsigned)(g_pool_diag.evictions - ev0),
               (unsigned)(g_test_heap_low_warnings - w0));
  CHECK(g_pool_diag.evictions == ev0);
  CHECK(countResident() == res0);
  CHECK(poolFreeCount() == free0);
  CHECK(!chunkSubChunkIsResident(getRingColumn(0, 0), 0)); // loads paused while heap is low
  CHECK(g_test_heap_low_warnings - w0 >= 1 && g_test_heap_low_warnings - w0 <= 7); // rate-limited log
  g_heap = HEAP_OK; tick(5);
  CHECK(chunkSubChunkIsResident(getRingColumn(0, 0), 0));  // resumes once heap recovers
}

// A victim whose column flush fails must not be retried every call, and must not block the others.
static void victimSaveFailure() {
  newWorld(0); tick(100);
  CHECK(countResident() == totalSub());
  const Pos p = playerChunk();
  int best = -1, bcx = -1, bsy = -1, bcz = -1;           // same order/rule as evictFarthestSubChunk
  for (int cz = 0; cz < active_cols_xz; ++cz) for (int cx = 0; cx < active_cols_xz; ++cx)
    for (int sy = 0; sy < active_sub_y; ++sy) {
      if (!((getRingColumn(cx, cz).nonempty_mask >> sy) & 1U)) continue;
      const int d2 = subchunkDistSq3D(cx, sy, cz, p.cx, p.sy, p.cz);
      if (d2 > best) { best = d2; bcx = cx; bsy = sy; bcz = cz; }
    }
  CHECK(best > 0);
  CHECK(worldSetVoxel(bcx * 8, bsy * 8, bcz * 8, BLOCK_PLANKS, false));  // marks the victim dirty
  CHECK((getRingColumn(bcx, bcz).dirty >> bsy) & 1U);
  g_sf_cx = bcx; g_sf_cz = bcz; g_sf_hits = 0;
  bool r[6];
  for (int i = 0; i < 6; ++i) r[i] = evictFarthestSubChunk(p.cx, p.sy, p.cz, -1, "test", "stream");
  bool anyLater = false; for (int i = 1; i < 6; ++i) anyLater = anyLater || r[i];
  std::fprintf(stderr, "[T]   save attempts on bad victim=%u first=%d later-any=%d\n", g_sf_hits, (int)r[0], (int)anyLater);
  CHECK(!r[0]);                                         // the dirty victim's flush failed
  CHECK(g_sf_hits == 1);                                // ...and was not hammered again
  CHECK(anyLater);                                      // another victim was evicted instead
  g_sf_cx = g_sf_cz = -1; g_now += 31000;               // flash recovers, the 30 s victim block expires
  CHECK(evictFarthestSubChunk(p.cx, p.sy, p.cz, -1, "test", "stream"));
  CHECK(!chunkSubChunkIsResident(getRingColumn(bcx, bcz), bsy));        // eventually evicted and saved
}

// V64f (R5): off the centre column, the background save queue cleans the edge the next shift drops first, so the
// shift itself saves nothing; without that preparation the same shift saves the edits synchronously.
static void edgePresave() {
  // Speculative pre-save is exclusive to the periodic scheduler.
#if MINESPCLONE_SAVE_DEBOUNCE
  const bool oldDebounce=dirty_save_debounce_enabled; dirty_save_debounce_enabled=false;
#endif
  for (int prepared = 0; prepared < 2; ++prepared) {
    newWorld(0); tick(100);
    const int n = active_cols_xz, mid = n / 2, e = n - 1;   // player heads for -X: the +X edge goes out
    player.x = 12.0f; player.z = (float)(mid * 8 + 4);
    const int sy = ((int)(player.y + 1.0f)) >> 3;
    CHECK(worldSetVoxel(e * 8 + 2, sy * 8 + 2, 1 * 8 + 2, BLOCK_STONE, false));
    CHECK(worldSetVoxel(e * 8 + 2, sy * 8 + 2, 3 * 8 + 2, BLOCK_STONE, false));
    CHECK(worldSetVoxel(mid * 8 + 2, sy * 8 + 2, 0 * 8 + 2, BLOCK_STONE, false));   // not on the edge
    CHECK(getRingColumn(e, 1).dirty && getRingColumn(e, 3).dirty && getRingColumn(mid, 0).dirty);
    const uint16_t pre0 = res_edge_presaves, shift0 = res_shift_saves;
    int ms = 0;
    if (prepared) {
      while ((getRingColumn(e, 1).dirty || getRingColumn(e, 3).dirty) && ms < 20000) {
        g_now += 50; ms += 50; serviceDirtySaveQueue(g_now);
      }
      CHECK(!getRingColumn(e, 1).dirty && !getRingColumn(e, 3).dirty);
      CHECK(getRingColumn(mid, 0).dirty);                       // the round-robin column waited its turn
    }
    const int32_t ox = stream_offset_x;
    CHECK(shiftWorldRing(-1, 0));
    CHECK(stream_offset_x == ox - CHUNK_W);
    std::fprintf(stderr, "[T]   %s: edge clean after %d ms, edge presaves=%u, saves inside the shift=%u\n",
                 prepared ? "prepared" : "unprepared", ms, (unsigned)(res_edge_presaves - pre0),
                 (unsigned)(res_shift_saves - shift0));
    if (prepared) { CHECK(res_edge_presaves - pre0 == 2); CHECK(res_shift_saves == shift0); }
    else CHECK(res_shift_saves - shift0 == 2);
  }
#if MINESPCLONE_SAVE_DEBOUNCE
  dirty_save_debounce_enabled=oldDebounce;
#endif
}

// Genuine pool exhaustion must still evict, and must still respect the edit reserve.
static void poolExhaustion() {
  newWorld(40);
  CHECK(active_pool_slots <= 40);
  tick(200);
  player.x += 12.0f;                                    // working set moves; far slabs become victims
  const uint32_t ev0 = g_pool_diag.evictions;
  tick(200);
  const uint32_t ev1 = g_pool_diag.evictions;
  tick(100);
  std::fprintf(stderr, "[T]   slots=%d evictions=%u (last 100 ticks: %u) free=%d\n", active_pool_slots,
               (unsigned)(ev1 - ev0), (unsigned)(g_pool_diag.evictions - ev1), poolFreeCount());
  CHECK(ev1 > ev0);                                     // pool-driven eviction still happens
  CHECK(g_pool_diag.evictions == ev1);                    // and settles, no churn
  CHECK(poolFreeCount() >= RESERVED_EDIT_SLOTS);        // edit reserve preserved
}

// ---- multi-failure stress ------------------------------------------------------------------
// mode 0: the K nearest sub-chunks to the player fail (worst case for nearest-first scheduling).
// mode 1: every sub-chunk of the player's 4x4-column region file fails (one damaged region file).
static void stressRun(const char* label, int K, int mode, int status) {
  newWorld(1024);
  unloadAll();
  g_rf.on = false;
  g_test_read_hook = multiReadHook;
  g_fset.clear(); g_fset_status = status; g_fset_hits = 0; g_read_calls = 0;
  const Pos pc = playerChunk();
  struct C { int d2; int32_t gx; int sy; int32_t gz; };
  std::vector<C> all;
  for (int cz = 0; cz < active_cols_xz; ++cz) for (int cx = 0; cx < active_cols_xz; ++cx)
    for (int sy = 0; sy < active_sub_y; ++sy)
      all.push_back({ subchunkDistSq3D(cx, sy, cz, pc.cx, pc.sy, pc.cz), gxOf(cx), sy, gzOf(cz) });
  std::stable_sort(all.begin(), all.end(), [](const C& a, const C& b) { return a.d2 < b.d2; });
  if (mode == 0) { for (int i = 0; i < K && i < (int)all.size(); ++i) g_fset.push_back({all[i].gx, all[i].sy, all[i].gz}); }
  else {
    const int32_t rx = worldRegionCoord(gxOf(pc.cx)), rz = worldRegionCoord(gzOf(pc.cz));
    for (const C& c : all) if (worldRegionCoord(c.gx) == rx && worldRegionCoord(c.gz) == rz) g_fset.push_back({c.gx, c.sy, c.gz});
  }
  const int nFail = (int)g_fset.size();
  int healthyTotal = 0; for (const C& c : all) if (!inFaultSet(c.gx, c.sy, c.gz)) ++healthyTotal;
  // Sim: 100 ms ticks. Report healthy-resident fraction over time and attempts spent on failures.
  const int checkpoints[] = {10, 50, 100, 300, 600, 3000};
  int tickNo = 0; int firstFull = -1;
  const uint32_t ev0 = g_pool_diag.evictions;
  for (int cp : checkpoints) {
    tick(cp - tickNo); tickNo = cp;
    int healthyRes = 0; for (const C& c : all) if (!inFaultSet(c.gx, c.sy, c.gz) && residentGlobal(c.gx, c.sy, c.gz)) ++healthyRes;
    if (firstFull < 0 && healthyRes == healthyTotal) firstFull = tickNo;
    std::fprintf(stderr, "[T]   %-22s fail=%2d t=%4.0fs healthy %d/%d  failHits=%u readCalls=%u\n", label, nFail,
                 tickNo * 0.1, healthyRes, healthyTotal, g_fset_hits, g_read_calls);
  }
  int stillFailing = 0; for (const Key& k : g_fset) if (residentGlobal(k.gx, k.sy, k.gz)) ++stillFailing;
  std::fprintf(stderr, "[T]   -> healthy fully loaded at tick %d, evictions=%u, failing resident=%d\n", firstFull,
               (unsigned)(g_pool_diag.evictions - ev0), stillFailing);
  const StreamStats& st = g_stream_stats;
  std::fprintf(stderr, "[T]   stats: fail peak=%u retry attempts=%u doublings=%u steps total=%u healthy=%u retry=%u\n",
               st.fail_peak, st.retry_attempts, st.backoff_doublings, st.steps_total, st.steps_healthy, st.steps_retry);
  CHECK(firstFull >= 0);                       // every healthy chunk eventually loads
  CHECK(st.steps_retry * 20U <= st.steps_total + 400U); // slow lane never takes a meaningful share of the budget
  CHECK(g_pool_diag.evictions == ev0);           // failures never evict healthy chunks
}
static void stressNearest8()  { stressRun("nearest-8 storage", 8, 0, IO_ERR); }
static void stressNearest16() { stressRun("nearest-16 storage", 16, 0, IO_ERR); }
static void stressNearest32() { stressRun("nearest-32 storage", 32, 0, IO_ERR); }
static void stressNearest32d(){ stressRun("nearest-32 decode", 32, 0, DECODE_ERR); }
static void stressRegion()    { stressRun("whole-region storage", 0, 1, IO_ERR); }
static void stressRegionD()   { stressRun("whole-region decode", 0, 1, DECODE_ERR); }

// Region repaired after a long outage: all failed chunks must come back, quickly, without a storm.
static void stressRepair() {
  newWorld(1024); unloadAll();
  g_rf.on = false; g_test_read_hook = multiReadHook;
  g_fset.clear(); g_fset_status = IO_ERR; g_fset_hits = 0; g_read_calls = 0;
  const Pos pc = playerChunk();
  const int32_t rx = worldRegionCoord(gxOf(pc.cx)), rz = worldRegionCoord(gzOf(pc.cz));
  for (int cz = 0; cz < active_cols_xz; ++cz) for (int cx = 0; cx < active_cols_xz; ++cx)
    for (int sy = 0; sy < active_sub_y; ++sy)
      if (worldRegionCoord(gxOf(cx)) == rx && worldRegionCoord(gzOf(cz)) == rz) g_fset.push_back({gxOf(cx), sy, gzOf(cz)});
  tick(900);                                            // 90 s with the whole region unreadable
  const unsigned hitsDown = g_fset_hits;
  CHECK(g_world_retry.fail_count == (int)g_fset.size());
  const int nFail = (int)g_fset.size();
  g_fset.clear();                                       // repaired
  int ticks = 0;
  while (g_world_retry.fail_count > 0 && ticks < 2000) { tick(1); ++ticks; }
  std::fprintf(stderr, "[T]   region of %d chunks: %u failed reads in 90 s outage; after repair all resident in %d ticks (%.1f s), pool free=%d\n",
               nFail, hitsDown, ticks, ticks * 0.1, poolFreeCount());
  CHECK(g_world_retry.fail_count == 0);
  CHECK(countResident() == totalSub());
  CHECK(ticks <= 400);                                  // <= 30 s interval + drain
  CHECK(hitsDown <= (unsigned)nFail + 10U);             // one discovery read per chunk, then only slow retries (not thousands)
}
// Many columns with a failing flush: one save attempt each per 30 s block, never a storm, clean victims still go.
static void stressVictims() {
  newWorld(0); tick(100);
  CHECK(countResident() == totalSub());
  const Pos p = playerChunk();
  int dirtied = 0;
  for (int cz = 0; cz < active_cols_xz && dirtied < 12; ++cz) for (int cx = 0; cx < active_cols_xz && dirtied < 12; ++cx) {
    if (cx == p.cx && cz == p.cz) continue;
    for (int sy = 0; sy < active_sub_y; ++sy) if ((getRingColumn(cx, cz).nonempty_mask >> sy) & 1U) {
      if (worldSetVoxel(cx * 8, sy * 8, cz * 8, BLOCK_STONE, false)) { ++dirtied; break; }
    }
  }
  g_sf_all = true; g_sf_hits = 0;
  unsigned ok = 0;
  for (int i = 0; i < 100; ++i) {                      // 10 s of eviction pressure
    g_now += 100;
    if (evictFarthestSubChunk(p.cx, p.sy, p.cz, -1, "test", "stream")) ++ok;
  }
  std::fprintf(stderr, "[T]   dirty columns=%d save attempts in 10 s=%u evictions ok=%u blocked=%u\n",
               dirtied, g_sf_hits, ok, g_stream_stats.evict_blocked);
  CHECK(dirtied >= 8);
  CHECK(g_sf_hits <= (unsigned)dirtied);                // each failing column tried at most once per block
  CHECK(ok > 0);                                        // clean victims were still evicted around them
  g_sf_all = false;
}

static int recountFailBits() {
  int n = 0;
  for (int rz = 0; rz < active_cols_xz; ++rz) for (int rx = 0; rx < active_cols_xz; ++rx)
    for (int sy = 0; sy < 4; ++sy) if ((world_fail[rz * active_cols_xz + rx] >> sy) & 1U) ++n;
  return n;
}
static void faultColumns(const std::vector<std::pair<int,int>>& ringCols) {
  g_fset.clear();
  for (auto& c : ringCols) for (int sy = 0; sy < active_sub_y; ++sy) g_fset.push_back({gxOf(c.first), sy, gzOf(c.second)});
}
// Mass recovery: 32 / 64 failed chunks become readable at once. Work per tick must stay bounded and a
// healthy chunk requested mid-recovery must not wait for the recovery to finish.
static void burstRecovery(int cols) {
  newWorld(1024); unloadAll();
  g_rf.on = false; g_test_read_hook = multiReadHook; g_fset_status = IO_ERR; g_fset_hits = 0;
  const Pos pc = playerChunk();
  std::vector<std::pair<int,int>> rc;
  for (int cz = 0; cz < active_cols_xz && (int)rc.size() < cols; ++cz) for (int cx = 0; cx < active_cols_xz && (int)rc.size() < cols; ++cx)
    if (!(cx == pc.cx && cz == pc.cz)) rc.push_back({cx, cz});
  faultColumns(rc);                                      // cols * active_sub_y failing chunks
  tick(900);
  const int nFail = (int)g_fset.size();
  CHECK(g_world_retry.fail_count == nFail && recountFailBits() == nFail);
  // Pick a far healthy chunk to request during recovery.
  int hcx = -1, hsy = 0, hcz = -1;
  for (int cz = active_cols_xz - 1; cz >= 0 && hcx < 0; --cz) for (int cx = active_cols_xz - 1; cx >= 0 && hcx < 0; --cx)
    if (!inFaultSet(gxOf(cx), 0, gzOf(cz)) && residentGlobal(gxOf(cx), 0, gzOf(cz))) { hcx = cx; hcz = cz; }
  CHECK(hcx >= 0);
  g_fset.clear();                                        // repaired
  CHECK(unloadSubChunk(hcx, 0, hcz));
  g_now += 31000;                                        // let the (backed-off) retry lane be due
  int maxRetryPerTick = 0, healthyAt = -1, ticks = 0, maxLoadsPerTick = 0;
  while (g_world_retry.fail_count > 0 && ticks < 2000) {
    const uint32_t r0 = g_stream_stats.steps_retry, h0 = g_stream_stats.steps_healthy;
    tick(1); ++ticks;
    maxRetryPerTick = std::max<int>(maxRetryPerTick, (int)(g_stream_stats.steps_retry - r0));
    maxLoadsPerTick = std::max<int>(maxLoadsPerTick, (int)(g_stream_stats.steps_retry - r0 + g_stream_stats.steps_healthy - h0));
    if (healthyAt < 0 && residentGlobal(gxOf(hcx), 0, gzOf(hcz))) healthyAt = ticks;
  }
  std::fprintf(stderr, "[T]   %d failed chunks repaired together: all back in %d ticks (%.1f s); max retries/tick=%d, max load attempts/tick=%d; healthy chunk requested at repair loaded on tick %d\n",
               nFail, ticks, ticks * 0.1, maxRetryPerTick, maxLoadsPerTick, healthyAt);
  CHECK(g_world_retry.fail_count == 0 && recountFailBits() == 0);
  CHECK(countResident() == totalSub());
  CHECK(maxRetryPerTick <= 2);                           // retry lane capped at half of a 4-step tick
  CHECK(maxLoadsPerTick <= 4);
  CHECK(healthyAt >= 1 && healthyAt <= 2);               // healthy loads are not held up by recovery
}
static void burstRecovery32() { burstRecovery(8); }   // 8 columns x 4 = 32 chunks
static void burstRecovery64() { burstRecovery(16); }  // 16 columns x 4 = 64 chunks

// Several consecutive window shifts, in X and Z at once, with failing chunks inside, on the edges, and
// in the columns being replaced. Bookkeeping must stay exact and no failing chunk may be forgotten.
static void multiShift() {
  newWorld(1024); unloadAll();
  g_rf.on = false; g_test_read_hook = multiReadHook; g_fset_status = IO_ERR; g_fset_hits = 0;
  const int n = active_cols_xz;
  faultColumns({{0,0},{1,0},{0,1},{2,2},{3,1},{n-1,n-1},{n-1,2},{2,n-1}});
  tick(100);
  CHECK(g_world_retry.fail_count == (int)g_fset.size() && recountFailBits() == g_world_retry.fail_count);
  const int shifts[4][2] = {{+1,+1},{-1,+1},{+1,-1},{-1,-1}};
  for (auto& sh : shifts) {
    const bool ok = shiftWorldRing(sh[0], sh[1]);
    CHECK(ok);
    if (!ok) return;
    player.x -= CHUNK_W * sh[0]; player.z -= CHUNK_W * sh[1];
    tick(60);
    // Bookkeeping must equal the failing chunks that are still inside the window...
    int inWindow = 0;
    for (const Key& k : g_fset) {
      const int cx = k.gx - (stream_offset_x >> 3), cz = k.gz - (stream_offset_z >> 3);
      if ((unsigned)cx < (unsigned)n && (unsigned)cz < (unsigned)n) { ++inWindow; CHECK(!residentGlobal(k.gx, k.sy, k.gz)); }
    }
    CHECK(g_world_retry.fail_count == inWindow && recountFailBits() == g_world_retry.fail_count);
    // ...and every healthy chunk of the shifted window must be resident (incoming columns included).
    int healthyMissing = 0;
    for (int cz = 0; cz < n; ++cz) for (int cx = 0; cx < n; ++cx) for (int sy = 0; sy < active_sub_y; ++sy)
      if (!inFaultSet(gxOf(cx), sy, gzOf(cz)) && !residentGlobal(gxOf(cx), sy, gzOf(cz))) ++healthyMissing;
    std::fprintf(stderr, "[T]   shift (%+d,%+d): failing in window=%d tracked=%d healthy missing=%d\n", sh[0], sh[1], inWindow, (int)g_world_retry.fail_count, healthyMissing);
    CHECK(healthyMissing == 0);
  }
  g_fset.clear(); g_now += 31000;                       // repair: everything must come back
  tick(300);
  CHECK(g_world_retry.fail_count == 0 && recountFailBits() == 0);
  CHECK(countResident() == totalSub());
}

int main() {
  struct { const char* name; void (*fn)(); } scenarios[] = {
    {"failing chunk in a full world: no evictions of healthy chunks", failureInLoadedWorld},
    {"decode error: bounded retries, clean regeneration, no flash writes", decodeError},
    {"real undecodable record on flash (no hook): regenerate clean, replaced by next save", realCorruptRecord},
    {"storage error: backoff, no regeneration, recovers after repair", storageError},
    {"repaired record loads; a fresh failure restarts the count", repairAndRefail},
    {"failure bookkeeping survives a ring shift", ringShift},
    {"retry steps setting: 0 disables the retry lane", retrySetting},
    {"low heap with pool allocated: no eviction, loads paused", heapLow},
    {"soft-low heap: swap mode keeps loading, 1 per tick", heapSoft},
    {"failed victim save: no retry storm, next victim used", victimSaveFailure},
    {"pool exhaustion still evicts and keeps the edit reserve", poolExhaustion},
    {"prepared ring shift: the outgoing edge is saved ahead, the shift saves nothing", edgePresave},
    {"stress: 8 nearest chunks fail (storage)", stressNearest8},
    {"stress: 16 nearest chunks fail (storage)", stressNearest16},
    {"stress: 32 nearest chunks fail (storage)", stressNearest32},
    {"stress: 32 nearest chunks fail (decode)", stressNearest32d},
    {"stress: whole player region file fails (storage)", stressRegion},
    {"stress: whole player region file fails (decode)", stressRegionD},
    {"stress: damaged region repaired after 90 s outage recovers fast", stressRepair},
    {"stress: 12 columns with failing flushes: bounded save attempts", stressVictims},
    {"burst recovery: 32 failed chunks readable at once", burstRecovery32},
    {"burst recovery: 64 failed chunks readable at once", burstRecovery64},
    {"four consecutive X+Z ring shifts with failing chunks everywhere", multiShift},
  };
  int failedScenarios = 0;
  for (auto& s : scenarios) {
    const int before = g_failures;
    std::fprintf(stderr, "[T] %s\n", s.name);
    s.fn();
    const bool ok = g_failures == before;
    if (!ok) ++failedScenarios;
    std::fprintf(stderr, "[T] -> %s\n", ok ? "PASS" : "FAIL");
  }
  std::fprintf(stderr, "[T] streaming failure tests: %s (%d failed checks, %d failed scenarios)\n",
               g_failures ? "FAIL" : "PASS", g_failures, failedScenarios);
  return g_failures ? 1 : 0;
}
