// V63fn: terrain generation jobs (the ESP32's worker core), driven by hand on the host.
//   g++ -std=c++17 -O1 tests/cpp/gen_jobs_test.cpp -o gen_jobs_test -lm && (cd /tmp && ./gen_jobs_test > /dev/null)
// Run from a scratch directory (it creates and wipes ./saves). Results go to stderr with a "[G]" prefix.
//   1. With the worker: the streaming tick queues generation outside the player's body, never more than the queue,
//      keeps those sub-chunks LOADING, commits finished jobs on the next tick, and ends with the same world (voxel by
//      voxel) and the same pool accounting as fully inline generation.
//   2. A ring shift while jobs are queued or done: results for chunks that left are dropped, nothing stays LOADING,
//      no pool slot leaks.
//   3. A new world while jobs are pending: the epoch drops every old result.
//   4. A chunk that is queued again (it left the window and came back) joins its existing job.
//   5. A real second thread as the worker (as on the ESP32's other core): same world as inline, 3 rounds.
#define MINESPCLONE_TEST_HOOKS 1
#define MINESPCLONE_GEN_JOBS 1
#include "../../desktop/native_platform.h"
#include "../../firmware/minespclone/engine.h"
#include <vector>
#include <thread>
#include <atomic>

static int g_fail = 0;
#define CHECK(c) do { if (!(c)) { ++g_fail; std::fprintf(stderr, "[G]   CHECK FAILED line %d: %s\n", __LINE__, #c); } } while (0)

static uint32_t g_now = 1000000;
static uint32_t nowHook() { return g_now; }
static uint32_t heapHook() { return 512u * 1024u * 1024u; }

static void newWorld() {
  g_test_now_hook = nullptr; g_test_heap_hook = nullptr;
  std::filesystem::remove_all("saves"); std::filesystem::create_directories("saves");
  regionstore::invalidateCache();
  setDefaultConfig(); cfg.max_pool_slots = 0;
  res_features = (uint8_t)(RES_F_ALL & ~RES_F_BURIED);   // V64cg: these checks stream the whole window, buried ground too
  initTexturesAndPalette(); fs_ready = true;
  CHECK(initNewWorld());
  g_now = 1000000; g_test_now_hook = nowHook; g_test_heap_hook = heapHook;
}
static int count(SubChunkResidency r) {
  int n = 0;
  for (int cz = 0; cz < active_cols_xz; ++cz) for (int cx = 0; cx < active_cols_xz; ++cx)
    for (int sy = 0; sy < active_sub_y; ++sy) n += chunkSubChunkResidency(getRingColumn(cx, cz), sy) == r;
  return n;
}
static int total() { return active_cols_xz * active_cols_xz * active_sub_y; }
static void tick(bool worker) {
  g_now += 50;
  update3DChunkStreamingTick(4, "physics", 0);
  if (worker) while (genJobRunOne()) {}
}
static std::vector<uint8_t> snapshot() {   // every voxel of the window, in window coordinates
  std::vector<uint8_t> v;
  for (int y = 0; y < active_world_h; ++y) for (int z = 0; z < active_world_d; ++z) for (int x = 0; x < active_world_w; ++x)
    v.push_back(worldGetVoxel(x, y, z));
  return v;
}
static bool poolConsistent() {   // every DATA sub-chunk holds one slot (and a half when not packed); free + used = capacity
  int used = 0, halves = 0;
  for (int cz = 0; cz < active_cols_xz; ++cz) for (int cx = 0; cx < active_cols_xz; ++cx) {
    const ChunkColumn &c = getRingColumn(cx, cz);
    for (int sy = 0; sy < active_sub_y; ++sy) {
      const bool data = chunkSubChunkResidency(c, sy) == SUBCHUNK_RESIDENT_DATA;
      if (data != (((c.nonempty_mask >> sy) & 1U) != 0)) return false;
      used += data;
      if (data && subchunk_pool[c.slot_idx[sy]].hi) ++halves;
    }
  }
  return halves == (int)pool_halves_used && used + poolSplitSlots() + poolFreeCount() == active_pool_slots;
}
static void unloadAll() {
  for (int cz = 0; cz < active_cols_xz; ++cz) for (int cx = 0; cx < active_cols_xz; ++cx)
    for (int sy = 0; sy < active_sub_y; ++sy) unloadSubChunk(cx, sy, cz);
}

int main() {
  // ---- reference: inline generation -------------------------------------------------------------------------------
  newWorld(); world_gen_async = false;
  for (int i = 0; i < 400 && count(SUBCHUNK_UNLOADED); ++i) tick(false);
  CHECK(count(SUBCHUNK_UNLOADED) == 0 && count(SUBCHUNK_LOADING) == 0);
  const std::vector<uint8_t> ref = snapshot();
  const int refFree = poolFreeHalves();   // packed slots: compare free space in half slots

  // ---- 1. the same world through the worker ----------------------------------------------------------------------
  newWorld(); world_gen_async = true; gen_stats = GenStats{};
  unloadAll();                                   // everything generated again, now through the queue
  update3DChunkStreamingTick(64, "physics", 0);           // no worker run: the queue fills, the rest waits
  CHECK(count(SUBCHUNK_LOADING) == GEN_JOB_COUNT && genJobsBusy() == GEN_JOB_COUNT && genQueueFull());
  CHECK(count(SUBCHUNK_UNLOADED) > 0 && gen_stats.queued == (uint32_t)GEN_JOB_COUNT);
  { const int loading = count(SUBCHUNK_LOADING); update3DChunkStreamingTick(64, "physics", 0);   // still full: nothing new
    CHECK(count(SUBCHUNK_LOADING) == loading && gen_stats.queued == (uint32_t)GEN_JOB_COUNT); }
  int ticks = 0;
  for (; ticks < 2000 && (count(SUBCHUNK_UNLOADED) || count(SUBCHUNK_LOADING) || genJobsBusy()); ++ticks) {
    tick(true);
    CHECK(count(SUBCHUNK_LOADING) <= GEN_JOB_COUNT);
  }
  CHECK(count(SUBCHUNK_UNLOADED) == 0 && count(SUBCHUNK_LOADING) == 0 && genJobsBusy() == 0);
  CHECK(snapshot() == ref);
  CHECK(poolFreeHalves() == refFree && poolConsistent());
  CHECK(gen_stats.committed > 0 && gen_stats.stale == 0);
  std::fprintf(stderr, "[G] worker world: %d ticks, queued %u, committed %u, %d sub-chunks, free half slots %d (inline %d)\n",
               ticks, (unsigned)gen_stats.queued, (unsigned)gen_stats.committed, total(), poolFreeHalves(), refFree);

  // ---- 2. ring shift with jobs in flight -------------------------------------------------------------------------
  gen_stats = GenStats{};
  unloadAll();
  update3DChunkStreamingTick(64, "physics", 0);           // 4 queued
  genJobRunOne(); genJobRunOne();                         // 2 done, 2 still pending
  CHECK(shiftWorldRing(+1, 0)); CHECK(shiftWorldRing(+1, 0)); CHECK(shiftWorldRing(0, +1));
  for (ticks = 0; ticks < 2000 && (count(SUBCHUNK_UNLOADED) || count(SUBCHUNK_LOADING) || genJobsBusy()); ++ticks) tick(true);
  CHECK(count(SUBCHUNK_UNLOADED) == 0 && count(SUBCHUNK_LOADING) == 0 && genJobsBusy() == 0 && poolConsistent());
  std::fprintf(stderr, "[G] shift: %d ticks, committed %u, stale %u\n", ticks, (unsigned)gen_stats.committed, (unsigned)gen_stats.stale);
  {   // the shifted window equals an inline-generated one at the same place
    const int32_t ox = stream_offset_x, oz = stream_offset_z; const std::vector<uint8_t> viaWorker = snapshot();
    world_gen_async = false; unloadAll();
    for (int i = 0; i < 400 && count(SUBCHUNK_UNLOADED); ++i) tick(false);
    CHECK(stream_offset_x == ox && stream_offset_z == oz && snapshot() == viaWorker);
    world_gen_async = true;
  }

  // ---- 3. a new world drops every old job ------------------------------------------------------------------------
  unloadAll();
  update3DChunkStreamingTick(64, "physics", 0);
  CHECK(genJobsBusy() == GEN_JOB_COUNT);
  const uint32_t epoch = gen_epoch;
  newWorld();
  CHECK(gen_epoch != epoch && genJobsBusy() == 0);
  CHECK(!genJobRunOne());                                 // nothing left to run

  // ---- 4. a chunk queued again joins its job ---------------------------------------------------------------------
  gen_stats = GenStats{};
  unloadAll();
  update3DChunkStreamingTick(64, "physics", 0);
  int qi = -1; for (int i = 0; i < GEN_JOB_COUNT; ++i) if (gen_jobs[i].state == GEN_PENDING) { qi = i; break; }
  CHECK(qi >= 0);
  if (qi >= 0) {
    const GenJob j = gen_jobs[qi];
    const int cx = (int)(j.gx - (stream_offset_x >> 3)), cz = (int)(j.gz - (stream_offset_z >> 3));
    chunkSetSubChunkResidency(getRingColumn(cx, cz), j.sy, SUBCHUNK_UNLOADED);   // as if it left and came back
    CHECK(genJobSubmit(j.gx, j.sy, j.gz, "physics") && gen_stats.reused == 1 && genJobsBusy() == GEN_JOB_COUNT);
    while (genJobRunOne()) {}
    update3DChunkStreamingTick(0, "physics", 0);          // commit only
    CHECK(chunkSubChunkIsResident(getRingColumn(cx, cz), j.sy) && poolConsistent());
  }
  // ---- 5. a real worker thread ------------------------------------------------------------------------------------
  for (int round = 0; round < 3; ++round) {
    newWorld(); world_gen_async = false; unloadAll();
    for (int i = 0; i < 400 && count(SUBCHUNK_UNLOADED); ++i) tick(false);
    const std::vector<uint8_t> inl = snapshot();
    world_gen_async = true; unloadAll();
    std::atomic<bool> stop{false};
    std::thread worker([&] { while (!stop.load()) { if (!genJobRunOne()) std::this_thread::yield(); } });
    int t = 0;
    for (; t < 200000 && (count(SUBCHUNK_UNLOADED) || count(SUBCHUNK_LOADING) || genJobsBusy()); ++t) {
      g_now += 50; update3DChunkStreamingTick(4, "physics", 0);
      if (round == 1 && t == 3) { CHECK(shiftWorldRing(-1, 0)); }   // a shift while the thread works
    }
    stop = true; worker.join();
    CHECK(count(SUBCHUNK_UNLOADED) == 0 && count(SUBCHUNK_LOADING) == 0 && poolConsistent());
    if (round != 1) CHECK(snapshot() == inl);
    std::fprintf(stderr, "[G] thread round %d: %d ticks\n", round, t);
  }
  // The ESP8266 path is untouched: no worker, no queue.
  world_gen_async = false; unloadAll(); gen_stats = GenStats{};
  update3DChunkStreamingTick(4, "physics", 0);
  CHECK(gen_stats.queued == 0 && count(SUBCHUNK_LOADING) == 0);

  std::fprintf(stderr, "[G] generation jobs: %s (%d failed checks)\n", g_fail ? "FAIL" : "PASS", g_fail);
  return g_fail ? 1 : 0;
}
