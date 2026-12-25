#pragma once
// Part of world.h (Refactor v2 Phase 4): subchunk pool, eviction diagnostics, voxel/chunk record access. Included only from world.h, in order.
// World residency, pool, voxel access, streaming and lifecycle; requires shared engine state.
// ============================================================================
// 2. WORLD, BLOCK & SPARSE SUB-CHUNK ARCHITECTURE CONSTANTS
// ============================================================================
// Terrain generation jobs for a worker on another core (ESP32; host tests set it to 1). See genJobSubmit().
#ifndef MINESPCLONE_GEN_JOBS
  #if defined(ESP32)
    #define MINESPCLONE_GEN_JOBS 1
  #else
    #define MINESPCLONE_GEN_JOBS 0
  #endif
#endif
#if MINESPCLONE_GEN_JOBS
static void worldGenStatsReport();
#endif
static int active_pool_slots = 32;
static int active_cols_xz = 5;
static int active_sub_y   = 4;
static int active_world_w = 40;
static int active_world_d = 40;
static int active_world_h = 32;

// Per-tick streaming budgets, set from the Engine Settings menu and saved in EEPROM.
static uint8_t stream_steps_per_tick = STREAM_STEPS_DEFAULT;   // load attempts per physics tick
static uint8_t stream_retry_per_tick = STREAM_RETRY_DEFAULT;   // of those, failed-chunk retries (0 = off)
// R3: Engine > Load order. 1 View (default): protection bubble, ray demand, view cone, rest, nearest first
// within each. 0 Nearest: the older nearest-first order, kept to compare on the board. EEPROM +22 (sky clouds are at +23).
static uint8_t stream_order_view = 1;
// Time budget per physics streaming tick. After the first load, no further load starts once this much
// time has passed, so a tick cannot stack 3-4 heavy (33-45 ms) chunk generations into one 100-190 ms frame.
// One load always runs, so streaming never stops; one heavy chunk can still take ~45 ms on its own.
static const uint8_t STREAM_BUDGET_MS[] = {0, 5, 10, 15, 20, 30, 50};   // 0 = no limit (old behaviour)
static const uint8_t STREAM_BUDGET_COUNT = sizeof(STREAM_BUDGET_MS);
static const uint8_t STREAM_BUDGET_DEFAULT = 3;                          // 15 ms
static uint8_t stream_budget_index = STREAM_BUDGET_DEFAULT;
static uint32_t stream_budget_cuts = 0;                                  // ticks ended early by the budget

// Flash chunk cache speed experiment (flash_mirror.h, off by default): a write to a pool half drops its flash copy.
#ifndef MINESPCLONE_FLASH_CACHE
#define MINESPCLONE_FLASH_CACHE 0
#endif
#if MINESPCLONE_FLASH_CACHE
static inline void flashMirrorInvalidate(uint16_t hi);
static void flashCacheWorldReset();
#define FLASH_MIRROR_INVALIDATE(hi) flashMirrorInvalidate(hi)
#define FLASH_CACHE_WORLD_RESET() flashCacheWorldReset()
#else
#define FLASH_MIRROR_INVALIDATE(hi) ((void)0)
#define FLASH_CACHE_WORLD_RESET() ((void)0)
#endif
static SubChunk   *subchunk_pool = nullptr;
static int         allocated_pool_capacity = 0;
// Placement is selected before world initialization. Ordinary free() also
// releases ESP-IDF capability allocations.
enum WorldPoolPlacement { WORLD_POOL_INTERNAL, WORLD_POOL_PREFER_PSRAM };
static WorldPoolPlacement world_pool_placement = WORLD_POOL_INTERNAL;
static bool pool_in_psram = false;
static int world_requested_pool_slots = -1; // -1 uses the legacy configuration byte
static size_t worldPsramFreeBytes() {
#if MINESPCLONE_PSRAM_HEAP
  return heap_caps_get_free_size(MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
#else
  return 0;
#endif
}
static size_t worldPsramLargestBlock() {
#if MINESPCLONE_PSRAM_HEAP
  return heap_caps_get_largest_free_block(MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
#else
  return 0;
#endif
}
static bool worldPoolUsesPsram() { return pool_in_psram; }
static void worldSetPoolPlacement(WorldPoolPlacement placement) { world_pool_placement=placement; }
// Optional sidecar: 64 X masks + 64 Z masks per physical pool slot.

// Test seams: compiled only when MINESPCLONE_TEST_HOOKS is defined (never in firmware builds).
#ifdef MINESPCLONE_TEST_HOOKS
static uint32_t (*g_test_now_hook)() = nullptr;   // overrides worldNowMs()
static uint32_t (*g_test_heap_hook)() = nullptr;  // overrides worldFreeHeap()
static int  (*g_test_read_hook)(int32_t gx, int sy, int32_t gz) = nullptr; // <0 forces a scan status
static bool (*g_test_save_fail_hook)(int cx, int cz) = nullptr;            // true forces a column save failure
static uint32_t g_test_heap_low_warnings = 0;
#endif
static inline uint32_t worldNowMs() {
#ifdef MINESPCLONE_TEST_HOOKS
  if (g_test_now_hook) return g_test_now_hook();
#endif
  return millis();
}
// Default idle-timeout scheduler; compile with 0 for the periodic queue.
#ifndef MINESPCLONE_SAVE_DEBOUNCE
#define MINESPCLONE_SAVE_DEBOUNCE 1
#endif
#if MINESPCLONE_SAVE_DEBOUNCE
#ifndef MINESPCLONE_SAVE_IDLE_MS
#define MINESPCLONE_SAVE_IDLE_MS 2000UL
#endif
#ifndef MINESPCLONE_SAVE_MAX_DIRTY_MS
#define MINESPCLONE_SAVE_MAX_DIRTY_MS 10000UL
#endif
struct DirtySaveBatch {
  uint32_t firstMs, lastMs, count, cursor, remaining, drainMs;
  bool draining, retryWait, hadFailure;
};
static DirtySaveBatch dirty_batch={};
static bool dirty_save_debounce_enabled=true; // controlled A/B probe; no new config field
static void dirtyBatchEdited(ChunkColumn& col,int sy) {
  if (!dirty_batch.count) {
    dirty_batch.firstMs=worldNowMs();
    dirty_batch.draining=false;
    dirty_batch.retryWait=false;
  }
  if (!chunkDirty(col,sy)) ++dirty_batch.count;
  dirty_batch.lastMs=worldNowMs();
}
#endif
static inline uint32_t worldFreeHeap() {
#ifdef MINESPCLONE_TEST_HOOKS
  if (g_test_heap_hook) return g_test_heap_hook();
#endif
  return platformFreeHeap();
}

// Aggregated streaming counters. Compiled only with MINESPCLONE_STREAM_STATS (or the test hooks); a
// firmware build without the flag carries no counters and no extra code. One increment per event,
// nothing is logged per event; worldStreamStatsReport() prints one line per report.
#if defined(MINESPCLONE_STREAM_STATS) || defined(MINESPCLONE_TEST_HOOKS)
#define MINESPCLONE_STREAM_STATS_ON 1
struct StreamStats {
  uint32_t load_fail_storage, load_fail_decode, load_fail_gen;   // failed load attempts by result
  uint32_t decode_reread_ok, regenerations;                      // decode: transient re-read ok / clean regen
  uint32_t fail_marked, fail_cleared, fail_peak;                  // failed-chunk set activity / high-water
  uint32_t retry_attempts, retry_success, backoff_doublings;      // slow-retry lane
  uint32_t evict_pool_reserve, evict_load_fallback, evict_blocked; // evictions by reason / failed victim saves
  uint32_t victim_skips, heap_low_pauses;
  uint32_t steps_total, steps_healthy, steps_retry;               // per-tick load-attempt budget use
  uint32_t heap_min_seen, heap_probe_seen;                        // lowest free heap sampled around loads
  uint32_t load_drop_max;                                         // largest (free before - free at a sample) in one load
  uint32_t stack_min_free;                                        // ESP8266 only: lowest free cont stack seen (0 = unknown)
};
static StreamStats g_stream_stats = {};
#define STREAM_STAT(f) (++g_stream_stats.f)
static uint32_t g_probe_heap_before = 0;
// Sample free heap (and free cont-stack on ESP8266) at coarse points of a load. Cannot see transient
// peaks inside LittleFS calls; it bounds what is visible at the engine's own call boundaries.
static void worldLoadProbe();
#else
#define STREAM_STAT(f) ((void)0)
#endif

static uint32_t pool_free_words[(MAX_POOL_SLOTS+31)/32];
static int pool_free_count = 0;
// Half slots for the high plane of subchunks with more than 4 kinds. A slot split into halves is taken from
// the free list; each half is one pool unit (slot * 2 + half). Split slots with a free half are used first.
static uint32_t pool_split_words[(MAX_POOL_SLOTS+31)/32];
static uint32_t pool_half_used_words[2][(MAX_POOL_SLOTS+31)/32];
static uint16_t pool_halves_used = 0;
// Compatibility accessor used by diagnostics and UI code.
static inline int poolFreeCount() { return pool_free_count; }

// Small fixed-size history detects rapid eviction/reload cycles without
// touching the hot voxel-read path; separate per-slot cooldown metadata is
// consulted only during emergency victim selection.
struct PoolRecentEviction {
  int32_t gx, gz;
  int8_t sy;
  uint8_t valid;
  uint32_t when_ms;
};
static PoolRecentEviction pool_recent_evictions[8] = {};
static uint8_t pool_recent_eviction_next = 0;
struct PoolDiag {
  uint32_t loads = 0;
  uint32_t evictions = 0;
  uint32_t recent_reloads = 0;
  uint32_t window_reloads = 0;
  uint32_t window_loads = 0;
};
static PoolDiag g_pool_diag;

// Per-slot short cooldown for chunks most recently loaded by physics. A compact
// 16-bit 100 ms tick plus a validity bit costs about 308 B on ESP8266 and avoids
// a tiny history ring being overwritten during a burst of streaming loads.
static uint16_t pool_slot_physics_tick[MAX_POOL_SLOTS] = {};
static uint32_t pool_slot_physics_valid[(MAX_POOL_SLOTS+31)/32] = {};
static constexpr uint16_t POOL_PHYSICS_PROTECT_TICKS = 20U;

static inline void worldPoolRecordPhysicsRequest(PoolSlot slot,
                                                  const char *request_source) {
  if (slot >= active_pool_slots || !request_source ||
      strcmp(request_source, "physics") != 0) return;
  pool_slot_physics_tick[slot] = (uint16_t)(worldNowMs() / 100UL);   // The world clock, as the check uses
  pool_slot_physics_valid[slot >> 5] |= 1UL << (slot & 31);
}

static inline bool worldPoolSlotRecentlyRequestedByPhysics(PoolSlot slot,
                                                            uint32_t now_ms) {
  if (slot >= active_pool_slots ||
      !(pool_slot_physics_valid[slot >> 5] & (1UL << (slot & 31)))) return false;
  const uint16_t now_tick = (uint16_t)(now_ms / 100UL);
  return (uint16_t)(now_tick - pool_slot_physics_tick[slot]) <=
         POOL_PHYSICS_PROTECT_TICKS;
}

// Protect the chunks intersecting the player's collision body plus one-tick
// movement leads. Horizontal motion is bounded by 0.78 blocks/tick; vertical
// lead follows current velocity because falling speed is not terminal-clamped.
static void worldPlayerProtectionBounds(int &min_x, int &max_x,
                                        int &min_y, int &max_y,
                                        int &min_z, int &max_z) {
  const float horizontal = 0.26f + 0.78f;
  min_x = (int)floorf(player.x - horizontal);
  max_x = (int)floorf(player.x + horizontal);
  min_z = (int)floorf(player.z - horizontal);
  max_z = (int)floorf(player.z + horizontal);
  const float vertical_lead = fabsf(player.vy) * 0.1f + 0.1f;
  min_y = (int)floorf(player.y - vertical_lead);
  max_y = (int)floorf(player.y + 1.65f + vertical_lead);
  if (min_x < 0) min_x = 0;
  if (min_z < 0) min_z = 0;
  if (max_x >= active_world_w) max_x = active_world_w - 1;
  if (max_z >= active_world_d) max_z = active_world_d - 1;
  if (min_y < 0) min_y = 0;
  if (max_y >= active_world_h) max_y = active_world_h - 1;
}

static bool worldSubChunkProtectsPlayer(int cx, int sy, int cz,
                                        int min_x, int max_x,
                                        int min_y, int max_y,
                                        int min_z, int max_z) {
  const int chunk_min_x = cx * CHUNK_W;
  const int chunk_max_x = chunk_min_x + CHUNK_W - 1;
  const int chunk_min_z = cz * CHUNK_W;
  const int chunk_max_z = chunk_min_z + CHUNK_W - 1;
  const int chunk_min_y = sy * CHUNK_W;
  const int chunk_max_y = chunk_min_y + CHUNK_W - 1;
  return chunk_max_x >= min_x && chunk_min_x <= max_x &&
         chunk_max_z >= min_z && chunk_min_z <= max_z &&
         chunk_max_y >= min_y && chunk_min_y <= max_y;
}

static void worldPoolDiagResetWindow() {
  g_pool_diag.window_reloads = g_pool_diag.window_loads = 0;
}

static void worldPoolDiagReset() {
  memset(pool_recent_evictions, 0, sizeof(pool_recent_evictions));
  pool_recent_eviction_next = 0;
  g_pool_diag.loads = g_pool_diag.evictions = g_pool_diag.recent_reloads = 0;
  worldPoolDiagResetWindow();
}

static bool worldPoolDiagRecordLoad(int32_t gx, int sy, int32_t gz) {
  ++g_pool_diag.loads;
  ++g_pool_diag.window_loads;
  const uint32_t now = worldNowMs();   // The scheduler's clock (the same as millis() on the board)
  for (unsigned i = 0; i < sizeof(pool_recent_evictions)/sizeof(pool_recent_evictions[0]); ++i) {
    PoolRecentEviction &entry = pool_recent_evictions[i];
    if (entry.valid && entry.gx == gx && entry.gz == gz && entry.sy == sy &&
        (uint32_t)(now - entry.when_ms) <= 30000UL) {
      entry.valid = 0;
      ++g_pool_diag.recent_reloads;
      ++g_pool_diag.window_reloads;
      return true;
    }
  }
  return false;
}

static void worldPoolDiagRecordEviction(int32_t gx, int sy, int32_t gz) {
  PoolRecentEviction &entry = pool_recent_evictions[pool_recent_eviction_next++ & 7U];
  entry.gx = gx; entry.gz = gz; entry.sy = (int8_t)sy;
  entry.when_ms = worldNowMs(); entry.valid = 1;
  ++g_pool_diag.evictions;
}

static void worldStreamStatsReport();

// Stall diagnostics: worst-case time of the three operations that can freeze a frame.
enum WorldStallKind : uint8_t { STALL_EVICT=0, STALL_SHIFT=1, STALL_TICK=2, STALL_KINDS=3 };
static uint32_t world_stall_max_us[STALL_KINDS] = {};
static uint32_t world_stall_count[STALL_KINDS] = {};
static uint32_t world_stall_total_us[STALL_KINDS] = {};
static const uint32_t WORLD_STALL_LOG_US = 100000UL; // single operations at/above this are logged at once
static void worldStallNote(WorldStallKind kind, uint32_t us, int a, int b) {
  ++world_stall_count[kind]; world_stall_total_us[kind] += us;
  if (us > world_stall_max_us[kind]) world_stall_max_us[kind] = us;
  if (us >= WORLD_STALL_LOG_US)
    platformSerialPrintf("[STALL] %s took %lu ms (%d,%d) heap=%lu B\n",
      kind==STALL_EVICT ? "evict" : kind==STALL_SHIFT ? "ring-shift" : "stream-tick",
      (unsigned long)(us/1000UL), a, b, (unsigned long)platformFreeHeap());
}
static void worldStallReport() {
  platformSerialPrintf("[STALL] window max ms: evict=%lu (n=%lu avg %lu) shift=%lu (n=%lu) tick=%lu (n=%lu, %lu cut by budget)\n",
    (unsigned long)(world_stall_max_us[0]/1000UL), (unsigned long)world_stall_count[0],
    (unsigned long)(world_stall_count[0] ? world_stall_total_us[0]/world_stall_count[0]/1000UL : 0UL),
    (unsigned long)(world_stall_max_us[1]/1000UL), (unsigned long)world_stall_count[1],
    (unsigned long)(world_stall_max_us[2]/1000UL), (unsigned long)world_stall_count[2], (unsigned long)stream_budget_cuts);
  stream_budget_cuts = 0;
  for (int i=0;i<STALL_KINDS;++i) world_stall_max_us[i]=world_stall_count[i]=world_stall_total_us[i]=0;
}

static void resReport(bool reset_window = true);   // residency.h
static void worldPoolDiagReport() {
  const uint32_t loads = g_pool_diag.window_loads;
  const uint32_t reloads = g_pool_diag.window_reloads;
  const unsigned thrash = loads ? (unsigned)((reloads * 100UL) / loads) : 0U;
  const int used = active_pool_slots - poolFreeCount();
  platformSerialPrintf("[POOL] used=%d free=%d/%d loads=%lu evictions=%lu recent-reloads=%lu interval-thrash=%u%%\n",
    used, poolFreeCount(), active_pool_slots,
    (unsigned long)g_pool_diag.loads, (unsigned long)g_pool_diag.evictions,
    (unsigned long)g_pool_diag.recent_reloads, thrash);
  resReport();
  worldStreamStatsReport();
  worldStallReport();
  worldPoolDiagResetWindow();
}
// H-Sweep's small persistent proof table is invalidated at the same
// allocation/store boundaries as the browser Plane slot revisions.
static void hsInvalidateSlot(PoolSlot slot);
static void hsInvalidateAll();
#if defined(ENGINE_BROWSER_LIMITS)
// Fresh IDs for the browser Plane edge cache. Keep these separate from the
// packed pool layout. IDs 1 and 2 are reserved for unknown and known air.
static uint64_t planeSlotRevision[MAX_POOL_SLOTS] = {};
static uint64_t planeNextSlotRevision = 2;
#endif
static inline PoolSlot poolTake() {
  for (int i=0;i<(active_pool_slots+31)/32;++i) {
    uint32_t bits=pool_free_words[i];
    if(bits) {
      const PoolSlot slot=(PoolSlot)(i*32+__builtin_ctz(bits));
      pool_free_words[i]=bits&(bits-1); --pool_free_count;
      hsInvalidateSlot(slot);
#if defined(ENGINE_BROWSER_LIMITS)
      planeSlotRevision[slot]=++planeNextSlotRevision;
#endif
      return slot;
    }
  }
  return INVALID_SLOT;
}
static inline void poolRelease(PoolSlot slot) {
  if(slot>=active_pool_slots) return;
  pool_slot_physics_valid[slot >> 5] &= ~(1UL << (slot & 31));
  uint32_t bit=1U<<(slot&31); uint32_t &word=pool_free_words[slot>>5];
  if(!(word&bit)) { word|=bit; ++pool_free_count; }
}
static inline int poolSplitSlots() {
  int n = 0;
  for (int i=0;i<(active_pool_slots+31)/32;++i) n += __builtin_popcount(pool_split_words[i]);
  return n;
}
// Free pool space in half slots: free slots twice, plus the open halves of split slots.
static inline int poolFreeHalves() { return poolFreeCount() * 2 + poolSplitSlots() * 2 - (int)pool_halves_used; }
static inline bool poolHalfFree() {
  for (int i=0;i<(active_pool_slots+31)/32;++i)
    if (pool_split_words[i] & ~(pool_half_used_words[0][i] & pool_half_used_words[1][i])) return true;
  return false;
}
// One half slot: 1 + its pool unit, 0 when none is free.
static uint16_t poolHalfTake() {
  for (int i=0;i<(active_pool_slots+31)/32;++i) {
    const uint32_t open = pool_split_words[i] & ~(pool_half_used_words[0][i] & pool_half_used_words[1][i]);
    if (!open) continue;
    const unsigned bit = __builtin_ctz(open);
    const int h = (pool_half_used_words[0][i] >> bit) & 1U;   // half 0 taken: use half 1
    pool_half_used_words[h][i] |= 1U << bit;
    ++pool_halves_used;
    FLASH_MIRROR_INVALIDATE((uint16_t)(((i * 32 + bit) << 1) + h + 1));
    return (uint16_t)(((i * 32 + bit) << 1) + h + 1);
  }
  const PoolSlot slot = poolTake();
  if (slot == INVALID_SLOT) return 0;
  pool_split_words[slot >> 5] |= 1U << (slot & 31);
  pool_half_used_words[0][slot >> 5] |= 1U << (slot & 31);
  ++pool_halves_used;
  FLASH_MIRROR_INVALIDATE((uint16_t)((slot << 1) + 1));
  return (uint16_t)((slot << 1) + 1);
}
static void poolHalfRelease(uint16_t hi) {
  if (!hi) return;
  const unsigned unit = hi - 1U, slot = unit >> 1, h = unit & 1U;
  const uint32_t bit = 1U << (slot & 31);
  FLASH_MIRROR_INVALIDATE(hi);
  if (slot >= (unsigned)active_pool_slots || !(pool_split_words[slot >> 5] & bit)) return;
  if (pool_half_used_words[h][slot >> 5] & bit) { pool_half_used_words[h][slot >> 5] &= ~bit; --pool_halves_used; }
  if (!((pool_half_used_words[0][slot >> 5] | pool_half_used_words[1][slot >> 5]) & bit)) {
    pool_split_words[slot >> 5] &= ~bit;
    poolRelease((PoolSlot)slot);
  }
}
static void poolResetFree() {
  FLASH_CACHE_WORLD_RESET();
  hsInvalidateAll();
  memset(pool_split_words,0,sizeof(pool_split_words));
  memset(pool_half_used_words,0,sizeof(pool_half_used_words));
  pool_halves_used=0;
  memset(pool_free_words,0,sizeof(pool_free_words));
  memset(pool_slot_physics_tick,0,sizeof(pool_slot_physics_tick));
  memset(pool_slot_physics_valid,0,sizeof(pool_slot_physics_valid));
  for(int i=0;i<active_pool_slots;++i) pool_free_words[i>>5]|=1U<<(i&31);
  pool_free_count=active_pool_slots;
}
static ChunkColumn *world_cols = nullptr;
static uint8_t *world_fail = nullptr;
static uint8_t *world_cone = nullptr;
static void *world_window_memory = nullptr;
static int world_window_capacity = 0;
static unsigned world_window_banks=1;

static int32_t stream_offset_x = 0;
static int32_t stream_offset_z = 0;
static int     ring_origin_cx  = 0;
static int     ring_origin_cz  = 0;
// Runtime-only debug control. Freezing pauses automatic loading and emergency
// pool eviction; ring-window shifts still save and release outgoing columns.
static bool world_chunks_frozen = false;

// ============================================================================
// 5. SPARSE SUB-CHUNK SLAB POOL, TOROIDAL RING & LITTLEFS PERSISTENCE
// ============================================================================
// Pool slots are packed (types.h SubChunk). The common case, a subchunk of at most 4 kinds, stays a few
// instructions and always inlined (an outlined read shared an iCache set with sweepShade and the Vertical
// Sweep loop on nonos8266); one with more kinds reads its high bits out of line. Renderers read a voxel only where
// a ray hits a block (the pyramid answers empty space), about 9,600 reads in an HDDA or Vertical Sweep frame.
static inline const uint8_t *poolHalfBytes(uint16_t hi) {
  return (const uint8_t *)subchunk_pool + (uint32_t)(hi - 1U) * POOL_HALF_BYTES;
}
static uint8_t __attribute__((noinline)) subchunkGetVoxelFull(const SubChunk *sc, int idx, int ly, unsigned low) {
  const unsigned sh = (unsigned)(idx & 3) << 1;
  const uint8_t *hp = ly < 7 ? poolHalfBytes(sc->hi) + (ly << 4) : sc->hi7;
  return (uint8_t)(low | (((hp[(idx >> 2) & 15] >> sh) & 3U) << 2));
}
static inline __attribute__((always_inline)) uint8_t subchunkGetVoxel(const SubChunk *sc, int lx, int ly, int lz) {
  const int idx = (ly << 6) | (lz << 3) | lx;
  const unsigned low = (sc->plane[idx >> 2] >> ((idx & 3) << 1)) & 3U;
  if (__builtin_expect(sc->hi != 0, 0)) return subchunkGetVoxelFull(sc, idx, ly, low);
  return sc->pal[low];
}

// Staging subchunks (generation, storage records, edits): the plain 4-bit layout.
static inline uint8_t subchunkGetVoxel(const RawSubChunk *sc, int lx, int ly, int lz) {
  int idx = (ly << 6) | (lz << 3) | lx;
  uint8_t packed = sc->voxels[idx >> 1];
  return (idx & 1) ? (packed >> 4) : (packed & 0x0F);
}
static inline void subchunkSetVoxelRaw(RawSubChunk *sc, int lx, int ly, int lz, uint8_t id) {
  int idx = (ly << 6) | (lz << 3) | lx;
  uint8_t &packed = sc->voxels[idx >> 1];
  if (idx & 1) packed = (packed & 0x0F) | ((id & 0x0F) << 4);
  else         packed = (packed & 0xF0) | (id & 0x0F);
}
static void subchunkRebuildPyramid(RawSubChunk *sc) {
  sc->l3 = 0;
  for (int i = 0; i < 256; ++i) if (sc->voxels[i]) { sc->l3 = 1; break; }
}
static inline uint8_t rawVoxelAt(const uint8_t raw[256], int i) {
  const uint8_t p = raw[i >> 1];
  return (i & 1) ? (uint8_t)(p >> 4) : (uint8_t)(p & 0x0F);
}

// The pyramid (empty-space summaries) of a pool slot, from the subchunk's raw voxels.
static void subchunkRebuildPyramidRaw(SubChunk *sc, const uint8_t raw[256]) {
  memset(sc->vertical_mask, 0, sizeof(sc->vertical_mask));
  memset(sc->y4, 0, sizeof(sc->y4));
  memset(sc->y2, 0, sizeof(sc->y2));
  sc->l3 = 0;
  sc->y_summary = 0;
  for (int i = 0; i < 512; ++i) {
    if (!rawVoxelAt(raw, i)) continue;
    const int lx = i & 7, lz = (i >> 3) & 7, ly = i >> 6;
    sc->vertical_mask[(lz << 3) | lx] |= (uint8_t)(1U << ly);
    sc->y4[((lz >> 2) << 1) | (lx >> 2)] |= (uint8_t)(1U << ly);
    sc->y2[((lz >> 1) << 2) | (lx >> 1)] |= (uint8_t)(1U << ly);
    sc->l3 = 1;
    sc->y_summary |= (uint8_t)(1U << ly);
  }
}
// A pool slot back to raw voxels (saves, checks, edits).
static void subchunkUnpack(const SubChunk *sc, uint8_t raw[256]) {
  for (int i = 0; i < 256; ++i) {
    const int a = i << 1;
    const uint8_t lo = subchunkGetVoxel(sc, a & 7, a >> 6, (a >> 3) & 7);
    const uint8_t hi = subchunkGetVoxel(sc, (a + 1) & 7, (a + 1) >> 6, ((a + 1) >> 3) & 7);
    raw[i] = (uint8_t)(lo | (hi << 4));
  }
}
static bool subchunkMatchesRaw(const SubChunk *sc, const uint8_t raw[256]) {
  for (int i = 0; i < 512; ++i) if (subchunkGetVoxel(sc, i & 7, i >> 6, (i >> 3) & 7) != rawVoxelAt(raw, i)) return false;
  return true;
}
// Kinds in raw voxels (air counts), up to 5; the first 4 in pal (first seen first).
static int rawKinds(const uint8_t raw[256], uint8_t pal[4]) {
  uint16_t seen = 0; int n = 0;
  for (int i = 0; i < 512; ++i) {
    const uint8_t b = rawVoxelAt(raw, i);
    if (seen & (1U << b)) continue;
    seen |= (uint16_t)(1U << b);
    if (n < 4) pal[n] = b;
    if (++n > 4) return n;
  }
  return n;
}

// Put raw voxels into a pool slot, packed when they hold at most 4 kinds. A full subchunk needs a half slot: kept
// if it has one, else taken (false when none is free; the slot is then unchanged). A packed one gives its half back.
static bool subchunkStore(SubChunk *sc, const uint8_t raw[256]) {
  uint8_t pal[4] = {0, 0, 0, 0};
  const bool full = rawKinds(raw, pal) > 4;
  uint16_t hi = sc->hi;
  if (full && !hi) { hi = poolHalfTake(); if (!hi) return false; }
  if (!full && hi) { poolHalfRelease(hi); hi = 0; }
  sc->hi = hi;
  memset(sc->plane, 0, sizeof(sc->plane));
  if (full) {
    uint8_t *half = (uint8_t *)poolHalfBytes(hi);
    memset(half, 0, 112); memset(sc->hi7, 0, sizeof(sc->hi7));
    for (int i = 0; i < 512; ++i) {
      const uint8_t b = rawVoxelAt(raw, i); const unsigned sh = (unsigned)(i & 3) << 1;
      sc->plane[i >> 2] |= (uint8_t)((b & 3U) << sh);
      uint8_t *hp = (i >> 6) < 7 ? half + ((i >> 6) << 4) : sc->hi7;
      hp[(i >> 2) & 15] |= (uint8_t)(((b >> 2) & 3U) << sh);
    }
    memset(sc->pal, 0, sizeof(sc->pal));
  } else {
    memcpy(sc->pal, pal, sizeof(pal));
    for (int i = 0; i < 512; ++i) {
      const uint8_t b = rawVoxelAt(raw, i); unsigned k = 0; while (pal[k] != b) ++k;
      sc->plane[i >> 2] |= (uint8_t)(k << ((i & 3) << 1));
    }
  }
  subchunkRebuildPyramidRaw(sc, raw);
  hsInvalidateSlot(PoolSlot(sc-subchunk_pool));
#if defined(ENGINE_BROWSER_LIMITS)
  planeSlotRevision[sc-subchunk_pool]=++planeNextSlotRevision;
#endif
  return true;
}
// Give a slot back, with its half slot.
static void poolReleaseSub(PoolSlot slot) {
  if (slot >= active_pool_slots) return;
  SubChunk &sc = subchunk_pool[slot];
  if (sc.hi) { poolHalfRelease(sc.hi); sc.hi = 0; }
  poolRelease(slot);
}
// A slot for raw voxels, keeping `reserve` free slots: one more when it needs a half and no split slot has one.
static PoolSlot poolTakeFor(const uint8_t raw[256], int reserve) {
  uint8_t pal[4];
  const int need = 1 + (rawKinds(raw, pal) > 4 && !poolHalfFree() ? 1 : 0);
  if (poolFreeCount() - need < reserve) return INVALID_SLOT;
  const PoolSlot slot = poolTake();
  if (slot == INVALID_SLOT) return INVALID_SLOT;
  SubChunk &sc = subchunk_pool[slot];
  sc.hi = 0;
  if (!subchunkStore(&sc, raw)) { poolRelease(slot); return INVALID_SLOT; }
  return slot;
}

// Exact binary, inline and full surface records are enabled by default. Tags
// retain the original pair-index width even on the 252-pair ESP8266 pool.
static bool world_binary_pool_enabled = true;
static bool world_inline_pool_enabled = true;
// -1 disabled, 0/3/full cap (14 ordinary / 11 surface). No change to saves.
static int8_t world_surface_cap = 14;
static inline bool worldHalfCodecEnabled() {
  return world_binary_pool_enabled || world_surface_cap >= 0;
}
// The tag, not the reference value, selects the format (including 0xFF).
static inline uint8_t inlineSlabEncode(uint8_t material,int height) {
  return (uint8_t)((material<<3)|(height-1));
}
static inline uint8_t inlineSlabVoxel(uint8_t ref,int y) {
  return y<=int(ref&7)?ref>>3:0;
}
static inline uint8_t inlineSlabMask(uint8_t ref) {
  return (uint8_t)((1U<<((ref&7)+1))-1U);
}
static bool inlineSlabFind(const uint8_t raw[256],uint8_t &ref) {
  const uint8_t material=raw[0]&15;
  if(!material)return false;
  const uint8_t both=(uint8_t)(material|(material<<4));
  int height=0;
  for(int y=0;y<8;++y) {
    const uint8_t expected=raw[y*32];
    if(expected!=both && expected!=0)return false;
    if(expected && height!=y)return false;
    for(int i=0;i<32;++i)if(raw[y*32+i]!=expected)return false;
    if(expected)++height;
  }
  ref=inlineSlabEncode(material,height);return true;
}
static inline void chunkWriteInline(ChunkColumn &col,int sy,uint8_t ref) {
  chunkSlot(col,sy)=ref;chunkSetBinaryTag(col,sy,3);
}
struct alignas(4) BinarySubChunk {
  uint8_t bits[64], y4[4], y2[16], y_summary, l3, pal[2];
  uint8_t payload[31], mode; // sorted 17-bit exceptions, surface top flags

};
static_assert(sizeof(BinarySubChunk)==POOL_HALF_BYTES,"binary record must fit one unit");
static_assert(__builtin_offsetof(BinarySubChunk,payload)==88 && __builtin_offsetof(BinarySubChunk,mode)==119,"half record layout");
// Both palette IDs are bytes. The live raw/save codec still supports 0..15.
template<class VoxelAt>
static void binaryStoreFrom(BinarySubChunk &b,VoxelAt voxelAt,uint8_t a,uint8_t c) {
  memset(&b,0,sizeof b); b.pal[0]=a; b.pal[1]=c;
  for(int i=0;i<512;++i) {
    const uint8_t id=voxelAt(i); const int x=i&7,z=(i>>3)&7,y=i>>6;
    const uint8_t bit=(uint8_t)(1U<<y);
    if(a!=c && id==c) b.bits[z*8+x]|=bit;
    if(id) { b.y4[(z>>2)*2+(x>>2)]|=bit; b.y2[(z>>1)*4+(x>>1)]|=bit; b.y_summary|=bit; b.l3=1; }
  }
}
static void binaryStore(BinarySubChunk &b,const uint8_t raw[256],uint8_t a,uint8_t c) {
  binaryStoreFrom(b,[&](int i){return rawVoxelAt(raw,i);},a,c);
}
#include "surface_pool.h"
static inline uint8_t binaryVoxel(const BinarySubChunk &b,int x,int y,int z) {
  const int c=z*8+x;
  if(__builtin_expect(b.mode!=0,0)) return surfacePoolVoxel(b,c,y);
  return b.pal[(b.bits[c]>>y)&1U];
}
static inline uint8_t binaryVertical(const BinarySubChunk &b,int x,int z) {
  if(b.mode&128U) return b.bits[z*8+x];
  if(b.pal[0] && b.pal[1]) return 255;
  return b.pal[0] ? (uint8_t)~b.bits[z*8+x] : b.bits[z*8+x];
}
#include "flash_mirror.h"
static inline uint16_t chunkHalf(const ChunkColumn& c,int sy) {
  return (uint16_t)(2U*chunkSlot(c,sy)+chunkBinaryTag(c,sy));
}
static inline BinarySubChunk *binaryHalf(uint16_t h) {
  return (BinarySubChunk*)poolHalfBytes(h);
}
static inline const BinarySubChunk& chunkBinary(const ChunkColumn& c,int sy) {
  return *binaryHalf(chunkHalf(c,sy));
}
static inline const SubChunk& chunkFull(const ChunkColumn& c,int sy) {
  return subchunk_pool[chunkSlot(c,sy)];
}
static inline uint8_t chunkVoxel(const ChunkColumn& c,int sy,int x,int y,int z) {
  if(chunkInline(c,sy)){
#if MINESPCLONE_FLASH_CACHE
    if(chunkSlot(c,sy)&0x80U)return flashMirrorVoxel(flashTierRec((uint8_t)chunkSlot(c,sy)),x,y,z);
#endif
    return inlineSlabVoxel((uint8_t)chunkSlot(c,sy),y);
  }
#if MINESPCLONE_FLASH_CACHE
  if(chunkBinaryTag(c,sy)) { if(const uint32_t *m=flashMirrorRec(chunkHalf(c,sy))) return flashMirrorVoxel(m,x,y,z); }
#endif
  return chunkBinaryTag(c,sy) ? binaryVoxel(chunkBinary(c,sy),x,y,z)
                              : subchunkGetVoxel(&chunkFull(c,sy),x,y,z);
}
static inline uint8_t chunkYMask(const ChunkColumn& c,int sy) {
  if(chunkInline(c,sy)){
#if MINESPCLONE_FLASH_CACHE
    if(chunkSlot(c,sy)&0x80U)return flashcache::mappedByte(flashTierRec((uint8_t)chunkSlot(c,sy)),84);
#endif
    return inlineSlabMask((uint8_t)chunkSlot(c,sy));
  }
#if MINESPCLONE_FLASH_CACHE
  if(chunkBinaryTag(c,sy)) { if(const uint32_t *m=flashMirrorRec(chunkHalf(c,sy))) return flashcache::mappedByte(m,84); }
#endif
  return chunkBinaryTag(c,sy)?chunkBinary(c,sy).y_summary:chunkFull(c,sy).y_summary;
}
static inline uint8_t chunkVertical(const ChunkColumn& c,int sy,int x,int z) {
  if(chunkInline(c,sy)){
#if MINESPCLONE_FLASH_CACHE
    if(chunkSlot(c,sy)&0x80U)return flashMirrorVertical(flashTierRec((uint8_t)chunkSlot(c,sy)),x,z);
#endif
    return inlineSlabMask((uint8_t)chunkSlot(c,sy));
  }
#if MINESPCLONE_FLASH_CACHE
  if(chunkBinaryTag(c,sy)) { if(const uint32_t *m=flashMirrorRec(chunkHalf(c,sy))) return flashMirrorVertical(m,x,z); }
#endif
  return chunkBinaryTag(c,sy)?binaryVertical(chunkBinary(c,sy),x,z):chunkFull(c,sy).vertical_mask[z*8+x];
}
static inline uint8_t chunkCoarse(const ChunkColumn& c,int sy,int size,int x,int z) {
  if(chunkInline(c,sy)){
#if MINESPCLONE_FLASH_CACHE
    if(chunkSlot(c,sy)&0x80U)return flashMirrorCoarse(flashTierRec((uint8_t)chunkSlot(c,sy)),size,x,z);
#endif
    return inlineSlabMask((uint8_t)chunkSlot(c,sy));
  }
  if(chunkBinaryTag(c,sy)) {
#if MINESPCLONE_FLASH_CACHE
    if(const uint32_t *m=flashMirrorRec(chunkHalf(c,sy))) return flashMirrorCoarse(m,size,x,z);
#endif
    const auto &b=chunkBinary(c,sy);
    return size==8?b.y_summary:size==4?b.y4[(z>>2)*2+(x>>2)]:b.y2[(z>>1)*4+(x>>1)];
  }
  const auto &b=chunkFull(c,sy);
  return size==8?b.y_summary:size==4?b.y4[(z>>2)*2+(x>>2)]:b.y2[(z>>1)*4+(x>>1)];
}
static inline bool chunkExtended(const ChunkColumn& c,int sy) {
  return !chunkBinaryTag(c,sy) && chunkFull(c,sy).hi!=0;
}
static void chunkUnpack(const ChunkColumn& c,int sy,uint8_t raw[256]) {
#if MINESPCLONE_FLASH_CACHE
  if(chunkFlashRef(c,sy)) {   // copy the mapped record out with word loads, then decode it like a RAM half
    uint32_t copy[flashcache::PAYLOAD_WORDS]; flashcache::copyOut(flashTierRec((uint8_t)chunkSlot(c,sy)),copy,flashcache::PAYLOAD_WORDS);
    const BinarySubChunk &b=*(const BinarySubChunk*)copy;
    for(int i=0;i<256;++i) { int x=(i*2)&7,z=(i>>2)&7,y=i>>5; raw[i]=(uint8_t)(binaryVoxel(b,x,y,z)|(binaryVoxel(b,x+1,y,z)<<4)); }
    return;
  }
#endif
  if(chunkInline(c,sy)) {
    const uint8_t ref=(uint8_t)chunkSlot(c,sy),id=ref>>3;
    const unsigned bytes=((ref&7)+1)*32;
    memset(raw,id|(id<<4),bytes);memset(raw+bytes,0,256-bytes);return;
  }
  if(!chunkBinaryTag(c,sy)) { subchunkUnpack(&chunkFull(c,sy),raw); return; }
  const auto &b=chunkBinary(c,sy);
  for(int i=0;i<256;++i) {
    int x=(i*2)&7,z=(i>>2)&7,y=i>>5;
    raw[i]=(uint8_t)(binaryVoxel(b,x,y,z)|(binaryVoxel(b,x+1,y,z)<<4));
  }
}
static bool chunkMatchesRaw(const ChunkColumn& c,int sy,const uint8_t raw[256]) {
#if MINESPCLONE_FLASH_CACHE
  if(chunkFlashRef(c,sy)) {
    uint32_t copy[flashcache::PAYLOAD_WORDS]; flashcache::copyOut(flashTierRec((uint8_t)chunkSlot(c,sy)),copy,flashcache::PAYLOAD_WORDS);
    const BinarySubChunk &b=*(const BinarySubChunk*)copy;
    for(int i=0;i<512;++i) if(binaryVoxel(b,i&7,i>>6,(i>>3)&7)!=rawVoxelAt(raw,i))return false;
    return true;
  }
#endif
  if(chunkInline(c,sy)) {uint8_t ref;return inlineSlabFind(raw,ref)&&ref==chunkSlot(c,sy);}
  if(!chunkBinaryTag(c,sy)) return subchunkMatchesRaw(&chunkFull(c,sy),raw);
  const auto &b=chunkBinary(c,sy);
  for(int i=0;i<512;++i)
    if(binaryVoxel(b,i&7,i>>6,(i>>3)&7)!=rawVoxelAt(raw,i))return false;
  return true;
}
static inline void chunkBumpRevision(PoolSlot slot) {
  hsInvalidateSlot(slot);
  FLASH_MIRROR_INVALIDATE((uint16_t)(2U*slot+1U)); FLASH_MIRROR_INVALIDATE((uint16_t)(2U*slot+2U));
#if defined(ENGINE_BROWSER_LIMITS)
  planeSlotRevision[slot]=++planeNextSlotRevision; // conservative: invalidates both siblings
#else
  (void)slot;
#endif
}
static inline void chunkWriteBinary(ChunkColumn &col,int sy,uint16_t half,const uint8_t raw[256],const SurfacePoolChoice &choice) {
  FLASH_MIRROR_INVALIDATE(half);
  if(!choice.surface && !choice.count) binaryStore(*binaryHalf(half),raw,choice.a,choice.b);
  else surfacePoolStore(*binaryHalf(half),raw,choice);
  chunkSlot(col,sy)=(PoolSlot)((half-1)>>1);
  chunkSetBinaryTag(col,sy,(uint8_t)(1+((half-1)&1)));
  chunkBumpRevision(chunkSlot(col,sy));
}
static bool chunkChooseHalf(const uint8_t raw[256],int kinds,const uint8_t pal[4],SurfacePoolChoice &choice) {
  if(kinds<=2) { choice={pal[0],kinds==1?pal[0]:pal[1],0,false};return true; }
  return world_surface_cap>=0 && surfacePoolChoose(raw,world_surface_cap,choice);
}
// Assign a record only on success. The caller publishes residency/dirty bits.
static bool chunkTakeRecord(ChunkColumn &col,int sy,const uint8_t raw[256],int reserve) {
  uint8_t ref;
  if(world_inline_pool_enabled && inlineSlabFind(raw,ref)){chunkWriteInline(col,sy,ref);return true;}
  uint8_t pal[4]={}; const int kinds=worldHalfCodecEnabled()?rawKinds(raw,pal):5;
  SurfacePoolChoice choice;
  if(worldHalfCodecEnabled() && chunkChooseHalf(raw,kinds,pal,choice)) {
    if(!poolHalfFree() && poolFreeCount()<=reserve) return false;
    const uint16_t half=poolHalfTake(); if(!half) return false;
    chunkWriteBinary(col,sy,half,raw,choice);
    return true;
  }
  const PoolSlot slot=poolTakeFor(raw,reserve);
  if(slot==INVALID_SLOT)return false;
  chunkSlot(col,sy)=slot; chunkSetBinaryTag(col,sy,0);
  return true;
}
static void chunkReleaseRecord(ChunkColumn &col,int sy) {
  const PoolSlot slot=chunkSlot(col,sy);
#if MINESPCLONE_FLASH_CACHE
  if(chunkFlashRef(col,sy)) flashTierFree((uint8_t)slot);
#endif
  if(!chunkInline(col,sy) && slot<active_pool_slots) {
    if(chunkBinaryTag(col,sy)) { poolHalfRelease(chunkHalf(col,sy)); chunkBumpRevision(slot); }
    else poolReleaseSub(slot);
  }
  chunkSlot(col,sy)=INVALID_SLOT; chunkSetBinaryTag(col,sy,0);
}
static bool chunkReplaceRecordImpl(ChunkColumn &col,int sy,const uint8_t raw[256],int reserve) {
  const PoolSlot slot=chunkSlot(col,sy); const uint8_t tag=chunkBinaryTag(col,sy);
  uint8_t ref;
  if((world_inline_pool_enabled || tag==3) && inlineSlabFind(raw,ref)) {
    chunkReleaseRecord(col,sy);chunkWriteInline(col,sy,ref);return true;
  }
  if(tag==3) {
    // Take only publishes the new reference on success; failed promotion
    // leaves the complete old slab and dirty bit intact.
    return chunkTakeRecord(col,sy,raw,reserve);
  }
  uint8_t pal[4]={}; const int kinds=(tag || worldHalfCodecEnabled())?rawKinds(raw,pal):5;
  SurfacePoolChoice choice;
  const bool halfFits=(tag || worldHalfCodecEnabled()) && chunkChooseHalf(raw,kinds,pal,choice);
  if(tag) {
    if(halfFits) {
      chunkWriteBinary(col,sy,chunkHalf(col,sy),raw,choice);
      return true;
    }
    const unsigned w=slot>>5; const uint32_t bit=1U<<(slot&31);
    // Pure packed growth can claim its unowned sibling without any allocation
    // or failure point. Extended growth stages a separate pair + overflow.
    if(kinds<=4 && !(pool_half_used_words[2-tag][w]&bit)) {
      pool_half_used_words[tag-1][w]&=~bit; --pool_halves_used;
      pool_split_words[w]&=~bit;
      chunkSetBinaryTag(col,sy,0); subchunk_pool[slot].hi=0;
      return subchunkStore(&subchunk_pool[slot],raw);
    }
    // Allocate the replacement first: failure leaves owner, payload and dirty bit intact.
    const uint16_t oldHalf=chunkHalf(col,sy);
    const PoolSlot replacement=poolTakeFor(raw,reserve);
    if(replacement==INVALID_SLOT)return false;
    chunkSlot(col,sy)=replacement; chunkSetBinaryTag(col,sy,0);
    poolHalfRelease(oldHalf); chunkBumpRevision(slot);
    return true;
  }
  if(halfFits) {
    SubChunk &old=subchunk_pool[slot];
    if(old.hi) poolHalfRelease(old.hi);
    const unsigned w=slot>>5; const uint32_t bit=1U<<(slot&31);
    pool_split_words[w]|=bit; pool_half_used_words[0][w]|=bit; ++pool_halves_used;
    chunkWriteBinary(col,sy,(uint16_t)(2U*slot+1),raw,choice);
    return true;
  }
  return subchunkStore(&subchunk_pool[slot],raw);
}

// A flash-resident chunk is replaced like an inline slab; its entry is freed once the new record is in place.
static bool chunkReplaceRecord(ChunkColumn &col,int sy,const uint8_t raw[256],int reserve) {
#if MINESPCLONE_FLASH_CACHE
  if(chunkFlashRef(col,sy)) {
    const uint8_t old=(uint8_t)chunkSlot(col,sy);
    const bool ok=chunkReplaceRecordImpl(col,sy,raw,reserve);
    if(ok) flashTierFree(old);
    return ok;
  }
#endif
  return chunkReplaceRecordImpl(col,sy,raw,reserve);
}

static inline int32_t worldRegionCoord(int32_t v){return v>=0?v/4:-1-(-(v+1))/4;}
static void worldLogRegionAccess(int32_t gx,int32_t gz,int sy);
static void worldLogSlotEvent(const char* action,int32_t gx,int sy,int32_t gz,int32_t rx,int32_t rz,PoolSlot slot);

static inline ChunkColumn & IRAM_TIER2 getRingColumn(int cx, int cz) {
  int rx = cx + ring_origin_cx;
  while (rx >= active_cols_xz) rx -= active_cols_xz;
  while (rx < 0) rx += active_cols_xz;
  int rz = cz + ring_origin_cz;
  while (rz >= active_cols_xz) rz -= active_cols_xz;
  while (rz < 0) rz += active_cols_xz;
  return world_cols[((rz) * active_cols_xz + (rx))*(active_sub_y/4)];
}
#include "flash_tier.h"
static inline unsigned chunkColumnDirty(const ChunkColumn& col) {
  unsigned bits=0;for(int b=0;b<active_sub_y/4;++b)bits|=unsigned((&col)[b].dirty)<<(4*b);return bits;
}
static inline unsigned chunkColumnNonempty(const ChunkColumn& col) {
  unsigned bits=0;for(int b=0;b<active_sub_y/4;++b)bits|=unsigned((&col)[b].nonempty_mask)<<(4*b);return bits;
}
#include "residency.h"   // R0: Residency metrics; needs getRingColumn()
