#pragma once
// Part of world.h (Refactor v2 Phase 4): single-chunk load, eviction, stream order, streaming tick. Included only from world.h, in order.
static bool world_ignore_stored_regions = false;
#ifdef MINESPCLONE_R55_LIVE_BATCH
#include "r55_live_batch.h"
#define R55_LIVE_PARAM , R55LiveRecord* prefetched
#define R55_LIVE_DEFAULT , R55LiveRecord* prefetched=nullptr
#define R55_LIVE_ARG , prefetched
#else
#define R55_LIVE_PARAM
#define R55_LIVE_DEFAULT
#define R55_LIVE_ARG
#endif
static LoadResult loadSubChunkResultImpl(int cx, int sy, int cz, const char *request_source R55_LIVE_PARAM);
static LoadResult loadSubChunkResult(int cx, int sy, int cz, const char *request_source = "stream" R55_LIVE_DEFAULT) {
#ifdef MINESPCLONE_STREAM_STATS_ON
  g_probe_heap_before = worldFreeHeap();
  const LoadResult r = loadSubChunkResultImpl(cx, sy, cz, request_source R55_LIVE_ARG);
  worldLoadProbe();
  return r;
#else
  return loadSubChunkResultImpl(cx, sy, cz, request_source R55_LIVE_ARG);
#endif
}
static LoadResult loadSubChunkResultImpl(int cx, int sy, int cz, const char *request_source R55_LIVE_PARAM) {
  ChunkColumn &col = getRingColumn(cx, cz);
  const SubChunkResidency prior = chunkSubChunkResidency(col, sy);
  if (prior == SUBCHUNK_RESIDENT_EMPTY || prior == SUBCHUNK_RESIDENT_DATA) return LOAD_OK;
  if (prior == SUBCHUNK_LOADING) return LOAD_BUSY;
  chunkSetSubChunkResidency(col, sy, SUBCHUNK_LOADING);

  const int32_t gx=(stream_offset_x>>3)+cx,gz=(stream_offset_z>>3)+cz;
  const int32_t rx=worldRegionCoord(gx),rz=worldRegionCoord(gz);
  if (!world_ignore_stored_regions) worldLogRegionAccess(gx,gz,sy);
  const uint32_t loadStarted=platformMicros();
  regionstore::ScanInfo scanInfo={};
  if (fs_ready && !world_ignore_stored_regions) {
    uint8_t raw[256];int status;
#ifdef MINESPCLONE_R55_LIVE_BATCH
    if(prefetched){
      status=prefetched->status;scanInfo=prefetched->info;
      if(status==regionstore::SCAN_FOUND)memcpy(raw,prefetched->raw,256);
      prefetched->status=-1; ++r55_live_stats.used;
    }else
#endif
    status=readStoredSubchunk(cx,sy,cz,raw,&scanInfo);
#ifdef MINESPCLONE_STREAM_STATS_ON
    worldLoadProbe(); // right after the storage read returned (file closed, logging not yet done)
#endif
    bool regenerate=false;
    if(status==regionstore::SCAN_DECODE_ERROR){
      // Checksum-valid but undecodable. Re-read once to rule out a transient read; if it still fails
      // the record is persistently bad: regenerate clean. The regenerated slab is NOT marked dirty,
      // so the stored record stays on flash until the player edits the chunk and a save replaces it.
      STREAM_STAT(load_fail_decode);
      status=readStoredSubchunk(cx,sy,cz,raw,&scanInfo);
      if(status==regionstore::SCAN_DECODE_ERROR && cfg.world_slot<3){
        regenerate=true; STREAM_STAT(regenerations);
        platformLog("[chunk] decode failed %ld,%d,%ld region %ld,%ld; regenerating clean (stored record kept)\n",
          (long)gx,sy,(long)gz,(long)rx,(long)rz);
      } else STREAM_STAT(decode_reread_ok);
    }
    if(status<0 && !regenerate){
      STREAM_STAT(load_fail_storage);
      chunkSetSubChunkResidency(col, sy, SUBCHUNK_UNLOADED);
      chunkFailSet(cx,sy,cz);
      platformLog("[chunk] load failed %ld,%d,%ld region %ld,%ld reason=storage-read\n",(long)gx,sy,(long)gz,(long)rx,(long)rz);
      return LOAD_STORAGE_ERROR;
    }
    if(regenerate){
      // fall through to the generator below
    } else {
      chunkFailClear(cx,sy,cz); // storage readable again (or never failed)
      if(status==1){
        bool occupied=false;for(unsigned i=0;i<256;++i)if(raw[i]){occupied=true;break;}
        if(occupied){
          if(!chunkTakeRecord(col,sy,raw,RESERVED_EDIT_SLOTS)){
            chunkSetSubChunkResidency(col, sy, SUBCHUNK_UNLOADED);
            platformLog("[chunk] load deferred %ld,%d,%ld reason=pool-reserve free=%d\n",(long)gx,sy,(long)gz,poolFreeCount());return LOAD_POOL_FULL;
          }
          const PoolSlot slot=chunkInline(col,sy)?INVALID_SLOT:chunkSlot(col,sy);chunkSetNonempty(col,sy,true);
          chunkSetSubChunkResidency(col, sy, SUBCHUNK_RESIDENT_DATA);
          const bool recent_reload = worldPoolDiagRecordLoad(gx, sy, gz);
          worldPoolRecordPhysicsRequest(slot, request_source);
          resSlotLoaded(slot);   // V64e (R4)
          platformLog("[chunk] loaded %ld,%d,%ld region %ld,%ld flash %u B (raw 256 B, %s) source=%s recent_reload=%u in %lu us\n",
            (long)gx,sy,(long)gz,(long)rx,(long)rz,(unsigned)scanInfo.storedBytes,
            scanInfo.source==regionstore::SCAN_SOURCE_OVERLAY?"overlay":scanInfo.source==regionstore::SCAN_SOURCE_BACKUP?"backup":"snapshot",
            request_source, recent_reload ? 1U : 0U, (unsigned long)(platformMicros()-loadStarted));
          worldLogSlotEvent("loaded",gx,sy,gz,rx,rz,slot);
        } else {
          chunkSlot(col,sy)=INVALID_SLOT; chunkSetBinaryTag(col,sy,0);
          chunkSetNonempty(col,sy,false);
          chunkSetSubChunkResidency(col, sy, SUBCHUNK_RESIDENT_EMPTY);
          worldPoolDiagRecordLoad(gx, sy, gz);
          platformLog("[chunk] empty %ld,%d,%ld region %ld,%ld flash %u B (raw 256 B) source=%s\n",
            (long)gx,sy,(long)gz,(long)rx,(long)rz,(unsigned)scanInfo.storedBytes,request_source);
        }
        return LOAD_OK;
      }
    }
  }

  if ((res_features & RES_F_PREDICT) && resPredictEmpty(cx, sy, cz)) {   // V64c (R2): above anything the generator can place here, no stored record
    chunkSlot(col,sy)=INVALID_SLOT; chunkSetBinaryTag(col,sy,0);
    chunkSetNonempty(col,sy,false);
    chunkSetSubChunkResidency(col, sy, SUBCHUNK_RESIDENT_EMPTY);
    worldPoolDiagRecordLoad(gx, sy, gz);
    ++res_predicted;
    platformLog("[chunk] predicted-empty %ld,%d,%ld region %ld,%ld source=%s in %lu us\n",
      (long)gx,sy,(long)gz,(long)rx,(long)rz,request_source,(unsigned long)(platformMicros()-loadStarted));
    return LOAD_OK;
  }
#if MINESPCLONE_GEN_JOBS
  // V63fn: a streaming tick may hand the generation to the worker (another core). The chunks around the player's
  // body are still generated here, at once, so physics never waits on the queue for the ground it stands on.
  if (world_gen_async_now) {
    int pminx, pmaxx, pminy, pmaxy, pminz, pmaxz;
    worldPlayerProtectionBounds(pminx, pmaxx, pminy, pmaxy, pminz, pmaxz);
    if (!worldSubChunkProtectsPlayer(cx, sy, cz, pminx, pmaxx, pminy, pmaxy, pminz, pmaxz)) {
      if (genJobSubmit(gx, sy, gz, request_source)) return LOAD_QUEUED;
      chunkSetSubChunkResidency(col, sy, SUBCHUNK_UNLOADED);   // queue full: picked again later
      return LOAD_BUSY;
    }
  }
#endif
  RawSubChunk staged={};
  if(!generateSubchunk(cx*8+stream_offset_x,cz*8+stream_offset_z,sy,active_world_h,
     [&](int x,int y,int z,uint8_t b){subchunkSetVoxelRaw(&staged,x,y&7,z,b);return true;},
     [&](int x,int y,int z){return subchunkGetVoxel(&staged,x,y&7,z);} )){
    chunkSetSubChunkResidency(col, sy, SUBCHUNK_UNLOADED);
    STREAM_STAT(load_fail_gen); chunkFailSet(cx,sy,cz);
    platformLog("[chunk] generation failed %ld,%d,%ld region %ld,%ld\n",(long)gx,sy,(long)gz,(long)rx,(long)rz);return LOAD_GEN_FAILED;
  }
  subchunkRebuildPyramid(&staged);
  return worldCommitGenerated(col, cx, sy, cz, gx, gz, staged, request_source, loadStarted);
}

#undef R55_LIVE_PARAM
#undef R55_LIVE_DEFAULT
#undef R55_LIVE_ARG
// Boolean view for callers that only need success/failure (spawn preload).
static bool loadSingleSubChunk(int cx, int sy, int cz, const char *request_source = "stream") {
  return loadSubChunkResult(cx, sy, cz, request_source) == LOAD_OK;
}

// V63cp: set when the last spawn preload stopped because the pool (minus the edit reserve) was full.
static bool spawn_preload_pool_short = false;
// Set by the device layer: frees heap it holds (the PX1 log writer) so an Auto pool can grow. Returns true if it
// freed something. Called only when a spawn preload ran out of slots on an Auto pool.
static bool (*world_pool_release_hook)() = nullptr;
// V63fu: set by the device layer: heap the display will take on the first gameplay frame (grey OLED planes and stream
// buffer), so the pool leaves it free instead of the grey session eating the streaming floor (or failing to start).
static uint32_t (*world_pool_display_reserve_hook)() = nullptr;
static uint32_t pool_display_reserve = 0;   // bytes held back by the current resetPoolAndGrid (0 when no hook)

// Resolve a compact safety bubble before gameplay is allowed to start.
// The 3x3 horizontal area includes every terrain-surface subchunk sampled at
// every voxel column, the player's body band, and one subchunk below the body
// for nearby ledges/caves. Empty slabs are resolved without consuming a pool
// slot; occupied slabs must fit while preserving the edit reserve.
static bool worldPreloadSpawnArea(const char *request_source = "spawn-preload") {
  const int center_cx = ((int)floorf(player.x)) >> 3;
  const int center_cz = ((int)floorf(player.z)) >> 3;
  int body_lo = ((int)floorf(player.y)) >> 3;
  int body_hi = ((int)floorf(player.y + 1.65f)) >> 3;
  if (body_lo < 0) body_lo = 0;
  if (body_lo >= active_sub_y) body_lo = active_sub_y - 1;
  if (body_hi < 0) body_hi = 0;
  if (body_hi >= active_sub_y) body_hi = active_sub_y - 1;
  if (body_hi < body_lo) body_hi = body_lo;

  spawn_preload_pool_short = false;
  for (int i = 0; i < active_cols_xz * active_cols_xz; ++i) resSummaryStep(center_cx, center_cz);   // V64c: all at once while loading
  unsigned required_total = 0;
  unsigned loaded_data = 0;
  unsigned loaded_empty = 0;
  platformLog("[WORLD] Spawn preload begin center=%d,%d area=3x3 body_sy=%d..%d\n",
              center_cx, center_cz, body_lo, body_hi);

  // Resolve the player's own column first, then the surrounding ring.
  for (int radius = 0; radius <= 1; ++radius) {
    for (int dz = -radius; dz <= radius; ++dz) {
      for (int dx = -radius; dx <= radius; ++dx) {
        if ((dx < 0 ? -dx : dx) != radius && (dz < 0 ? -dz : dz) != radius) continue;
        const int cx = center_cx + dx;
        const int cz = center_cz + dz;
        if ((unsigned)cx >= (unsigned)active_cols_xz ||
            (unsigned)cz >= (unsigned)active_cols_xz) {
          platformLog("[WORLD] Spawn preload blocked: safety area exceeds active ring at %d,%d\n", cx, cz);
          return false;
        }

        uint16_t required_mask = 0;
        // Terrain may cross an 8-block vertical boundary inside one horizontal
        // chunk. Inspect all 64 columns so every possible ground surface slab is
        // resident before the player can walk into this column.
        bool has_water = false;
        const int base_wx = stream_offset_x + cx * CHUNK_W;
        const int base_wz = stream_offset_z + cz * CHUNK_W;
        for (int lz = 0; lz < CHUNK_W; ++lz) {
          for (int lx = 0; lx < CHUNK_W; ++lx) {
            int h = terrainHeight(base_wx + lx, base_wz + lz);
            if (h < 0) h = 0;
            if (h >= active_world_h) h = active_world_h - 1;
            required_mask |= (uint16_t)(1U << (h >> 3));
            if (cfg.world_preset != 3 && h < generatorWaterLevel()) has_water = true;
          }
        }
        if (has_water) {
          int water_y = generatorWaterLevel();
          if (water_y < 0) water_y = 0;
          if (water_y >= active_world_h) water_y = active_world_h - 1;
          required_mask |= (uint16_t)(1U << (water_y >> 3));
        }

        // New-world spawn placement scans upward for a tree or other generated
        // feature in the exact spawn column. Keep up to six blocks above its
        // terrain surface resident so that scan never mistakes unknown data for air.
        if (dx == 0 && dz == 0) {
          int spawn_h = terrainHeight(stream_offset_x + (int)floorf(player.x),
                                      stream_offset_z + (int)floorf(player.z));
          if (spawn_h < 0) spawn_h = 0;
          if (spawn_h >= active_world_h) spawn_h = active_world_h - 1;
          int feature_hi = spawn_h + 6;
          // Tall V9 landscapes may place a neighboring tree crown above our
          // own surface by more than six blocks. Resolve the center column's
          // conservative feature bound before scanning for the spawn floor.
          if (generatorVersion >= 9 && active_world_h > 32) {
            int predicted = resSummary(cx, cz).top;
            if (predicted != RES_SUM_NONE && predicted > feature_hi) feature_hi = predicted;
          }
          if (feature_hi >= active_world_h) feature_hi = active_world_h - 1;
          for (int sy = spawn_h >> 3; sy <= (feature_hi >> 3); ++sy)
            required_mask |= (uint16_t)(1U << sy);
        }

        // Collision samples the player's full height. Include the subchunk just
        // below the feet band so a nearby cave floor/step can resolve as well.
        const int support_lo = body_lo > 0 ? body_lo - 1 : 0;
        for (int sy = support_lo; sy <= body_hi; ++sy)
          required_mask |= (uint16_t)(1U << sy);

        for (int sy = 0; sy < active_sub_y; ++sy) {
          if (!(required_mask & (1U << sy))) continue;
          ++required_total;
          const SubChunkResidency before = worldSubChunkResidency(cx, sy, cz);
          if (!chunkSubChunkIsResident(getRingColumn(cx, cz), sy)) {
            const LoadResult lr = loadSubChunkResult(cx, sy, cz, request_source);
            if (lr != LOAD_OK) {
              if (lr == LOAD_POOL_FULL) spawn_preload_pool_short = true;
              const int32_t gx = (stream_offset_x >> 3) + cx;
              const int32_t gz = (stream_offset_z >> 3) + cz;
              platformLog("[WORLD] Spawn preload FAILED chunk=%ld,%d,%ld state=%u free=%d/%d; gameplay blocked\n",
                (long)gx, sy, (long)gz, (unsigned)worldSubChunkResidency(cx, sy, cz),
                poolFreeCount(), active_pool_slots);
              return false;
            }
          }
          const SubChunkResidency after = worldSubChunkResidency(cx, sy, cz);
          if (!chunkSubChunkIsResident(getRingColumn(cx, cz), sy)) {
            const int32_t gx = (stream_offset_x >> 3) + cx;
            const int32_t gz = (stream_offset_z >> 3) + cz;
            platformLog("[WORLD] Spawn preload unresolved chunk=%ld,%d,%ld before=%u after=%u; gameplay blocked\n",
              (long)gx, sy, (long)gz, (unsigned)before, (unsigned)after);
            return false;
          }
          if (after == SUBCHUNK_RESIDENT_DATA) ++loaded_data;
          else ++loaded_empty;
          if ((required_total & 3U) == 0U) platformYield();
        }
      }
    }
  }

  platformLog("[WORLD] Spawn preload READY area=3x3 resolved=%u data=%u empty=%u pool_free=%d/%d\n",
    required_total, loaded_data, loaded_empty, poolFreeCount(), active_pool_slots);
  return true;
}

// Find and evict the single farthest occupied sub-chunk from (pcx, psy, pcz)
// Returns true if a sub-chunk strictly farther than `min_keep_dist_sq` was evicted.
static bool evictFarthestSubChunk(int pcx, int psy, int pcz, int min_keep_dist_sq, const char *reason, const char *request_source) {
  int best_dist = min_keep_dist_sq;
  int best_cx = -1, best_sy = -1, best_cz = -1;
  int protect_min_x, protect_max_x, protect_min_y, protect_max_y;
  int protect_min_z, protect_max_z;
  worldPlayerProtectionBounds(protect_min_x, protect_max_x,
                              protect_min_y, protect_max_y,
                              protect_min_z, protect_max_z);
  const uint32_t now_ms = worldNowMs();   // V64d: was millis(); the same clock on the board, the test clock on the host
  chunkVictimExpire(worldNowMs());

  for (int cz = 0; cz < active_cols_xz; cz++) {
    for (int cx = 0; cx < active_cols_xz; cx++) {
      const ChunkColumn &col = getRingColumn(cx, cz);
      if (chunkColumnNonempty(col) == 0) continue;
      // A column whose flush just failed would fail again (eviction saves the whole column).
      if (chunkVictimBlocked(cx, cz)) { STREAM_STAT(victim_skips); continue; }
      for (int sy = 0; sy < active_sub_y; sy++) {
        if(chunkNonempty(col,sy)) {
          // Never evict the active collision/movement envelope or a chunk
          // physics asked for moments ago; these are the classic reload victims.
          if (worldSubChunkProtectsPlayer(cx, sy, cz,
                                          protect_min_x, protect_max_x,
                                          protect_min_y, protect_max_y,
                                          protect_min_z, protect_max_z)) continue;
          if(chunkInline(col,sy))continue;
          const PoolSlot slot = chunkSlot(col,sy);
          if (worldPoolSlotRecentlyRequestedByPhysics(slot, now_ms)) continue;
          int d2 = subchunkDistSq3D(cx, sy, cz, pcx, psy, pcz);
          if (d2 > best_dist) {
            best_dist = d2;
            best_cx = cx;
            best_sy = sy;
            best_cz = cz;
          }
        }
      }
    }
  }

  if (best_cx >= 0) {
    const int32_t gx=(stream_offset_x>>3)+best_cx,gz=(stream_offset_z>>3)+best_cz;
    const uint32_t evict_t0 = platformMicros();
    const bool released = unloadSubChunk(best_cx, best_sy, best_cz);
    worldStallNote(STALL_EVICT, platformMicros()-evict_t0, best_cx, best_cz);
    if (released) {
      worldPoolDiagRecordEviction(gx, best_sy, gz);
      resNoteEvicted(best_cx, best_sy, best_cz);   // V64aw
      platformLog("[pool] evicted chunk %ld,%d,%ld reason=%s request=%s dist2=%d free=%d/%d heap=%lu B\n",
        (long)gx,best_sy,(long)gz,reason,request_source,best_dist,
        poolFreeCount(),active_pool_slots,(unsigned long)platformFreeHeap());
    } else {
      chunkVictimBlock(best_cx, best_cz); STREAM_STAT(evict_blocked);
      platformLog("[pool] eviction blocked chunk %ld,%d,%ld reason=%s request=%s dist2=%d\n",
        (long)gx,best_sy,(long)gz,reason,request_source,best_dist);
    }
    return released;
  }
  return false;
}

static void worldHeapLowWarn(const char *request_source) {
  static uint32_t last_ms = 0;
  static bool warned = false;
  const uint32_t now = worldNowMs();
  if (warned && (uint32_t)(now - last_ms) < 5000UL) return;
  warned = true; last_ms = now;
#ifdef MINESPCLONE_TEST_HOOKS
  ++g_test_heap_low_warnings;
#endif
  platformLog("[pool] heap-low free=%lu floor=%lu request=%s: streaming paused; eviction cannot return pool heap\n",
    (unsigned long)worldFreeHeap(), (unsigned long)STREAM_HARD_FREE_HEAP_BYTES, request_source);
}

// Retry exactly one failed chunk (round-robin over the window). Success resets the interval and makes the
// next failed chunk due immediately, so a repaired region recovers at one chunk per streamer step; a
// failed retry doubles the interval up to 30 s.
static void streamRetryOneFailed(int pcx, int psy, int pcz, const char *request_source) {
  (void)pcx; (void)psy; (void)pcz;
  const unsigned total = (unsigned)active_cols_xz * (unsigned)active_cols_xz * (unsigned)active_sub_y;
  int fcx = -1, fsy = -1, fcz = -1;
  unsigned idx = world_retry_cursor % total;
  for (unsigned n = 0; n < total; ++n, idx = (idx + 1 == total) ? 0 : idx + 1) {
    const int sy = (int)(idx % (unsigned)active_sub_y);
    const unsigned col = idx / (unsigned)active_sub_y;
    const int cx = (int)(col % (unsigned)active_cols_xz), cz = (int)(col / (unsigned)active_cols_xz);
    if (chunkFailed(cx, sy, cz)) { fcx = cx; fsy = sy; fcz = cz; break; }
  }
  if (fcx < 0) { world_fail_count = 0; return; } // counter drifted: nothing is actually failed
  world_retry_cursor = (WorldRetryIndex)((idx + 1 == total) ? 0 : idx + 1);
  STREAM_STAT(retry_attempts);
  const LoadResult r = loadSubChunkResult(fcx, fsy, fcz, request_source); // re-marks itself on failure
  const uint32_t now = worldNowMs();
  if (r == LOAD_OK || r == LOAD_POOL_FULL || r == LOAD_BUSY || r == LOAD_QUEUED) {
    if (r != LOAD_BUSY && r != LOAD_QUEUED) chunkFailClear(fcx, fsy, fcz);   // V63fn: a queued one clears on commit   // readable again (POOL_FULL is a pool matter, not a failure)
    STREAM_STAT(retry_success);
    world_retry_interval_ms = FAIL_RETRY_MIN_MS;
    world_retry_next_ms = now;                    // next failed chunk is due right away
  } else {
    if (world_retry_interval_ms < FAIL_RETRY_MAX_MS) { world_retry_interval_ms *= 2; STREAM_STAT(backoff_doublings); }
    if (world_retry_interval_ms > FAIL_RETRY_MAX_MS) world_retry_interval_ms = FAIL_RETRY_MAX_MS;
    world_retry_next_ms = now + world_retry_interval_ms;
  }
}

// Greedy 3D player-centered streamer with protected emergency eviction:
// 1. Loads closest unloaded sub-chunks while pool/DRAM headroom is available.
// 2. Evicts farthest-first only in emergencies, excluding the active collision
//    envelope and chunks recently requested by physics.
// 3. If every possible victim is protected, streaming pauses rather than churn.
// V64d (R3): what the priority scan needs, computed once per streaming tick.
//  - the protection bubble: the body box of worldPlayerProtectionBounds(), plus the subchunk under the feet and where
//    the body will be in RES_LEAD_S seconds at the current speed (at most one subchunk ahead);
//  - the view cone per window column: yaw +- (horizontal half FOV + 0.35 rad), integer dot product in XZ; the
//    3x3 columns around the player always count, so turning in place finds them ready;
//  - whether the column summaries (R2) are valid, for "surface first" inside the cone.
static constexpr float RES_LEAD_S       = 0.5f;
static constexpr float RES_CONE_MARGIN_COS = 0.93937271f;   // margin 0.35 rad (~20 degrees) beyond the screen edge
static constexpr float RES_CONE_MARGIN_SIN = 0.34289781f;
struct StreamOrder {
  int bmin_x, bmax_x, bmin_y, bmax_y, bmin_z, bmax_z;
  bool summaries;
  uint8_t *cone;
  int pcx, pcz, near_r;   // V64cg: near ring around the player column, radius in columns (0: off)
};
// V64cg: Near Ring radius from the pool: the (2r+1)^2 columns, at about 2 surface subchunks each, take at most half the
// pool, so the view cone and ray demand keep the other half. At least the 3 x 3 columns the cone already counts.
static int resNearRadius(int slots, int cols) {
  int r = 1;
  while ((2 * (r + 1) + 1) * (2 * (r + 1) + 1) * 4 <= slots) ++r;
  const int rmax = (cols - 1) / 2;
  return r < rmax ? r : rmax;
}
static void streamOrderPrepare(StreamOrder &o, int pcx, int pcz) {
  o.pcx = pcx; o.pcz = pcz;
  o.near_r = (res_features & RES_F_NEAR) ? resNearRadius(active_pool_slots, active_cols_xz) : 0;
  worldPlayerProtectionBounds(o.bmin_x, o.bmax_x, o.bmin_y, o.bmax_y, o.bmin_z, o.bmax_z);
  o.bmin_y -= CHUNK_W;                              // the subchunk below the feet
  if (o.bmin_y < 0) o.bmin_y = 0;
  float lx = player.vx * RES_LEAD_S, lz = player.vz * RES_LEAD_S;
  if (lx > CHUNK_W) lx = CHUNK_W;
  if (lx < -CHUNK_W) lx = -CHUNK_W;
  if (lz > CHUNK_W) lz = CHUNK_W;
  if (lz < -CHUNK_W) lz = -CHUNK_W;
  if (lx < 0) o.bmin_x += (int)floorf(lx); else o.bmax_x -= (int)floorf(-lx);   // -floor(-x) = ceil(x)
  if (lz < 0) o.bmin_z += (int)floorf(lz); else o.bmax_z -= (int)floorf(-lz);
  if (o.bmin_x < 0) o.bmin_x = 0;
  if (o.bmin_z < 0) o.bmin_z = 0;
  if (o.bmax_x >= active_world_w) o.bmax_x = active_world_w - 1;
  if (o.bmax_z >= active_world_d) o.bmax_z = active_world_d - 1;
  o.summaries = res_sum_key == resSummaryKey();
  // Cone: column centre c relative to the eye, forward f (Q10). In the cone when the angle between them is at most
  // half: dot >= |c| * cos(half), squared in 64 bits (no sqrt). half may pass 90 degrees with a wide FOV.
  // cos(atan(t) + m) = (cos m - t sin m) / sqrt(1 + t^2), t = tan of the horizontal half FOV.
  const float t = cfg.fov_pct * 0.01f * (float)SCREEN_W / (float)VIEW_H;
  const float ch = (RES_CONE_MARGIN_COS - t * RES_CONE_MARGIN_SIN) / sqrtf(1.0f + t * t);
  const int64_t c2 = (int64_t)(ch * ch * 1048576.0f);           // cos^2 in Q20
  const int32_t fx = (int32_t)(cosf(player.yaw) * 1024.0f), fz = (int32_t)(sinf(player.yaw) * 1024.0f);
  const int32_t ex = (int32_t)(player.x * 2.0f), ez = (int32_t)(player.z * 2.0f);   // half blocks
  o.cone = world_cone;
  memset(o.cone, 0, (window_columns + 7) / 8);
  for (int cz = 0; cz < active_cols_xz; ++cz) {
    for (int cx = 0; cx < active_cols_xz; ++cx) {
      uint8_t in = 1;
      if (cx < pcx - 1 || cx > pcx + 1 || cz < pcz - 1 || cz > pcz + 1) {
        const int32_t dx = cx * (CHUNK_W * 2) + CHUNK_W - ex, dz = cz * (CHUNK_W * 2) + CHUNK_W - ez;
        const int64_t dot = (int64_t)dx * fx + (int64_t)dz * fz;   // |c| * cos(angle), Q10
        const int64_t lhs = dot * dot;                                 // Q20
        const int64_t rhs = ((int64_t)dx * dx + (int64_t)dz * dz) * c2; // |c|^2 cos^2(half), Q20
        in = ch >= 0.0f ? (uint8_t)(dot > 0 && lhs >= rhs) : (uint8_t)(dot >= 0 || lhs <= rhs);
      }
      const unsigned i = cz * active_cols_xz + cx;
      if (in) o.cone[i >> 3] |= (uint8_t)(1U << (i & 7));
    }
  }
}
static inline uint8_t streamOrderClass(const StreamOrder &o, int cx, int sy, int cz) {
  if (worldSubChunkProtectsPlayer(cx, sy, cz, o.bmin_x, o.bmax_x, o.bmin_y, o.bmax_y, o.bmin_z, o.bmax_z))
    return RES_CLASS_BUBBLE;
  if ((res_features & RES_F_DEMAND) && resFirstUnknownAt(cx, cz, sy)) return RES_CLASS_DEMAND;
  if ((res_features & RES_F_BURIED) && o.summaries && resSummary(cx, cz).top != RES_SUM_NONE &&
      sy * CHUNK_W + CHUNK_W - 1 < (int)resSummary(cx, cz).low) {   // own column first: most subchunks stop here
    // V64cg: below the lowest ground of this column and the 8 around it, no ray can reach the subchunk without first
    // meeting a block, so nothing on screen needs it. A neighbour outside the window or without a summary yet may be
    // lower, so it keeps the subchunk visible.
    int low = 255;
    for (int dz = -1; dz <= 1 && low > 0; ++dz) for (int dx = -1; dx <= 1; ++dx) {
      const int nx = cx + dx, nz = cz + dz;
      if (nx < 0 || nz < 0 || nx >= active_cols_xz || nz >= active_cols_xz) { low = 0; break; }
      const ResColumnSummary &n = resSummary(nx, nz);
      if (n.top == RES_SUM_NONE) { low = 0; break; }
      if (n.low < low) low = n.low;
    }
    if (sy * CHUNK_W + CHUNK_W - 1 < low) return RES_CLASS_BURIED;
  }
  const unsigned i = cz * active_cols_xz + cx;
  const bool in_cone = (o.cone[i >> 3] & (1U << (i & 7))) != 0;
  const bool near = o.near_r && cx >= o.pcx - o.near_r && cx <= o.pcx + o.near_r && cz >= o.pcz - o.near_r &&
                    cz <= o.pcz + o.near_r;
  if (!in_cone && !near) return RES_CLASS_REST;
  bool surface = true;                                            // no summary yet: treat as surface
  if (o.summaries) {
    const ResColumnSummary &s = resSummary(cx, cz);
    if (s.top != RES_SUM_NONE) surface = sy * CHUNK_W <= (int)s.top && sy * CHUNK_W + CHUNK_W - 1 >= (int)s.low;
  }
  if (near && surface) return RES_CLASS_NEAR;   // V64cg: what a turn in place shows first
  if (!in_cone) return RES_CLASS_REST;
  return surface ? RES_CLASS_CONE_SURFACE : RES_CLASS_CONE;
}

// V64e (R4): eviction with Load Order View. A load of class c at distance d may only take the slot of a subchunk
// that ranks below it: a higher class (lower priority), or the same class and strictly farther. So two subchunks
// cannot take each other's slot every tick. A slot the renderer read lately ranks as demand. Never the protection
// envelope or a slot physics asked for lately.
// Among the allowed victims, the first to go: not seen by the renderer lately and outside the view cone; then clean
// before dirty (a dirty victim saves its whole column); then the lowest class; then the farthest.
static bool evictForLoad(const StreamOrder &o, int pcx, int psy, int pcz, uint8_t cand_class, int cand_d2,
                         const char *reason, const char *request_source) {
  // Background work (class rest) only fills free slots: trading one rest subchunk for another is pure churn.
  // (Measured: stopping the view cone from evicting too removes the reloads but doubles the holes while walking.)
  if (cand_class >= RES_CLASS_REST) return false;
  int best_cx = -1, best_sy = -1, best_cz = -1;
  uint32_t best_rank = 0;
  bool best_seen = false, best_dirty = false;
  int protect_min_x, protect_max_x, protect_min_y, protect_max_y, protect_min_z, protect_max_z;
  worldPlayerProtectionBounds(protect_min_x, protect_max_x, protect_min_y, protect_max_y, protect_min_z, protect_max_z);
  const uint32_t now_ms = worldNowMs();
  chunkVictimExpire(now_ms);
  for (int cz = 0; cz < active_cols_xz; cz++) {
    for (int cx = 0; cx < active_cols_xz; cx++) {
      const ChunkColumn &col = getRingColumn(cx, cz);
      if (chunkColumnNonempty(col) == 0) continue;
      if (chunkVictimBlocked(cx, cz)) { STREAM_STAT(victim_skips); continue; }
      const bool dirty = chunkColumnDirty(col) != 0;
      for (int sy = 0; sy < active_sub_y; sy++) {
        if (!chunkNonempty(col,sy)) continue;
        if (worldSubChunkProtectsPlayer(cx, sy, cz, protect_min_x, protect_max_x, protect_min_y, protect_max_y,
                                        protect_min_z, protect_max_z)) continue;
        if(chunkInline(col,sy))continue;
        const PoolSlot slot = chunkSlot(col,sy);
        if (worldPoolSlotRecentlyRequestedByPhysics(slot, now_ms)) continue;
        uint8_t k = streamOrderClass(o, cx, sy, cz);
        if (k == RES_CLASS_BUBBLE) continue;
        // V64aw: a slot loaded in the last 8..16 frames is kept for everything but the bubble (no load / drop swap).
        if (cand_class != RES_CLASS_BUBBLE && (res_features & RES_F_SWAP) && resSlotFresh(slot)) continue;
        // On screen lately counts as demand: only a nearer demand load may take its slot, so what is drawn is not
        // traded for other things on screen every tick (the walk-up converges, since nearer always wins).
        const bool seen = resSlotSeen(slot);
        if (seen && k > RES_CLASS_DEMAND) k = RES_CLASS_DEMAND;
        const int d2 = subchunkDistSq3D(cx, sy, cz, pcx, psy, pcz);
        if (k < cand_class || (k == cand_class && d2 <= cand_d2)) continue;   // ranks above or level with the load
        const bool idle = !seen && k >= RES_CLASS_REST;   // V64cg: and buried
        // Larger rank goes first: idle, clean, class, distance (d2 < 2^20 in any window).
        const uint32_t rank = ((uint32_t)idle << 31) | ((uint32_t)!dirty << 30) | ((uint32_t)k << 24) | (uint32_t)d2;
        if (best_cx < 0 || rank > best_rank) {
          best_rank = rank; best_cx = cx; best_sy = sy; best_cz = cz; best_seen = seen; best_dirty = dirty;
        }
      }
    }
  }
  if (best_cx < 0) return false;
  const int32_t gx = (stream_offset_x >> 3) + best_cx, gz = (stream_offset_z >> 3) + best_cz;
  const uint32_t evict_t0 = platformMicros();
  const bool released = unloadSubChunk(best_cx, best_sy, best_cz);
  worldStallNote(STALL_EVICT, platformMicros() - evict_t0, best_cx, best_cz);
  if (released) {
    worldPoolDiagRecordEviction(gx, best_sy, gz);
    resNoteEvicted(best_cx, best_sy, best_cz);   // V64aw
    if (best_seen) { if (res_evict_seen != 0xFFFFU) ++res_evict_seen; }
    else if (res_evict_unseen != 0xFFFFU) ++res_evict_unseen;
    if (best_dirty && res_evict_dirty != 0xFFFFU) ++res_evict_dirty;
    platformLog("[pool] evicted chunk %ld,%d,%ld reason=%s request=%s class=%u seen=%u dirty=%u for class=%u free=%d/%d\n",
      (long)gx, best_sy, (long)gz, reason, request_source, (unsigned)((best_rank >> 24) & 0x3FU), best_seen ? 1U : 0U,
      best_dirty ? 1U : 0U, (unsigned)cand_class, poolFreeCount(), active_pool_slots);
  } else {
    chunkVictimBlock(best_cx, best_cz); STREAM_STAT(evict_blocked);
    platformLog("[pool] eviction blocked chunk %ld,%d,%ld reason=%s request=%s\n",
      (long)gx, best_sy, (long)gz, reason, request_source);
  }
  return released;
}

static void update3DChunkStreamingImpl(int max_loads_per_tick, const char *request_source, uint32_t budget_us) {
  // Freeze suppresses both ordinary loads and this streamer's emergency evictions.
  // Explicit saves and ring-window lifecycle operations remain available.
  if (world_chunks_frozen) return;
  int pcx = ((int)floorf(player.x)) >> 3;
  int psy = ((int)floorf(player.y + 1.0f)) >> 3;
  int pcz = ((int)floorf(player.z)) >> 3;
  resSummaryStep(pcx, pcz);   // V64c (R2): one column summary per tick

  // Low heap: the voxel pool is ONE allocation, so evicting slots cannot hand heap back.
  // Three zones: free >= EMERGENCY_FREE_HEAP_BYTES normal; STREAM_HARD_FREE_HEAP_BYTES <= free <
  // EMERGENCY (soft-low): swap mode, one healthy load per tick, failed-chunk retries skipped so
  // they cannot take the only step; free < hard floor: pause and warn at a low rate.
  // Soft band (hard floor <= free < floor): swap mode, 1 load per tick. Below the hard floor: pause.
  if (worldFreeHeap() < STREAM_HARD_FREE_HEAP_BYTES) {
    STREAM_STAT(heap_low_pauses);
    worldHeapLowWarn(request_source);
    return;
  }
  const bool soft_low = worldFreeHeap() < EMERGENCY_FREE_HEAP_BYTES;
  if (soft_low && max_loads_per_tick > 1) max_loads_per_tick = 1;

  // The retry lane may use at most half of a normal 4-step tick (2), so recovery of many chunks
  // after a repair can never take the whole budget from healthy loads. Tiny budgets get 1.
  // Retries never take the whole tick when there is healthy work: keep one step for it if possible.
  int retry_budget = soft_low || stream_retry_per_tick == 0 ? 0 :
    (stream_retry_per_tick < (max_loads_per_tick > 1 ? max_loads_per_tick - 1 : 1) ? (int)stream_retry_per_tick : (max_loads_per_tick > 1 ? max_loads_per_tick - 1 : 1));

  StreamOrder order;
  if (stream_order_view) streamOrderPrepare(order, pcx, pcz);
  const bool view_evict = stream_order_view && (res_features & RES_F_EVICT_VIEW);   // V64i

#ifdef MINESPCLONE_R55_LIVE_BATCH
  R55LivePair livePair;
#endif
  const uint32_t tick_t0 = platformMicros();
  resEvictedTick(worldNowMs());   // V64aw: a new tick; turn the evicted-lately halves when due
  for (int step = 0; step < max_loads_per_tick; step++) {
    if (worldFreeHeap() < STREAM_HARD_FREE_HEAP_BYTES) break;
#if MINESPCLONE_GEN_JOBS
    if (world_gen_async_now && genQueueFull()) break;   // V63fn: the worker is busy; the next tick goes on
#endif
    if (step > 0 && budget_us && (uint32_t)(platformMicros() - tick_t0) >= budget_us) { ++stream_budget_cuts; break; }

    // Slow retry lane: at most ONE failed chunk per retry interval, so failures cost the scheduler
    // a bounded, tiny share of the per-tick budget no matter how many chunks are failing.
    if (world_fail_count && retry_budget > 0 && (int32_t)(worldNowMs() - world_retry_next_ms) >= 0) {
#ifdef MINESPCLONE_R55_LIVE_BATCH
      livePair.clear(); // retry may change the scheduler/storage state
#endif
      --retry_budget;
      STREAM_STAT(steps_total); STREAM_STAT(steps_retry);
      streamRetryOneFailed(pcx, psy, pcz, request_source);
      continue;
    }

    // V64d (R3): one pass, smallest (class, distance) wins. Nearest order uses class 0 for everything.
    uint32_t best_key = 0xFFFFFFFFUL;
    int best_d2 = 0x7FFFFFFF;
    int best_cx = -1, best_sy = -1, best_cz = -1;
    uint8_t best_class = RES_CLASS_REST;
#ifdef MINESPCLONE_R55_LIVE_BATCH
    // The default 15-ms budget remains untouched. Multi-read work is only
    // tested in the explicit unlimited-budget mode.
    const bool planPair=!budget_us&&step+1<max_loads_per_tick&&((step+1)&15)!=0&&
                        !livePair.records&&R55LivePair::allowed();
    uint32_t next_key=0xFFFFFFFFUL;
    int next_cx=-1,next_sy=-1,next_cz=-1;
#endif

    for (int cz = 0; cz < active_cols_xz; cz++) {
      for (int cx = 0; cx < active_cols_xz; cx++) {
        const ChunkColumn &col = getRingColumn(cx, cz);
        for (int sy = 0; sy < active_sub_y; sy++) {
          if (chunkSubChunkResidency(col, sy) == SUBCHUNK_UNLOADED) {
            // Failed chunks wait in the slow retry lane; they never compete for the fast path.
            if (world_fail_count && chunkFailed(cx, sy, cz)) continue;
            const int d2 = subchunkDistSq3D(cx, sy, cz, pcx, psy, pcz);
            const uint8_t k = stream_order_view ? streamOrderClass(order, cx, sy, cz) : (uint8_t)RES_CLASS_REST;
            if (k == RES_CLASS_BURIED) continue;   // V64cg: Skip Buried: never prefetched
            const uint32_t key = ((uint32_t)k << 24) | (uint32_t)d2;
            // V64h: prefetch (view cone or rest) does not bring back what a full pool gave up moments ago (V64aw:
            // 1..2 s, from a bitmap over the window). V64aw: ray demand skips what this tick evicted; only the bubble
            // never waits. Stops evict / reload ping-pong when the view asks for more than the pool holds.
            if ((key < best_key
#ifdef MINESPCLONE_R55_LIVE_BATCH
                 || (planPair && key < next_key)
#endif
                ) && k > RES_CLASS_BUBBLE && stream_order_view &&
                (k == RES_CLASS_DEMAND ? (res_features & RES_F_SWAP) && resEvictedLately(cx, sy, cz, true)
                                       : (res_features & RES_F_COOLDOWN) && resEvictedLately(cx, sy, cz, false))) continue;
            if (key < best_key) {
#ifdef MINESPCLONE_R55_LIVE_BATCH
              if(planPair){next_key=best_key;next_cx=best_cx;next_sy=best_sy;next_cz=best_cz;}
#endif
              best_key = key;
              best_d2 = d2;
              best_class = k;
              best_cx = cx;
              best_sy = sy;
              best_cz = cz;
            }
#ifdef MINESPCLONE_R55_LIVE_BATCH
            else if(planPair && key < next_key){next_key=key;next_cx=cx;next_sy=sy;next_cz=cz;}
#endif
          }
        }
      }
    }

    if (best_cx < 0) break; // Every sub-chunk in the active world window is already loaded!

    // Emergency pool check: only evict the farthest sub-chunk if free slots hit the reserve floor
    int free_count = poolFreeCount();
    if (free_count <= EMERGENCY_MIN_FREE_SLOTS && !world_inline_pool_enabled && !(worldHalfCodecEnabled() && poolHalfFree())) {
#ifdef MINESPCLONE_R55_LIVE_BATCH
      livePair.clear(); // eviction can save dirty records
#endif
      const bool evicted = view_evict
        ? evictForLoad(order, pcx, psy, pcz, best_class, best_d2, "pool-reserve", request_source)   // V64e (R4)
        : evictFarthestSubChunk(pcx, psy, pcz, best_d2, "pool-reserve", request_source);
      if (!evicted) {
        break; // Pool is full and no loaded sub-chunk is farther than this candidate
      }
      STREAM_STAT(evict_pool_reserve);
    }

    if ((step & 15)==0) platformYield();
    STREAM_STAT(steps_total); STREAM_STAT(steps_healthy);
    // V64d (R3): with View order, only the protection bubble is something physics asked for. A load further out in
    // the physics tick is logged as "physics-ahead" and does not get the physics eviction protection, so far view
    // cone loads can never lock the pool against the bubble.
    const char *load_source = request_source;
    if (stream_order_view && best_class != RES_CLASS_BUBBLE && request_source && strcmp(request_source, "physics") == 0)
      load_source = "physics-ahead";
#ifdef MINESPCLONE_R55_LIVE_BATCH
    R55LiveRecord* prefetched=livePair.take(best_cx,best_sy,best_cz);
    if(!prefetched && planPair && next_cx>=0 &&
       livePair.prepare(best_cx,best_sy,best_cz,next_cx,next_sy,next_cz))
      prefetched=livePair.take(best_cx,best_sy,best_cz);
    LoadResult result = loadSubChunkResult(best_cx, best_sy, best_cz, load_source,prefetched);
    if(result!=LOAD_OK||(livePair.records && livePair.records[0].status<0 && livePair.records[1].status<0))livePair.clear();
    // Do not use a second result if generation/selection changes the
    // actual winner. The next scheduler pass must select it again.
#else
    LoadResult result = loadSubChunkResult(best_cx, best_sy, best_cz, load_source);
#endif
    if (result == LOAD_POOL_FULL) {
      // Only a genuine pool shortage may evict (strictly farther than this candidate).
      if (view_evict ? evictForLoad(order, pcx, psy, pcz, best_class, best_d2, "load-fallback", request_source)
                            : evictFarthestSubChunk(pcx, psy, pcz, best_d2, "load-fallback", request_source)) {
        STREAM_STAT(evict_load_fallback);
        result = loadSubChunkResult(best_cx, best_sy, best_cz, load_source);
      } else {
        break;
      }
    }
    if (result == LOAD_OK && res_class_loads[best_class] != 0xFFFFU) ++res_class_loads[best_class];   // V64d
    // BUSY / STORAGE / DECODE / GEN failures never evict: the failure table backs the chunk off and
    // the next iteration moves on to the next-nearest unloaded subchunk.
  }
}
static void update3DChunkStreaming(int max_loads_per_tick = 4, const char *request_source = "stream", uint32_t budget_us = 0) {
  const uint32_t t0 = platformMicros();
  update3DChunkStreamingImpl(max_loads_per_tick, request_source, budget_us);
  worldStallNote(STALL_TICK, platformMicros()-t0, max_loads_per_tick, poolFreeCount());
  resStreamTickEnd(worldNowMs());   // V64a: closes the ring-shift fill timer
}
// V63fn: the per-tick streaming call (physics): with a worker, finished generation jobs are committed first and new
// ones may be queued. Every other caller (spawn preload, camera restore, demos) stays synchronous.
static void update3DChunkStreamingTick(int max_loads_per_tick, const char *request_source, uint32_t budget_us) {
#if MINESPCLONE_GEN_JOBS
  world_gen_async_now = world_gen_async && !world_chunks_frozen;
  if (world_gen_async) worldGenCommit(request_source);
#endif
  update3DChunkStreaming(max_loads_per_tick, request_source, budget_us);
#if MINESPCLONE_GEN_JOBS
  world_gen_async_now = false;
#endif
}

