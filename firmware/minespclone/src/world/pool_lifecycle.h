#pragma once
// Part of world.h (Refactor v2 Phase 4): pool window allocation, view distance, reset, regrow, spawn preload, ring shift. Included only from world.h, in order.
// Allocate a replacement pool only when the actual post-allocation free heap can
// retain the target floor. The post-malloc check accounts for allocator metadata too.
// Slots the whole window can use: every subchunk with blocks, each with a half slot when it has more than 4 kinds
// (V64at), plus the edit reserve.
static inline int worldPoolWindowLimit(int cols, int sub_y) {
  const int n = cols * cols * sub_y;
  return n + (n + 1) / 2 + RESERVED_EDIT_SLOTS;
}
// Metadata and fallback pools stay in byte-addressable internal RAM on ESP32.
static void *worldInternalAllocate(size_t bytes) {
#if MINESPCLONE_PSRAM_HEAP
  return heap_caps_malloc(bytes,MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
#else
  return malloc(bytes);
#endif
}
static bool tryAllocatePoolBuffer(int slots, SubChunk *&out, bool &external) {
  out=nullptr; external=false;
  if (slots<1) return false;
  const size_t bytes=(size_t)slots*sizeof(SubChunk);
  const size_t floor=(size_t)POOL_ALLOCATION_FREE_HEAP_FLOOR_BYTES+pool_display_reserve;
  if ((size_t)worldFreeHeap()<floor) return false;
#if MINESPCLONE_PSRAM_HEAP
  if (world_pool_placement==WORLD_POOL_PREFER_PSRAM && worldPsramLargestBlock()>=bytes) {
    SubChunk *candidate=(SubChunk*)heap_caps_malloc(bytes,MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    if (candidate && (size_t)worldFreeHeap()>=floor) { out=candidate; external=true; return true; }
    free(candidate);
  }
#endif
  if ((size_t)worldFreeHeap()<bytes+floor) return false;
  SubChunk *candidate=(SubChunk*)worldInternalAllocate(bytes);
  if (!candidate) return false;
  if ((size_t)worldFreeHeap()<floor) { free(candidate); return false; }
  out=candidate;
  return true;
}

// One allocation owns all window-local metadata and the streaming scratch cone.
// Pool slots and their identities remain independent of the window allocation.
static size_t worldWindowBytes(int cols, unsigned h=0) {
  const unsigned banks=worldHeightBanks(h?h:cfg.world_h);
  if (cols < 4 || cols > MAX_COLS_XZ) return 0;
  const size_t n=(size_t)cols*cols;
#if defined(ENGINE_BROWSER_LIMITS)
  // Freestanding WASM keeps the existing maximum metadata/inspector arenas.
  if(n*banks>(size_t)MAX_COLS_XZ*MAX_COLS_XZ)return 0;
#endif
  return n*(banks*(sizeof(ChunkColumn)+1)+sizeof(ResColumnSummary))
       + ((n*4*banks+7)/8) + (n+7)/8;   // V64cb: the 3 evicted-lately bitmaps moved to the load guard block
}
static void *worldAllocateWindow(size_t bytes) {
#if defined(ENGINE_BROWSER_LIMITS)
  return browserWindowAllocate(bytes);
#else
  return worldInternalAllocate(bytes);
#endif
}
static void worldFreeWindow(void *p) {
#if defined(ENGINE_BROWSER_LIMITS)
  browserWindowFree(p);
#else
  free(p);
#endif
}
static void worldInstallWindow(void *memory, int cols) {
  worldFreeWindow(world_window_memory);
  world_window_memory=memory; world_window_capacity=cols; world_window_banks=worldHeightBanks(cfg.world_h);
  window_columns=(size_t)cols*cols;
  window_bitmap_bytes=(window_columns*4*world_window_banks+7)/8;
  uint8_t *p=(uint8_t*)memory;
  world_cols=(ChunkColumn*)p; p+=window_columns*world_window_banks*sizeof(ChunkColumn);
  res_col_sum=(ResColumnSummary*)p; p+=window_columns*sizeof(ResColumnSummary);
  world_fail=p; p+=window_columns*world_window_banks;
  res_first_unknown=p; p+=window_bitmap_bytes;
  world_cone=p;
  resGuardSync();   // V64cb: load guard tables follow the window size
}
static void worldReleaseWindow() {
#if MINESPCLONE_SAVE_DEBOUNCE
  dirty_batch={}; pending_verify={};
#endif
  worldFreeWindow(world_window_memory); world_window_memory=nullptr; world_window_capacity=0;
  world_cols=nullptr; world_fail=nullptr; world_cone=nullptr;
  res_col_sum=nullptr; res_first_unknown=nullptr;
  window_columns=window_bitmap_bytes=0;
  resGuardSync();   // V64cb: frees the load guard tables
}

// Call at a frame boundary. Window and pool choices take effect on the next
// world initialization. Continue uses the current engine width.
struct WorldViewDistance {
  RayStepCount ray_steps;
  uint8_t window_cols;
  uint16_t pool_slots; // 0 = automatic
  bool view_order, ray_demand, view_eviction;
  WorldPoolPlacement placement;
};
static bool worldApplyViewDistance(const WorldViewDistance &request, bool new_world) {
#if defined(ENGINE_BROWSER_LIMITS)
  const unsigned max_steps=MAX_RAY_STEPS;
#else
  const unsigned max_steps=MAX_DEVICE_RAY_STEPS;
#endif
  if (request.ray_steps<24 || request.ray_steps>max_steps ||
      !worldWindowBytes(request.window_cols) ||
      (request.pool_slots && (request.pool_slots<16 || request.pool_slots>activeMaxPoolSlots())) ||
      (request.placement!=WORLD_POOL_INTERNAL && request.placement!=WORLD_POOL_PREFER_PSRAM)) return false;
  cfg.max_ray_steps=request.ray_steps;
  if (new_world) cfg.cols_xz=request.window_cols;
  world_requested_pool_slots=request.pool_slots;
  worldSetPoolPlacement(request.placement);
  stream_order_view=request.view_order;
  res_features=(uint8_t)((res_features & ~(RES_F_DEMAND | RES_F_EVICT_VIEW)) |
                 (request.ray_demand ? RES_F_DEMAND : 0) |
                 (request.view_eviction ? RES_F_EVICT_VIEW : 0));
  if (res_first_unknown) memset(res_first_unknown,0,window_bitmap_bytes);
  res_first_unknown_count=0;
  return true;
}

// Estimate a fresh allocation using caller-supplied region budgets. The
// allocator remains authoritative because fragmentation can change meanwhile.
struct WorldViewPlan {
  uint8_t cols;
  uint16_t slots;
  size_t metadata_bytes;
  bool width_limited, pool_limited;
};
static WorldViewPlan worldPlanViewDistance(const WorldViewDistance &request,
    size_t internal_free, size_t internal_largest, size_t external_largest, size_t reserve) {
  WorldViewPlan plan={0,0,0,true,true};
  if (!worldWindowBytes(request.window_cols) || internal_free<reserve) return plan;
  for (int cols=request.window_cols;cols>=4;--cols) {
    const size_t metadata=worldWindowBytes(cols) +
                          resGuardBytesFor(res_features, ((size_t)cols*cols*4*worldHeightBanks(cfg.world_h)+7)/8);   // V64cb: load guards
    if (metadata>internal_largest || metadata>internal_free-reserve) continue;
    size_t internal=internal_free-reserve-metadata;
    if (internal>internal_largest) internal=internal_largest;
    size_t usable=internal;
    if (request.placement==WORLD_POOL_PREFER_PSRAM && external_largest>usable) usable=external_largest;
    int slots=(int)(usable/sizeof(SubChunk));
    int limit=worldPoolWindowLimit(cols,4*worldHeightBanks(cfg.world_h));
    if (limit>activeMaxPoolSlots()) limit=activeMaxPoolSlots();
    if (request.pool_slots && limit>request.pool_slots) limit=request.pool_slots;
    if (slots>limit) slots=limit;
    if (slots<16) continue;
    plan.cols=cols; plan.slots=slots; plan.metadata_bytes=metadata;
    plan.width_limited=cols!=request.window_cols;
    plan.pool_limited=request.pool_slots && slots<request.pool_slots;
    return plan;
  }
  return plan;
}
static bool worldAllocationFailed() {
  // A caller may have already released the old pool during shutdown.
  if (!subchunk_pool) {
    active_pool_slots=allocated_pool_capacity=0; pool_in_psram=false; poolResetFree();
  }
  return false;
}

static bool resetPoolAndGrid() {
#ifdef MINESPCLONE_YSWEEP_REGION_PROOF
  ++ysweep_region_revision;
#endif
#if MINESPCLONE_GEN_JOBS
  worldGenJobsReset();                                  // V63fn: no result of the old world may land in the new one
#endif
  if(!validWorldHeight(cfg.world_h)) return worldAllocationFailed();
  // Zero is auto; nonzero retains the legacy EEPROM byte and manual cap.
  // ESP8266's restored 8 KiB floor is shared by allocation and emergency
  // streaming checks; other targets retain their previous allocation floors.
  pool_display_reserve = world_pool_display_reserve_hook ? world_pool_display_reserve_hook() : 0U;   // V63fu
  if (pool_display_reserve)
    platformLog("[Pool] holding %u B for grey OLED gameplay\n", (unsigned)pool_display_reserve);
  const size_t reserve = POOL_ALLOCATION_FREE_HEAP_FLOOR_BYTES + pool_display_reserve;
  const size_t available = (size_t)worldFreeHeap() + (pool_in_psram ? 0 : (size_t)allocated_pool_capacity * sizeof(SubChunk));
  const int max_pool = activeMaxPoolSlots();
  int limit = worldPoolWindowLimit(cfg.cols_xz, cfg.world_h >> 3);
  if(limit > max_pool) limit = max_pool;
  const int requested=world_requested_pool_slots>=0 ? world_requested_pool_slots : cfg.max_pool_slots;
  int target = requested ? requested : (available > reserve ? (available-reserve)/sizeof(SubChunk) : 0);
#ifdef ENGINE_BROWSER_LIMITS
  target = browserPoolSlots;
#else
  if (!requested && world_pool_placement==WORLD_POOL_PREFER_PSRAM) {
    const size_t external=worldPsramFreeBytes()+(pool_in_psram ? (size_t)allocated_pool_capacity*sizeof(SubChunk) : 0);
    if (external/sizeof(SubChunk)>(size_t)target) target=(int)(external/sizeof(SubChunk));
  }
#endif
  if(target > limit) target=limit;
  if(target > max_pool) target=max_pool;

  const size_t window_bytes=worldWindowBytes(cfg.cols_xz);
  if (!window_bytes) return worldAllocationFailed();
  void *new_window=nullptr;
  if (world_window_capacity != cfg.cols_xz || world_window_banks!=worldHeightBanks(cfg.world_h) || !world_window_memory) {
    // Keep the previous world intact until every replacement allocation succeeds.
    if ((size_t)worldFreeHeap() < window_bytes + reserve) return worldAllocationFailed();
    new_window=worldAllocateWindow(window_bytes);
    if (!new_window) return worldAllocationFailed();
    memset(new_window,0,window_bytes);
  }
  // V64cb: the load guard tables for the new window size, before the pool, as when they were part of the window block
  resGuardSyncFor(((size_t)cfg.cols_xz * cfg.cols_xz * (cfg.world_h/8) + 7) / 8);

  // Allocate before touching the current pool or world grid. If a resize fails,
  // retain a usable existing pool rather than converting a working world to 0/0.
  SubChunk *candidate = nullptr;
  int candidate_capacity = 0;
  bool candidate_external=pool_in_psram;
  if(subchunk_pool && allocated_pool_capacity >= 16) {
    const bool prefer_external=world_pool_placement==WORLD_POOL_PREFER_PSRAM &&
      worldPsramLargestBlock()>=(size_t)target*sizeof(SubChunk);
    const bool placement_matches=pool_in_psram ? world_pool_placement==WORLD_POOL_PREFER_PSRAM : !prefer_external;
    if(target <= allocated_pool_capacity && placement_matches) {
      candidate = subchunk_pool;
      candidate_capacity = allocated_pool_capacity;
    } else {
      int attempt = target;
      while(attempt >= 16) {
        if(tryAllocatePoolBuffer(attempt, candidate, candidate_external)) {
          candidate_capacity=attempt;
          break;
        }
        attempt-=4;
      }
      if(!candidate) {
        candidate = subchunk_pool;
        candidate_capacity = allocated_pool_capacity;
        candidate_external=pool_in_psram;
        platformLog("[Pool] Resize failed; retaining %d existing slots\n", candidate_capacity);
      }
    }
  } else {
    int attempt=target;
    while(attempt>=16) {
      if(tryAllocatePoolBuffer(attempt, candidate, candidate_external)) {
        candidate_capacity=attempt;
        break;
      }
      attempt-=4;
    }
  }

  if(!candidate || candidate_capacity < 16) {
    if(candidate && candidate != subchunk_pool) free(candidate);
    worldFreeWindow(new_window);
    resGuardSync();   // V64cb: back to the window still in use
    platformLog("[Pool] Allocation failed: need at least 16 slots, target %d, heap %u B\n",
                target, (unsigned)platformFreeHeap());
    return worldAllocationFailed();
  }

  if (new_window) worldInstallWindow(new_window, cfg.cols_xz);
  chunkFailResetAll();
  resReset();
  memset(world_region_log_seen,0,sizeof(world_region_log_seen));world_region_log_next=0;
  if(candidate != subchunk_pool) {
    free(subchunk_pool);
    subchunk_pool=candidate;
    allocated_pool_capacity=candidate_capacity;
    pool_in_psram=candidate_external;
  }
  active_pool_slots = target >= 16 ? (target < allocated_pool_capacity ? target : allocated_pool_capacity)
                                   : (allocated_pool_capacity < limit ? allocated_pool_capacity : limit);
  if(active_pool_slots < 16) {
    platformLog("[Pool] Allocation failed: active capacity %d\n", active_pool_slots);
    return false;
  }
  platformLog("[Pool] placement=%s; external free=%u B largest=%u B\n",
              pool_in_psram ? "PSRAM" : "internal", (unsigned)worldPsramFreeBytes(), (unsigned)worldPsramLargestBlock());
  platformLog("[Pool] %d/%d slots; %u B/slot; %u B allocated (%u KB); heap %u B\n",
              active_pool_slots, allocated_pool_capacity, (unsigned)sizeof(SubChunk),
              (unsigned)(allocated_pool_capacity * sizeof(SubChunk)),
              (unsigned)((allocated_pool_capacity * sizeof(SubChunk) + 1023U) / 1024U),
              platformFreeHeap());

  active_cols_xz    = cfg.cols_xz;
  active_sub_y      = cfg.world_h >> 3;
  active_world_w    = active_cols_xz * CHUNK_W;
  active_world_d    = active_cols_xz * CHUNK_W;
  active_world_h    = cfg.world_h;

  poolResetFree();
  worldPoolDiagReset();
#if MINESPCLONE_SAVE_DEBOUNCE
  dirty_batch={}; pending_verify={};
#endif
  for(size_t i=0;i<window_columns*world_window_banks;++i) {
    world_cols[i]=ChunkColumn{};
    for(int sy=0;sy<4;++sy)world_cols[i].slot_idx[sy]=INVALID_SLOT;
  }
  return true;
}

// V63cp: the spawn preload ran out of slots on an Auto pool. Ask the device layer to free heap, rebuild the pool
// from scratch (nothing in it is dirty yet: the world has not started) and report whether a retry can do better.
// V63ds: also a manual pool that got fewer slots than its cap because heap ran out (owner's capture: cap 28, got 20
// with Log to Flash on); a manual pool that already has its cap cannot grow, so it is left alone.
static bool worldRegrowPoolForSpawn() {
  if (!spawn_preload_pool_short || !world_pool_release_hook) return false;
  const int requested=world_requested_pool_slots>=0 ? world_requested_pool_slots : cfg.max_pool_slots;
  if (requested && active_pool_slots >= requested) return false;
  const int before = active_pool_slots;
  if (!world_pool_release_hook()) return false;
  free(subchunk_pool); subchunk_pool = nullptr; allocated_pool_capacity = 0; active_pool_slots = 0; pool_in_psram=false;
  if (!resetPoolAndGrid()) return false;
  platformLog("[Pool] regrown for the spawn area: %d -> %d slots\n", before, active_pool_slots);
  return active_pool_slots > before;
}
// Preload the spawn area; on a pool shortage, free heap once and retry. Explains a remaining shortage.
static bool worldPreloadSpawnWithRetry(const char* source, const char* retrySource) {
  if (worldPreloadSpawnArea(source)) return true;
  if (worldRegrowPoolForSpawn() && worldPreloadSpawnArea(retrySource)) return true;
  if (spawn_preload_pool_short)
    platformLog("[World] Pool too small for the spawn area: %d slots, %d kept for edits, heap %u B. "
                "Free heap (for example Log to Flash off) and retry.\n",
                active_pool_slots, RESERVED_EDIT_SLOTS, (unsigned)worldFreeHeap());
  return false;
}

static bool initNewWorld() {
  world_chunks_frozen=false;
  if(!fs_ready) { platformLog("[World] New world blocked: LittleFS is unavailable\n"); return false; }
  if(!validWorldHeight(cfg.world_h)||cfg.world_slot>=6)return false;
  cfg.world_slot=uint8_t(cfg.world_slot%3+(cfg.world_h==32?0:3));
  // A failed allocation or spawn preload leaves the previous save untouched (V63ds: the slot is deleted only once
  // the new spawn area is resident; until then its stored regions are ignored, not read).
  if(!resetPoolAndGrid()) return false;
  world_ignore_stored_regions = true;
  stream_offset_x = 0;
  stream_offset_z = 0;
  ring_origin_cx  = 0;
  ring_origin_cz  = 0;

  // Set initial player horizontal spawn at center and stream nearby 3D sub-chunks first
  player.x = active_world_w * 0.5f + 0.5f;
  player.z = active_world_d * 0.5f + 0.5f;
  player.y = (float)(terrainHeight((int)player.x,(int)player.z)+1);
  if(generatorVersion>=4&&(cfg.world_preset==7||cfg.world_preset==8)&&player.y<=generatorWaterLevel())player.y=generatorWaterLevel()+1;
  player.vy = 0.0f;
  player.on_ground = true;
  player.noclip = false;
  player.freefly = false;

  // Resolve the spawn safety area before any gameplay or physics can run.
  if (!worldPreloadSpawnWithRetry("new-world", "new-world-retry")) {
    world_ignore_stored_regions = false;
    platformLog("[World] New world initialization blocked: spawn preload incomplete; retry from menu (the previous save in this slot is kept)\n");
    return false;
  }

  int sx = (int)floorf(player.x);
  int sz = (int)floorf(player.z);
  for (int y = active_world_h - 1; y >= 0; y--) {
    uint8_t b = worldGetVoxel(sx, y, sz);
    if (b != BLOCK_AIR && b != BLOCK_WATER) {
      player.y = (float)(y + 1);
      break;
    }
  }
  if(generatorVersion>=4&&player.y<=generatorWaterLevel()&&(cfg.world_preset==7||cfg.world_preset==8))player.y=generatorWaterLevel()+1;
  // The ground scan may adjust spawn height; verify the final body band too.
  if (!worldPreloadSpawnWithRetry("new-world-final", "new-world-final-retry")) {
    world_ignore_stored_regions = false;
    platformLog("[World] New world initialization blocked: final spawn preload incomplete; retry from menu (the previous save in this slot is kept)\n");
    return false;
  }
  // The new spawn area is resident and nothing of it came from flash: now the old save can go.
  deleteSavedWorldSlot(cfg.world_slot);
  world_ignore_stored_regions = false;
  if(!saveFullWorldStateToFlash()) platformLog("[World] Initial save failed; world remains active in RAM\n");
  return true;
}

static bool continueSavedWorld(bool restore_scene_window) {
  world_chunks_frozen=false;
  SavedWorldMeta meta={};
  if(!readSavedWorldMeta(meta)) {
    platformLog("[World] Continue failed: no valid metadata for slot %u\n", (unsigned)cfg.world_slot);
    return false;
  }

  const EngineConfig previous_cfg=cfg;
  const uint32_t previous_seed=worldSeed;
  const uint8_t previous_generator=generatorVersion;
  worldSeed=meta.seed;generatorVersion=meta.generator;
  cfg.world_preset = meta.terrain_preset;
  cfg.world_h     = meta.world_h;
  // Render Lab scene import explicitly restores its snapshot framing. Device
  // Continue instead uses the engine configuration selected before loading.
  if (restore_scene_window) cfg.cols_xz = meta.cols_xz;
  cfg.base_ground = meta.base_ground;
  cfg.water_level = meta.water_level;
  if(!resetPoolAndGrid()) {
    cfg=previous_cfg;worldSeed=previous_seed;generatorVersion=previous_generator;
    platformLog("[World] Continue failed: sub-chunk pool unavailable\n");
    return false;
  }
  stream_offset_x = meta.stream_offset_x;
  stream_offset_z = meta.stream_offset_z;
  ring_origin_cx  = 0;
  ring_origin_cz  = 0;

  player.x     = meta.px;
  player.y     = meta.py;
  player.z     = meta.pz;
  // Stored positions are window-local; keep the absolute position when the
  // engine width changes and place the player in the new central column.
  if (active_cols_xz != meta.cols_xz) {
    const int dx = (((int)floorf(player.x / CHUNK_W)) - active_cols_xz / 2) * CHUNK_W;
    const int dz = (((int)floorf(player.z / CHUNK_W)) - active_cols_xz / 2) * CHUNK_W;
    stream_offset_x += dx; stream_offset_z += dz;
    player.x -= dx; player.z -= dz;
  }
  player.yaw   = meta.yaw;
  player.pitch = meta.pitch;
  player.vy    = 0.0f;
  player.on_ground = true;
  player.noclip = false;
  player.freefly = false;

  // Restore only the bounded spawn safety area synchronously. The normal
  // player-centered streamer fills the wider view after gameplay begins.
  if (!worldPreloadSpawnWithRetry("continue", "continue-retry")) {
    platformLog("[World] Continue blocked: spawn preload incomplete; retry Start from menu\n");
    return false;
  }
  if(!finishTallMetaRecovery()){platformLog("[World] Tall metadata recovery failed; save untouched\n");return false;}
  saveConfig();
  return true;
}

static bool shiftWorldRingImpl(int dcx, int dcz) {
#ifdef MINESPCLONE_YSWEEP_REGION_PROOF
  ++ysweep_region_revision;
#endif
  if (dcx != 0) {
    int outgoing_cx = (dcx > 0) ? 0 : (active_cols_xz - 1);
    for(int cz=0;cz<active_cols_xz;++cz) {
      const unsigned dirty = (unsigned)__builtin_popcount(chunkColumnDirty(getRingColumn(outgoing_cx,cz)));   // V64f (R5)
      if(!saveColumnIfDirty(outgoing_cx,cz))return false;
      res_shift_saves = (uint16_t)(res_shift_saves + dirty > 0xFFFFU ? 0xFFFFU : res_shift_saves + dirty);
    }
    for (int cz = 0; cz < active_cols_xz; cz++) {
      for (int sy = 0; sy < active_sub_y; sy++) unloadSubChunk(outgoing_cx, sy, cz);
    }
    stream_offset_x += dcx * CHUNK_W;
    ring_origin_cx = (ring_origin_cx + dcx + active_cols_xz) % active_cols_xz;
    int new_cx = (dcx > 0) ? (active_cols_xz - 1) : 0;
    for (int cz = 0; cz < active_cols_xz; cz++) {
      for(int b=0;b<active_sub_y/4;++b)(&getRingColumn(new_cx, cz))[b].residency=0;
      chunkFailDropColumn(new_cx, cz);
    }
    resNoteShift(1, new_cx, dcx > 0 ? 1 : -1, worldNowMs());   // V64a
  }
  if (dcz != 0) {
    int outgoing_cz = (dcz > 0) ? 0 : (active_cols_xz - 1);
    for(int cx=0;cx<active_cols_xz;++cx) {
      const unsigned dirty = (unsigned)__builtin_popcount(chunkColumnDirty(getRingColumn(cx,outgoing_cz)));   // V64f (R5)
      if(!saveColumnIfDirty(cx,outgoing_cz))return false;
      res_shift_saves = (uint16_t)(res_shift_saves + dirty > 0xFFFFU ? 0xFFFFU : res_shift_saves + dirty);
    }
    for (int cx = 0; cx < active_cols_xz; cx++) {
      for (int sy = 0; sy < active_sub_y; sy++) unloadSubChunk(cx, sy, outgoing_cz);
    }
    stream_offset_z += dcz * CHUNK_W;
    ring_origin_cz = (ring_origin_cz + dcz + active_cols_xz) % active_cols_xz;
    int new_cz = (dcz > 0) ? (active_cols_xz - 1) : 0;
    for (int cx = 0; cx < active_cols_xz; cx++) {
      for(int b=0;b<active_sub_y/4;++b)(&getRingColumn(cx, new_cz))[b].residency=0;
      chunkFailDropColumn(cx, new_cz);
    }
    resNoteShift(2, new_cz, dcz > 0 ? 1 : -1, worldNowMs());   // V64a
  }
  return true;
}
static bool shiftWorldRing(int dcx, int dcz) {
  const uint32_t t0 = platformMicros();
  const bool ok = shiftWorldRingImpl(dcx, dcz);
  worldStallNote(STALL_SHIFT, platformMicros()-t0, dcx, dcz);
  return ok;
}

