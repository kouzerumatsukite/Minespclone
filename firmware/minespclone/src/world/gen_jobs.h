#pragma once
// Part of world.h (Refactor v2 Phase 4): LoadResult, commit of generated chunks, terrain generation jobs. Included only from world.h, in order.
// Generate or load exactly one 8x8x8 subchunk. State transitions are:
// UNLOADED -> LOADING -> RESIDENT_EMPTY / RESIDENT_DATA.
// Any failed attempt returns to UNLOADED so the scheduler can retry later.
// Why a single-subchunk load did or did not complete. Only LOAD_POOL_FULL may trigger eviction.
enum LoadResult : uint8_t {
  LOAD_OK = 0,        // resident (data or known-empty)
  LOAD_BUSY,          // already LOADING; nothing changed
  LOAD_POOL_FULL,     // an occupied slab needs a slot and none is free above the edit reserve
  LOAD_STORAGE_ERROR, // flash read / I-O failure: back off and retry, never regenerate
  LOAD_DECODE_ERROR,  // checksum-valid but undecodable record: back off, then regenerate clean
  LOAD_GEN_FAILED,    // generator reported failure: back off and retry
  LOAD_QUEUED         // Generation handed to the worker; stays LOADING until worldGenCommit() finishes it
};

// Generate or load exactly one 8x8x8 subchunk. State transitions are:
// UNLOADED -> LOADING -> RESIDENT_EMPTY / RESIDENT_DATA.
// Any failed attempt returns to UNLOADED so the scheduler can retry later.
// While a new world's spawn area is preloaded, the slot's stored region files (the world being replaced) are
// ignored, so they can stay on flash until the new world is ready; a failed New World leaves the old save intact.
// Put a generated sub-chunk (pyramid already built) into the window: a pool slot if it holds blocks, otherwise
// known-empty. Shared by the inline generator and the worker's results.
static LoadResult worldCommitGenerated(ChunkColumn &col, int cx, int sy, int cz, int32_t gx, int32_t gz,
                                       const RawSubChunk &staged, const char *request_source, uint32_t loadStarted) {
  (void)cx; (void)cz;
  const int32_t rx=worldRegionCoord(gx),rz=worldRegionCoord(gz);
  if(staged.l3){
    if(!chunkTakeRecord(col,sy,staged.voxels,RESERVED_EDIT_SLOTS)){
      chunkSetSubChunkResidency(col, sy, SUBCHUNK_UNLOADED);
      platformLog("[chunk] generation deferred %ld,%d,%ld reason=pool-reserve free=%d\n",(long)gx,sy,(long)gz,poolFreeCount());return LOAD_POOL_FULL;
    }
    const PoolSlot slot=chunkInline(col,sy)?INVALID_SLOT:chunkSlot(col,sy);chunkSetNonempty(col,sy,true);
    chunkSetSubChunkResidency(col, sy, SUBCHUNK_RESIDENT_DATA);
    const bool recent_reload = worldPoolDiagRecordLoad(gx, sy, gz);
    worldPoolRecordPhysicsRequest(slot, request_source);
    resSlotLoaded(slot);   // R4
    platformLog("[chunk] generated %ld,%d,%ld region %ld,%ld source=%s recent_reload=%u in %lu us\n",
      (long)gx,sy,(long)gz,(long)rx,(long)rz,request_source,recent_reload ? 1U : 0U,
      (unsigned long)(platformMicros()-loadStarted));
    worldLogSlotEvent("generated",gx,sy,gz,rx,rz,slot);
#if MINESPCLONE_FLASH_CACHE
    flashTierAfterLoad(col,sy);
#endif
  } else {
    chunkSlot(col,sy)=INVALID_SLOT; chunkSetBinaryTag(col,sy,0);
    chunkSetNonempty(col,sy,false);
    chunkSetSubChunkResidency(col, sy, SUBCHUNK_RESIDENT_EMPTY);
    worldPoolDiagRecordLoad(gx, sy, gz);
    platformLog("[chunk] generated-empty %ld,%d,%ld region %ld,%ld source=%s in %lu us\n",
      (long)gx,sy,(long)gz,(long)rx,(long)rz,request_source,(unsigned long)(platformMicros()-loadStarted));
  }
  return LOAD_OK;
}

// ---- Generation jobs (a worker on another core) -------------------------------------------------------------
// The streaming tick reads stored chunks itself (flash access stalls both cores' caches anyway) and hands terrain
// generation, which is pure CPU work, to a worker: the sub-chunk stays LOADING, a job (global coordinates + world
// epoch) is queued, the worker generates into the job's own SubChunk, and the next streaming tick commits finished
// jobs (pool slot, residency, logs) on the render core. The worker never touches the window, the pool or the files.
// Stale results are dropped: another world (epoch), a chunk that left the window, or one already resident. A result
// for a chunk that left and came back (UNLOADED again) is used directly. Jobs exist only where a worker can run
// (ESP32; host tests drive genJobRunOne() themselves); the ESP8266 keeps generating inline.
#if MINESPCLONE_GEN_JOBS
enum GenJobState : uint8_t { GEN_FREE = 0, GEN_PENDING, GEN_RUNNING, GEN_DONE };
struct GenJob {
  volatile uint8_t state; bool ok; int8_t sy; int32_t gx, gz; uint32_t epoch, queued_us; const char *source;
  RawSubChunk staged;
};
static const int GEN_JOB_COUNT = 4;
static GenJob gen_jobs[GEN_JOB_COUNT];
static volatile uint32_t gen_epoch = 1;
static bool world_gen_async = false;        // a worker runs (set by the platform when it starts one)
static bool world_gen_async_now = false;    // the current streaming tick may queue (only update3DChunkStreamingTick)
static void (*world_gen_wake)() = nullptr;  // tells the worker there is work
struct GenStats { uint32_t queued, reused, committed, stale, worker_us, worker_max_us, wait_max_us; };
static GenStats gen_stats = {};
static inline void genBarrier() { __sync_synchronize(); }
static int genJobFind(int32_t gx, int sy, int32_t gz) {
  for (int i = 0; i < GEN_JOB_COUNT; ++i) {
    const GenJob &j = gen_jobs[i];
    if (j.state != GEN_FREE && j.epoch == gen_epoch && j.gx == gx && j.sy == sy && j.gz == gz) return i;
  }
  return -1;
}
static bool genQueueFull() {
  for (int i = 0; i < GEN_JOB_COUNT; ++i) if (gen_jobs[i].state == GEN_FREE) return false;
  return true;
}
static int genJobsBusy() { int n = 0; for (int i = 0; i < GEN_JOB_COUNT; ++i) n += gen_jobs[i].state != GEN_FREE; return n; }
// Render core: queue one sub-chunk (or join a job already queued for it).
static bool genJobSubmit(int32_t gx, int sy, int32_t gz, const char *source) {
  if (genJobFind(gx, sy, gz) >= 0) { ++gen_stats.reused; return true; }
  for (int i = 0; i < GEN_JOB_COUNT; ++i) {
    GenJob &j = gen_jobs[i];
    if (j.state != GEN_FREE) continue;
    j.gx = gx; j.sy = (int8_t)sy; j.gz = gz; j.epoch = gen_epoch; j.source = source; j.ok = false;
    j.queued_us = platformMicros();
    genBarrier(); j.state = GEN_PENDING; genBarrier();
    ++gen_stats.queued;
    if (world_gen_wake) world_gen_wake();
    return true;
  }
  return false;
}
// Worker: generate one pending job. Reads only the generator's inputs (seed, preset, world height), which do not
// change while a world runs; a new world bumps the epoch first and waits for a running job (worldGenJobsReset).
static bool genJobRunOne() {
  for (int i = 0; i < GEN_JOB_COUNT; ++i) {
    GenJob &j = gen_jobs[i];
    if (j.state != GEN_PENDING) continue;
    j.state = GEN_RUNNING; genBarrier();
    const uint32_t t0 = platformMicros();
    memset(&j.staged, 0, sizeof j.staged);
    RawSubChunk *sc = &j.staged;
    j.ok = generateSubchunk((int)(j.gx * 8), (int)(j.gz * 8), j.sy, active_world_h,
      [&](int x,int y,int z,uint8_t b){subchunkSetVoxelRaw(sc,x,y&7,z,b);return true;},
      [&](int x,int y,int z){return subchunkGetVoxel(sc,x,y&7,z);} );
    if (j.ok) subchunkRebuildPyramid(sc);
    const uint32_t us = platformMicros() - t0;
    gen_stats.worker_us += us; if (us > gen_stats.worker_max_us) gen_stats.worker_max_us = us;
    genBarrier(); j.state = GEN_DONE; genBarrier();
    return true;
  }
  return false;
}
// A new or reloaded world: forget every job (results of the old world must never land in the new one).
static void worldGenJobsReset() {
  ++gen_epoch; genBarrier();
  const uint32_t t0 = platformMicros();
  for (;;) {
    bool running = false;
    for (int i = 0; i < GEN_JOB_COUNT; ++i) running |= gen_jobs[i].state == GEN_RUNNING;
    if (!running || (uint32_t)(platformMicros() - t0) > 200000UL) break;   // a job takes a few ms
    platformYield();
  }
  for (int i = 0; i < GEN_JOB_COUNT; ++i) gen_jobs[i].state = GEN_FREE;
  genBarrier();
}
static void worldGenStatsReport() {
  if (world_gen_async)
    platformSerialPrintf("[STREAM] worker gen queued=%lu reused=%lu committed=%lu stale=%lu busy=%d | worker %lu ms total, max %lu us | queue-to-commit max %lu us\n",
      (unsigned long)gen_stats.queued, (unsigned long)gen_stats.reused, (unsigned long)gen_stats.committed, (unsigned long)gen_stats.stale,
      genJobsBusy(), (unsigned long)(gen_stats.worker_us / 1000UL), (unsigned long)gen_stats.worker_max_us, (unsigned long)gen_stats.wait_max_us);
}
// Render core, start of a streaming tick: put finished jobs into the window.
static void worldGenCommit(const char *source) {
  for (int i = 0; i < GEN_JOB_COUNT; ++i) {
    GenJob &j = gen_jobs[i];
    if (j.state != GEN_DONE) continue;
    genBarrier();
    const int cx = (int)(j.gx - (stream_offset_x >> 3)), cz = (int)(j.gz - (stream_offset_z >> 3)), sy = j.sy;
    bool used = false;
    if (j.epoch == gen_epoch && (unsigned)cx < (unsigned)active_cols_xz && (unsigned)cz < (unsigned)active_cols_xz &&
        (unsigned)sy < (unsigned)active_sub_y) {
      ChunkColumn &col = getRingColumn(cx, cz);
      const SubChunkResidency r = chunkSubChunkResidency(col, sy);
      if (r == SUBCHUNK_LOADING || r == SUBCHUNK_UNLOADED) {
        used = true;
        const uint32_t wait = platformMicros() - j.queued_us;
        if (wait > gen_stats.wait_max_us) gen_stats.wait_max_us = wait;
        if (!j.ok) {
          chunkSetSubChunkResidency(col, sy, SUBCHUNK_UNLOADED);
          STREAM_STAT(load_fail_gen); chunkFailSet(cx, sy, cz);
          platformLog("[chunk] generation failed %ld,%d,%ld (worker)\n", (long)j.gx, sy, (long)j.gz);
        } else {
          chunkSetSubChunkResidency(col, sy, SUBCHUNK_LOADING);
          if (worldCommitGenerated(col, cx, sy, cz, j.gx, j.gz, j.staged, j.source ? j.source : source, j.queued_us) == LOAD_OK) {
            chunkFailClear(cx, sy, cz); ++gen_stats.committed;
          }
        }
      }
    }
    if (!used) ++gen_stats.stale;
    genBarrier(); j.state = GEN_FREE;
  }
}
#endif

