#pragma once

// Arduino ESP32 exposes the initialized external heap through ESP-IDF.
#if defined(MINESPCLONE_TEST_PSRAM) && defined(MINESPCLONE_TEST_HOOKS)
#define MINESPCLONE_PSRAM_HEAP 1
#elif defined(ESP32) && defined(ARDUINO_ARCH_ESP32) && !defined(MINESPCLONE_NOSDK32)
#include <esp_heap_caps.h>
#define MINESPCLONE_PSRAM_HEAP 1
#else
#define MINESPCLONE_PSRAM_HEAP 0
#endif
#include "../core/platform_flash.h"
#include "../core/iram_tiers.h"
// World residency, pool, voxel access, streaming and lifecycle; requires shared engine state.
// ============================================================================
// 2. WORLD, BLOCK & SPARSE SUB-CHUNK ARCHITECTURE CONSTANTS
// ============================================================================
// V63fn: terrain generation jobs for a worker on another core (ESP32; host tests set it to 1). See genJobSubmit().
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
// V64d (R3): Engine > Load order. 1 View (default): protection bubble, ray demand, view cone, rest, nearest first
// within each. 0 Nearest: the V63 nearest-first order, kept to compare on the board. EEPROM +22 (V63hr keeps sky clouds at +23).
static uint8_t stream_order_view = 1;
// V63bc: time budget per physics streaming tick. After the first load, no further load starts once this much
// time has passed, so a tick cannot stack 3-4 heavy (33-45 ms) chunk generations into one 100-190 ms frame.
// One load always runs, so streaming never stops; one heavy chunk can still take ~45 ms on its own.
static const uint8_t STREAM_BUDGET_MS[] = {0, 5, 10, 15, 20, 30, 50};   // 0 = no limit (old behaviour)
static const uint8_t STREAM_BUDGET_COUNT = sizeof(STREAM_BUDGET_MS);
static const uint8_t STREAM_BUDGET_DEFAULT = 3;                          // 15 ms
static uint8_t stream_budget_index = STREAM_BUDGET_DEFAULT;
static uint32_t stream_budget_cuts = 0;                                  // ticks ended early by the budget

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
// V64at: half slots for the high plane of subchunks with more than 4 kinds. A slot split into halves is taken from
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
static uint32_t pool_diag_loads = 0;
static uint32_t pool_diag_evictions = 0;
static uint32_t pool_diag_recent_reloads = 0;
static uint32_t pool_diag_window_reloads = 0;
static uint32_t pool_diag_window_loads = 0;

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
  pool_slot_physics_tick[slot] = (uint16_t)(worldNowMs() / 100UL);   // V64d: the world clock, as the check uses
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
  pool_diag_window_reloads = pool_diag_window_loads = 0;
}

static void worldPoolDiagReset() {
  memset(pool_recent_evictions, 0, sizeof(pool_recent_evictions));
  pool_recent_eviction_next = 0;
  pool_diag_loads = pool_diag_evictions = pool_diag_recent_reloads = 0;
  worldPoolDiagResetWindow();
}

static bool worldPoolDiagRecordLoad(int32_t gx, int sy, int32_t gz) {
  ++pool_diag_loads;
  ++pool_diag_window_loads;
  const uint32_t now = worldNowMs();   // V64h: the scheduler's clock (the same as millis() on the board)
  for (unsigned i = 0; i < sizeof(pool_recent_evictions)/sizeof(pool_recent_evictions[0]); ++i) {
    PoolRecentEviction &entry = pool_recent_evictions[i];
    if (entry.valid && entry.gx == gx && entry.gz == gz && entry.sy == sy &&
        (uint32_t)(now - entry.when_ms) <= 30000UL) {
      entry.valid = 0;
      ++pool_diag_recent_reloads;
      ++pool_diag_window_reloads;
      return true;
    }
  }
  return false;
}

static void worldPoolDiagRecordEviction(int32_t gx, int sy, int32_t gz) {
  PoolRecentEviction &entry = pool_recent_evictions[pool_recent_eviction_next++ & 7U];
  entry.gx = gx; entry.gz = gz; entry.sy = (int8_t)sy;
  entry.when_ms = worldNowMs(); entry.valid = 1;
  ++pool_diag_evictions;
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

static void resReport(bool reset_window = true);   // V64a, residency.h
static void worldPoolDiagReport() {
  const uint32_t loads = pool_diag_window_loads;
  const uint32_t reloads = pool_diag_window_reloads;
  const unsigned thrash = loads ? (unsigned)((reloads * 100UL) / loads) : 0U;
  const int used = active_pool_slots - poolFreeCount();
  platformSerialPrintf("[POOL] used=%d free=%d/%d loads=%lu evictions=%lu recent-reloads=%lu interval-thrash=%u%%\n",
    used, poolFreeCount(), active_pool_slots,
    (unsigned long)pool_diag_loads, (unsigned long)pool_diag_evictions,
    (unsigned long)pool_diag_recent_reloads, thrash);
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
    return (uint16_t)(((i * 32 + bit) << 1) + h + 1);
  }
  const PoolSlot slot = poolTake();
  if (slot == INVALID_SLOT) return 0;
  pool_split_words[slot >> 5] |= 1U << (slot & 31);
  pool_half_used_words[0][slot >> 5] |= 1U << (slot & 31);
  ++pool_halves_used;
  return (uint16_t)((slot << 1) + 1);
}
static void poolHalfRelease(uint16_t hi) {
  if (!hi) return;
  const unsigned unit = hi - 1U, slot = unit >> 1, h = unit & 1U;
  const uint32_t bit = 1U << (slot & 31);
  if (slot >= (unsigned)active_pool_slots || !(pool_split_words[slot >> 5] & bit)) return;
  if (pool_half_used_words[h][slot >> 5] & bit) { pool_half_used_words[h][slot >> 5] &= ~bit; --pool_halves_used; }
  if (!((pool_half_used_words[0][slot >> 5] | pool_half_used_words[1][slot >> 5]) & bit)) {
    pool_split_words[slot >> 5] &= ~bit;
    poolRelease((PoolSlot)slot);
  }
}
static void poolResetFree() {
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
// V64at: pool slots are packed (types.h SubChunk). The common case, a subchunk of at most 4 kinds, stays a few
// instructions and always inlined (V64ap: an outlined read shared an iCache set with sweepShade and the Vertical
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
  if(chunkInline(c,sy))return inlineSlabVoxel((uint8_t)chunkSlot(c,sy),y);
  return chunkBinaryTag(c,sy) ? binaryVoxel(chunkBinary(c,sy),x,y,z)
                              : subchunkGetVoxel(&chunkFull(c,sy),x,y,z);
}
static inline uint8_t chunkYMask(const ChunkColumn& c,int sy) {
  if(chunkInline(c,sy))return inlineSlabMask((uint8_t)chunkSlot(c,sy));
  return chunkBinaryTag(c,sy)?chunkBinary(c,sy).y_summary:chunkFull(c,sy).y_summary;
}
static inline uint8_t chunkVertical(const ChunkColumn& c,int sy,int x,int z) {
  if(chunkInline(c,sy))return inlineSlabMask((uint8_t)chunkSlot(c,sy));
  return chunkBinaryTag(c,sy)?binaryVertical(chunkBinary(c,sy),x,z):chunkFull(c,sy).vertical_mask[z*8+x];
}
static inline uint8_t chunkCoarse(const ChunkColumn& c,int sy,int size,int x,int z) {
  if(chunkInline(c,sy))return inlineSlabMask((uint8_t)chunkSlot(c,sy));
  if(chunkBinaryTag(c,sy)) {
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
  if(chunkInline(c,sy)) {uint8_t ref;return inlineSlabFind(raw,ref)&&ref==chunkSlot(c,sy);}
  if(!chunkBinaryTag(c,sy)) return subchunkMatchesRaw(&chunkFull(c,sy),raw);
  const auto &b=chunkBinary(c,sy);
  for(int i=0;i<512;++i)
    if(binaryVoxel(b,i&7,i>>6,(i>>3)&7)!=rawVoxelAt(raw,i))return false;
  return true;
}
static inline void chunkBumpRevision(PoolSlot slot) {
  hsInvalidateSlot(slot);
#if defined(ENGINE_BROWSER_LIMITS)
  planeSlotRevision[slot]=++planeNextSlotRevision; // conservative: invalidates both siblings
#else
  (void)slot;
#endif
}
static inline void chunkWriteBinary(ChunkColumn &col,int sy,uint16_t half,const uint8_t raw[256],const SurfacePoolChoice &choice) {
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
  if(!chunkInline(col,sy) && slot<active_pool_slots) {
    if(chunkBinaryTag(col,sy)) { poolHalfRelease(chunkHalf(col,sy)); chunkBumpRevision(slot); }
    else poolReleaseSub(slot);
  }
  chunkSlot(col,sy)=INVALID_SLOT; chunkSetBinaryTag(col,sy,0);
}
static bool chunkReplaceRecord(ChunkColumn &col,int sy,const uint8_t raw[256],int reserve) {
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
static inline unsigned chunkColumnDirty(const ChunkColumn& col) {
  unsigned bits=0;for(int b=0;b<active_sub_y/4;++b)bits|=unsigned((&col)[b].dirty)<<(4*b);return bits;
}
static inline unsigned chunkColumnNonempty(const ChunkColumn& col) {
  unsigned bits=0;for(int b=0;b<active_sub_y/4;++b)bits|=unsigned((&col)[b].nonempty_mask)<<(4*b);return bits;
}
#include "residency.h"   // V64a (R0): residency metrics; needs getRingColumn()

// ---- Load-failure state: per column, O(1), independent of how many chunks fail ----------------------
// world_fail[][] mirrors world_cols[][] (same physical ring index), so a ring shift clears exactly the
// columns whose chunks are replaced. bits 0-3: that sub-chunk's last load failed (storage or generator
// error); bit 4: the last eviction save of this column failed.
// Failed chunks leave the nearest-first scan entirely, so any number of them costs the scheduler
// nothing. They are retried by a single slow lane: ONE failed chunk per retry interval, round-robin,
// interval doubling 1 s -> 30 s while retries fail and resetting when one succeeds.
static constexpr uint8_t  FAILBIT_VICTIM = 0x10;
static constexpr uint32_t FAIL_RETRY_MIN_MS = 1000UL, FAIL_RETRY_MAX_MS = 30000UL, VICTIM_BLOCK_MS = 30000UL;

#if defined(ENGINE_BROWSER_LIMITS)
using WorldRetryIndex = uint32_t;
#else
using WorldRetryIndex = uint16_t;
#endif
static WorldRetryIndex world_fail_count = 0;          // number of failed sub-chunks across the window
static uint32_t world_retry_next_ms = 0, world_retry_interval_ms = FAIL_RETRY_MIN_MS;
static WorldRetryIndex world_retry_cursor = 0;
static bool     world_victim_blocks = false;   // any FAILBIT_VICTIM set
static uint32_t world_victim_expire_ms = 0;

static inline uint8_t &chunkFailByte(int cx, int cz, int sy=0) {
  int rx = (cx + ring_origin_cx) % active_cols_xz;
  int rz = (cz + ring_origin_cz) % active_cols_xz;
  if (rx < 0) rx += active_cols_xz;
  if (rz < 0) rz += active_cols_xz;
  return world_fail[((rz)*active_cols_xz+rx)*(active_sub_y/4)+(sy>>2)];
}
static inline bool chunkFailed(int cx, int sy, int cz) { return (chunkFailByte(cx, cz,sy) >> chunkLocal(sy)) & 1U; }
static inline void chunkFailSet(int cx, int sy, int cz) {
  uint8_t &f = chunkFailByte(cx, cz,sy);
  sy=chunkLocal(sy);
  if ((f >> sy) & 1U) return;
  if (world_fail_count == 0) { world_retry_interval_ms = FAIL_RETRY_MIN_MS; world_retry_next_ms = worldNowMs() + world_retry_interval_ms; }
  f |= (uint8_t)(1U << sy); ++world_fail_count; STREAM_STAT(fail_marked);
#ifdef MINESPCLONE_STREAM_STATS_ON
  if (world_fail_count > g_stream_stats.fail_peak) g_stream_stats.fail_peak = world_fail_count;
#endif
}
static inline void chunkFailClear(int cx, int sy, int cz) {
  uint8_t &f = chunkFailByte(cx, cz,sy);
  sy=chunkLocal(sy);
  if (!((f >> sy) & 1U)) return;
  f &= (uint8_t)~(1U << sy); --world_fail_count; STREAM_STAT(fail_cleared);
}
// Drop all failure state of one physical column (its chunks are being replaced by a ring shift).
static inline void chunkFailDropColumn(int cx, int cz) {
  for(int b=0;b<active_sub_y;b+=4){uint8_t &f=chunkFailByte(cx,cz,b);world_fail_count-=__builtin_popcount(f&15U);f=0;}
}
static inline bool chunkVictimBlocked(int cx, int cz) { return world_victim_blocks && (chunkFailByte(cx, cz) & FAILBIT_VICTIM); }
static inline void chunkVictimBlock(int cx, int cz) {
  if (!world_victim_blocks) { world_victim_blocks = true; world_victim_expire_ms = worldNowMs() + VICTIM_BLOCK_MS; }
  chunkFailByte(cx, cz) |= FAILBIT_VICTIM;
}
// Victim blocks expire as a group, so M columns with a bad flush cost at most M save attempts per 30 s.
static void chunkVictimExpire(uint32_t now) {
  if (!world_victim_blocks || (int32_t)(now - world_victim_expire_ms) < 0) return;
  for (int rz = 0; rz < active_cols_xz; ++rz) for (int rx = 0; rx < active_cols_xz; ++rx) world_fail[((rz)*active_cols_xz+rx)*(active_sub_y/4)] &= (uint8_t)~FAILBIT_VICTIM;
  world_victim_blocks = false;
}
static void chunkFailResetAll() {
  if (world_fail) memset(world_fail, 0, window_columns*world_window_banks);
  world_fail_count = 0; world_retry_cursor = 0; world_retry_next_ms = 0; world_retry_interval_ms = FAIL_RETRY_MIN_MS;
  world_victim_blocks = false;
}

#ifdef MINESPCLONE_STREAM_STATS_ON
static void worldLoadProbe() {
  const uint32_t now = worldFreeHeap();
  StreamStats &t = g_stream_stats;
  if (!t.heap_probe_seen || now < t.heap_min_seen) { t.heap_min_seen = now; t.heap_probe_seen = 1; }
  if (g_probe_heap_before > now && g_probe_heap_before - now > t.load_drop_max) t.load_drop_max = g_probe_heap_before - now;
#if defined(ESP8266)
  const uint32_t fs = ESP.getFreeContStack();
  if (!t.stack_min_free || fs < t.stack_min_free) t.stack_min_free = fs;
#endif
}
static void worldStreamStatsReport() {
  const StreamStats &t = g_stream_stats;
  platformSerialPrintf("[STREAM] fail now=%u peak=%lu marked=%lu cleared=%lu | loadfail storage=%lu decode=%lu gen=%lu | decode reread-ok=%lu regen=%lu\n",
    (unsigned)world_fail_count, (unsigned long)t.fail_peak, (unsigned long)t.fail_marked, (unsigned long)t.fail_cleared,
    (unsigned long)t.load_fail_storage, (unsigned long)t.load_fail_decode, (unsigned long)t.load_fail_gen,
    (unsigned long)t.decode_reread_ok, (unsigned long)t.regenerations);
  platformSerialPrintf("[STREAM] retry attempts=%lu ok=%lu backoff-doublings=%lu interval=%lu ms | evict pool-reserve=%lu load-fallback=%lu victim-save-fail=%lu victim-skips=%lu | heap-low-pauses=%lu | steps total=%lu healthy=%lu retry=%lu\n",
    (unsigned long)t.retry_attempts, (unsigned long)t.retry_success, (unsigned long)t.backoff_doublings,
    (unsigned long)world_retry_interval_ms, (unsigned long)t.evict_pool_reserve, (unsigned long)t.evict_load_fallback,
    (unsigned long)t.evict_blocked, (unsigned long)t.victim_skips, (unsigned long)t.heap_low_pauses,
    (unsigned long)t.steps_total, (unsigned long)t.steps_healthy, (unsigned long)t.steps_retry);
#if MINESPCLONE_GEN_JOBS
  worldGenStatsReport();
#endif
  platformSerialPrintf("[STREAM] heap-probe min-free=%lu B max-load-drop=%lu B min-free-stack=%lu B\n",
    (unsigned long)(t.heap_probe_seen ? t.heap_min_seen : 0UL), (unsigned long)t.load_drop_max, (unsigned long)t.stack_min_free);
#ifdef MINESPCLONE_PLATFORM_IO_PROBE
  // Net heap change sampled right after open/read, while the File object is alive (not a peak-allocation measure).
  platformSerialPrintf("[STREAM] io-probe opens=%lu min-free-while-open=%lu B max-open-drop=%lu B max-read-drop=%lu B\n",
    (unsigned long)g_io_open_count, (unsigned long)(g_io_open_count ? g_io_heap_min : 0UL),
    (unsigned long)g_io_open_drop_max, (unsigned long)g_io_read_drop_max);
#endif
}
#else
static void worldStreamStatsReport() {}
#endif


static void worldPrintChunksStatus() {
  unsigned unloaded=0, loading=0, empty=0, data=0, dirty_columns=0, inline_count=0, surface_count=0, exception_count=0;
  for (int cz=0; cz<active_cols_xz; ++cz) {
    for (int cx=0; cx<active_cols_xz; ++cx) {
      const ChunkColumn &col=getRingColumn(cx,cz);
      if (chunkColumnDirty(col)) ++dirty_columns;
      for (int sy=0; sy<active_sub_y; ++sy) {
        switch (chunkSubChunkResidency(col,sy)) {
          case SUBCHUNK_LOADING: ++loading; break;
          case SUBCHUNK_RESIDENT_EMPTY: ++empty; break;
          case SUBCHUNK_RESIDENT_DATA:
            ++data; if(chunkInline(col,sy))++inline_count;
            else if(chunkBinaryTag(col,sy)) {
              const auto &b=chunkBinary(col,sy);
              if(b.mode&128U)++surface_count;
              if(surfacePoolCount(b))++exception_count;
            }
            break;
          default: ++unloaded; break;
        }
      }
    }
  }
  platformLog("[CHUNKS] freeze=%s streamer=%s ring=active window=%dx%dx%d\n",
    world_chunks_frozen?"true":"false", world_chunks_frozen?"paused":"running",
    active_cols_xz,active_sub_y,active_cols_xz);
  platformLog("[CHUNKS] residency data=%u empty=%u loading=%u unloaded=%u dirty-columns=%u\n",
    data,empty,loading,unloaded,dirty_columns);
  platformLog("[CHUNKS] pool used=%d free=%d/%d heap=%lu B player=%.2f,%.2f,%.2f\n",
    active_pool_slots-poolFreeCount(),poolFreeCount(),active_pool_slots,
    (unsigned long)platformFreeHeap(),player.x,player.y,player.z);
  platformLog("[CHUNKS] units used=%d/%d free-whole-pairs=%d binary=%s inline=%s inline-count=%u\n",
    2*active_pool_slots-poolFreeHalves(),2*active_pool_slots,poolFreeCount(),world_binary_pool_enabled?"on":"off",world_inline_pool_enabled?"on":"off",inline_count);
  platformLog("[CHUNKS] surface-cap=%d surface-count=%u exception-records=%u\n",
    (int)world_surface_cap,surface_count,exception_count);
  platformLog("[CHUNKS] load-failed=%u retry-interval=%lu ms victim-blocks=%u\n",
    (unsigned)world_fail_count,(unsigned long)world_retry_interval_ms,(unsigned)world_victim_blocks);
  resReport(false);
  worldStreamStatsReport();
}

static bool worldCommandTokenEq(const char *a,const char *b) {
  while (*a && *b) {
    char ca=*a++, cb=*b++;
    if (ca>='A' && ca<='Z') ca=(char)(ca-'A'+'a');
    if (cb>='A' && cb<='Z') cb=(char)(cb-'A'+'a');
    if (ca!=cb) return false;
  }
  return *a==0 && *b==0;
}

static const char* const worldCommandPaths[] = {
  "help", "set", "set player", "set player noclip", "set player freefly",
  "set chunks", "set chunks freeze", "set chunks status", "set chunks binary", "set chunks inline", "set chunks surface", "tp"
};
static const unsigned worldCommandPathCount = sizeof(worldCommandPaths)/sizeof(worldCommandPaths[0]);
static void worldPrintCommandHelp(const char* path) {
  char normalized[48]={0}; unsigned n=0;
  if(path) while(*path && n<sizeof(normalized)-1) { char c=*path++; normalized[n++]=(c>='A'&&c<='Z')?char(c-'A'+'a'):c; }
  unsigned first=0;while(first<n && normalized[first]==' ')++first;if(first){unsigned j=0;while(first+j<n){normalized[j]=normalized[first+j];++j;}normalized[j]=0;n=j;}
  while(n && normalized[n-1]==' ') normalized[--n]=0;
  if(!n) {
    platformLog("Available root commands:\n  /help [path]\n  /set\n  /tp x,z | /tp x,y,z\n"); return;
  }
  if(worldCommandTokenEq(normalized,"set")) {
    platformLog("/set commands:\n  player\n  chunks\n"); return;
  }
  if(worldCommandTokenEq(normalized,"set player")) {
    platformLog("/set player commands:\n  noclip <true|false>\n  freefly <true|false>\n"); return;
  }
  if(worldCommandTokenEq(normalized,"set chunks")) {
    platformLog("/set chunks commands:\n  freeze <true|false>\n  binary <true|false>\n  inline <true|false>\n  surface <off|0|3|full>\n  status\n"); return;
  }
  if(worldCommandTokenEq(normalized,"help")) {
    platformLog("Usage: /help [command path]\n"); return;
  }
  platformLog("No help for: %s\n",normalized);
}

static void worldHandleConsoleCommand(char *line) {
  if (!line) return;
  while (*line==' ' || *line=='\t') ++line;
  if (*line=='/') ++line;
  while (*line==' ' || *line=='\t') ++line;

  char t0[16]={0},t1[16]={0},t2[16]={0},t3[16]={0},extra[2]={0};
  const int n=sscanf(line," %15s %15s %15s %15s %1s",t0,t1,t2,t3,extra);
  if(worldCommandTokenEq(t0,"help")) {
    char path[48]={0};
    if(n>=2) { strncpy(path,line+4,sizeof(path)-1); }
    worldPrintCommandHelp(path); return;
  }
  if (n==3 && worldCommandTokenEq(t0,"set") &&
      worldCommandTokenEq(t1,"chunks") && worldCommandTokenEq(t2,"status")) {
    worldPrintChunksStatus(); return;
  }
  if(n==4 && worldCommandTokenEq(t0,"set") &&
      worldCommandTokenEq(t1,"chunks") && worldCommandTokenEq(t2,"surface")) {
    if(worldCommandTokenEq(t3,"off") || worldCommandTokenEq(t3,"false")) world_surface_cap=-1;
    else if(worldCommandTokenEq(t3,"0")) world_surface_cap=0;
    else if(worldCommandTokenEq(t3,"3")) world_surface_cap=3;
    else if(worldCommandTokenEq(t3,"full") || worldCommandTokenEq(t3,"true")) world_surface_cap=14;
    else {platformLog("[CMD] ERR expected off, 0, 3 or full\n");return;}
    platformLog("[CMD] OK surface cap=%d (new loads/edits; existing records remain valid)\n",(int)world_surface_cap);return;
  }
  if(n==4 && worldCommandTokenEq(t0,"set") && worldCommandTokenEq(t1,"chunks") && worldCommandTokenEq(t2,"inline")) {
    if(worldCommandTokenEq(t3,"true")) world_inline_pool_enabled=true;
    else if(worldCommandTokenEq(t3,"false")) world_inline_pool_enabled=false;
    else {platformLog("[CMD] ERR expected true or false\n");return;}
    platformLog("[CMD] OK inline slabs=%s (new loads/edits; existing records remain valid)\n",world_inline_pool_enabled?"true":"false");return;
  }
  if(n==4 && worldCommandTokenEq(t0,"set") && worldCommandTokenEq(t1,"chunks") && worldCommandTokenEq(t2,"binary")) {
    if(worldCommandTokenEq(t3,"true")) world_binary_pool_enabled=true;
    else if(worldCommandTokenEq(t3,"false")) world_binary_pool_enabled=false;
    else { platformLog("[CMD] ERR expected true or false\n"); return; }
    platformLog("[CMD] OK binary pool=%s (new loads/edits; existing records remain valid)\n",world_binary_pool_enabled?"true":"false");
    return;
  }
  if (n==4 && worldCommandTokenEq(t0,"set") &&
      worldCommandTokenEq(t1,"chunks") && worldCommandTokenEq(t2,"freeze")) {
    if (worldCommandTokenEq(t3,"true")) {
      world_chunks_frozen=true;
      platformLog("[CMD] OK set chunks freeze true; automatic loads and emergency evictions paused\n");
      platformLog("[CMD] Ring shifts still save and release outgoing columns; physics and edits remain active\n");
    } else if (worldCommandTokenEq(t3,"false")) {
      world_chunks_frozen=false;
      platformLog("[CMD] OK set chunks freeze false; automatic streaming resumed\n");
    } else platformLog("[CMD] ERR expected true or false: /set chunks freeze <true|false>\n");
    return;
  }
  if (n==4 && worldCommandTokenEq(t0,"set") &&
      worldCommandTokenEq(t1,"player") &&
      (worldCommandTokenEq(t2,"noclip") || worldCommandTokenEq(t2,"freefly"))) {
    bool value;
    if (worldCommandTokenEq(t3,"true")) value=true;
    else if (worldCommandTokenEq(t3,"false")) value=false;
    else { platformLog("[CMD] ERR expected true or false\n"); return; }
    if (worldCommandTokenEq(t2,"noclip")) {
      player.noclip=value;
      platformLog("[CMD] OK player noclip=%s\n",value?"true":"false");
    } else {
      player.freefly=value;
      player.vy=0.0f;
      player.on_ground=false;
      platformLog("[CMD] OK player freefly=%s\n",value?"true":"false");
    }
    return;
  }
  if (worldCommandTokenEq(t0,"tp")) {
    float x=0.0f,y=player.y,z=0.0f; char tail=0;
    // V64ap: parsed by hand instead of sscanf("%f"): the nonos8266 and Arduino ESP8266 libc builds have no float
    // scanf, so /tp always answered "ERR usage" there (found while scripting fixed camera spots for espemu
    // benchmarks). strtof would pull libgcc double helpers into nonos8266's nearly full IRAM.
    float v[3]; int count=0; (void)tail;
    const char *p=line; while (*p==' ') ++p; while (*p && *p!=' ') ++p;   // skip "tp"
    while (count<3) {
      while (*p==' ') ++p;
      const bool neg=*p=='-'; if (*p=='-' || *p=='+') ++p;
      if ((*p<'0' || *p>'9') && *p!='.') break;
      uint32_t whole=0, frac=0, scale=1;
      while (*p>='0' && *p<='9') { if (whole<100000000U) whole=whole*10U+(uint32_t)(*p-'0'); ++p; }
      if (*p=='.') { ++p; while (*p>='0' && *p<='9') { if (scale<100000U) { frac=frac*10U+(uint32_t)(*p-'0'); scale*=10U; } ++p; } }
      const float f=(float)whole+(float)frac/(float)scale;
      v[count++]=neg?-f:f;
      while (*p==' ') ++p;
      if (*p==',') { ++p; continue; }
      break;
    }
    while (*p==' ' || *p=='\r' || *p=='\n') ++p;
    if (*p || (count!=2 && count!=3)) {
      platformLog("[CMD] ERR usage: /tp x,z  OR  /tp x,y,z\n"); return;
    }
    if (count==3) { x=v[0]; y=v[1]; z=v[2]; } else { x=v[0]; z=v[1]; }
    if (!isfinite(x) || !isfinite(y) || !isfinite(z) ||
        x<0.0f || x>=(float)active_world_w ||
        z<0.0f || z>=(float)active_world_d ||
        y<1.0f || y>30000.0f) {
      platformLog("[CMD] ERR coordinates outside active window (x=0..%d, y=1..30000, z=0..%d)\n",
                  active_world_w-1,active_world_d-1); return;
    }
    player.x=x; player.y=y; player.z=z;
    player.vx=player.vy=player.vz=0.0f; player.on_ground=false;
    player.last_input_ms=millis(); player.auto_demo=false;
    platformLog("[CMD] OK teleport local position %.2f,%.2f,%.2f\n",x,y,z);
    return;
  }
  platformLog("[CMD] ERR unknown command: %s\n",line);
  platformLog("[CMD] Available: /set chunks freeze true|false ; /set chunks status ; /set player noclip|freefly true|false ; /tp x,z|x,y,z\n");
}

// Snapshot only the resident geometry that the LCD renderers can see.
// UNLOADED subchunks continue to render as air for compatibility; callers that
// need to distinguish unknown from known-empty must query worldSubChunkResidency().
static void rebuildRenderYBounds() {
  render_ylo=0; render_yhi=active_world_h-1;
  if(renderer_mode==1 || !subchunk_pool || (active_world_h>32 && unknown_fog)) return;
  if(active_world_h==32){
    uint32_t mask=0;
    for(int cz=0;cz<active_cols_xz;++cz)for(int cx=0;cx<active_cols_xz;++cx){
      const ChunkColumn& col=world_cols[cz*active_cols_xz+cx];
      unsigned bits=col.nonempty_mask;while(bits){int sy=__builtin_ctz(bits);bits&=bits-1;mask|=uint32_t(chunkYMask(col,sy))<<(sy*8);}
    }
    if(mask){render_ylo=__builtin_ctz(mask);render_yhi=31-__builtin_clz(mask);}
    return;
  }
  int lo=active_world_h,hi=-1;
  for(int cz=0;cz<active_cols_xz;++cz) for(int cx=0;cx<active_cols_xz;++cx) {
    const ChunkColumn &col=world_cols[((cz)*active_cols_xz+cx)*(active_sub_y/4)];
    for(int sy=0;sy<active_sub_y;++sy) if(chunkNonempty(col,sy)) {
      unsigned m=chunkYMask(col,sy);if(!m)continue;
      int a=sy*8+__builtin_ctz(m),b=sy*8+31-__builtin_clz(m);
      if(a<lo)lo=a;if(b>hi)hi=b;
    }
  }
  if(hi>=0){render_ylo=lo;render_yhi=hi;}
}

static uint8_t worldGetVoxel(int x, int y, int z) {
  if ((unsigned)x >= (unsigned)active_world_w ||
      (unsigned)y >= (unsigned)active_world_h ||
      (unsigned)z >= (unsigned)active_world_d) {
    return BLOCK_AIR;
  }
  int cx = x >> 3;
  int sy = y >> 3;
  int cz = z >> 3;
  const ChunkColumn &col = getRingColumn(cx, cz);
  // Unknown and in-progress data is deliberately non-solid. Even if a stale
  // allocation bit survives an interrupted transition, voxel queries used by
  // physics must not expose it until residency is fully committed as DATA.
  if (chunkSubChunkResidency(col, sy) != SUBCHUNK_RESIDENT_DATA) return BLOCK_AIR;
  if (chunkNonempty(col,sy) == 0) return BLOCK_AIR;
  return chunkVoxel(col,sy,x&7,y&7,z&7);
}

// Query the logical knowledge state independently of whether a voxel slab is
// allocated. The renderer may continue treating UNLOADED as air, while loaders
// and gameplay code can distinguish it from a known-empty subchunk.
static inline SubChunkResidency worldSubChunkResidency(int cx, int sy, int cz) {
  if ((unsigned)cx >= (unsigned)active_cols_xz ||
      (unsigned)cz >= (unsigned)active_cols_xz ||
      (unsigned)sy >= (unsigned)active_sub_y) return SUBCHUNK_UNLOADED;
  return chunkSubChunkResidency(getRingColumn(cx, cz), sy);
}

static inline bool worldSubChunkIsKnown(int cx, int sy, int cz) {
  if ((unsigned)cx >= (unsigned)active_cols_xz ||
      (unsigned)cz >= (unsigned)active_cols_xz ||
      (unsigned)sy >= (unsigned)active_sub_y) return false;
  return chunkSubChunkIsResident(getRingColumn(cx, cz), sy);
}

static bool worldSetVoxel(int x, int y, int z, uint8_t id, bool reserve_guard = false) {
  if ((unsigned)x >= (unsigned)active_world_w ||
      (unsigned)y >= (unsigned)active_world_h ||
      (unsigned)z >= (unsigned)active_world_d) {
    return false;
  }
  int cx = x >> 3;
  int sy = y >> 3;
  int cz = z >> 3;
  ChunkColumn &col = getRingColumn(cx, cz);
  if (!reserve_guard && !chunkSubChunkIsResident(col, sy)) return false;
  bool allocated = chunkNonempty(col,sy) != 0;

  if(id>=BLOCK_COUNT) return false; // current R55 raw voxel domain is 4-bit
  if(!allocated && id==BLOCK_AIR) return true;
  RawSubChunk raw={};
  if(allocated) chunkUnpack(col,sy,raw.voxels);
#if MINESPCLONE_SAVE_DEBOUNCE
  if (dirty_save_debounce_enabled && !reserve_guard &&
      subchunkGetVoxel(&raw,x&7,y&7,z&7)==id) return true;
#endif
  subchunkSetVoxelRaw(&raw,x&7,y&7,z&7,id);
  subchunkRebuildPyramid(&raw);
  if(!raw.l3) {
    if(allocated) {
      const PoolSlot slot=chunkInline(col,sy)?INVALID_SLOT:chunkSlot(col,sy);
      const int32_t gx=(stream_offset_x>>3)+cx,gz=(stream_offset_z>>3)+cz;
      worldLogSlotEvent("released-empty",gx,sy,gz,worldRegionCoord(gx),worldRegionCoord(gz),slot);
      chunkReleaseRecord(col,sy);
    }
    chunkSetNonempty(col,sy,false);
    chunkSetSubChunkResidency(col,sy,SUBCHUNK_RESIDENT_EMPTY);
  } else {
    const int reserve=reserve_guard?RESERVED_EDIT_SLOTS:0;
    if(allocated ? !chunkReplaceRecord(col,sy,raw.voxels,reserve)
                 : !chunkTakeRecord(col,sy,raw.voxels,reserve)) {
      platformLog("[chunk] edit refused at %d,%d,%d: pool cannot fit replacement\n",x,y,z);
      return false;
    }
    if(!allocated) {
      const int32_t gx=(stream_offset_x>>3)+cx,gz=(stream_offset_z>>3)+cz;
      worldLogSlotEvent("allocated-edit",gx,sy,gz,worldRegionCoord(gx),worldRegionCoord(gz),chunkInline(col,sy)?INVALID_SLOT:chunkSlot(col,sy));
    }
    chunkSetNonempty(col,sy,true);
    chunkSetSubChunkResidency(col,sy,SUBCHUNK_RESIDENT_DATA);
  }
  if(!reserve_guard) {
#if MINESPCLONE_SAVE_DEBOUNCE
    if (dirty_save_debounce_enabled) dirtyBatchEdited(col,sy);
#endif
    chunkSetDirty(col,sy,true);
  }
  return true;
}

// Shift lines (blocks from the window's low side): the window shifts -X / -Z once the player is below lo and
// +X / +Z once at or past hi. The two middle columns (one for an odd size) plus one column each side stay put, so
// the player is kept within about a chunk and a half of the centre. Up to 6 columns this is the old rule, 8 blocks
// from either edge; bigger windows (V64al allows up to 12, the host more) used to shift only there too, so the
// player could walk most of the window off centre and the loaded part sat at one side of it.
static inline float worldShiftLineLo() {
  const int lo = (active_cols_xz - 1) / 2 - 2;
  return (float)((lo < 0 ? 0 : lo) + 1) * (float)CHUNK_W;
}
static inline float worldShiftLineHi() {
  const int hi = active_cols_xz / 2 + 2;
  return (float)(hi > active_cols_xz - 1 ? active_cols_xz - 1 : hi) * (float)CHUNK_W;
}
#include "storage.h"

// Small recent-region set keeps one concise flash inventory log per region
// during normal streaming without allocating heap or a world-sized bitmap.
struct WorldRegionLogEntry { int32_t rx,rz; uint8_t world; bool valid; };
static WorldRegionLogEntry world_region_log_seen[8] = {};
static uint8_t world_region_log_next = 0;
static uint32_t worldRegionFileBytes(const char* path) {
  if(!platformExists(path))return 0;
  PlatformFile f=platformOpen(path,"r");if(!f)return 0;
  uint32_t n=(uint32_t)platformFileSize(f,path);platformFileClose(f,path);return n;
}
static void worldLogRegionAccess(int32_t gx,int32_t gz,int sy) {
  const int32_t rx=worldRegionCoord(gx),rz=worldRegionCoord(gz);
  for(unsigned i=0;i<8;++i){const WorldRegionLogEntry& e=world_region_log_seen[i];
    if(e.valid&&e.world==(cfg.world_slot+6*(sy/4))&&e.rx==rx&&e.rz==rz)return;
  }
  char base[64],overlay[64],backup[64];
  regionstore::path(base,sizeof(base),cfg.world_slot,gx,gz,sy);
  regionstore::variant(overlay,base,"_dirty.r55");
  regionstore::variant(backup,base,"_bak.r55");
  const uint32_t baseBytes=worldRegionFileBytes(base),overlayBytes=worldRegionFileBytes(overlay),backupBytes=worldRegionFileBytes(backup);
  WorldRegionLogEntry& e=world_region_log_seen[world_region_log_next++&7U];
  e.rx=rx;e.rz=rz;e.world=cfg.world_slot+6*(sy/4);e.valid=true;
  if(!fs_ready)
    platformLog("[region] unavailable %ld,%ld (LittleFS offline)\n",(long)rx,(long)rz);
  else if(baseBytes||overlayBytes||backupBytes)
    platformLog("[region] loaded %ld,%ld flash %lu B (snapshot %lu + overlay %lu + backup %lu)\n",
      (long)rx,(long)rz,(unsigned long)(baseBytes+overlayBytes+backupBytes),(unsigned long)baseBytes,(unsigned long)overlayBytes,(unsigned long)backupBytes);
  else
    platformLog("[region] generated %ld,%ld (no stored region files)\n",(long)rx,(long)rz);
}
static void worldLogSlotEvent(const char* action,int32_t gx,int sy,int32_t gz,int32_t rx,int32_t rz,PoolSlot slot) {
  platformLog("[slot] %s chunk %ld,%d,%ld region %ld,%ld at slot id %u\n",
    action,(long)gx,sy,(long)gz,(long)rx,(long)rz,(unsigned)slot);
}


// Shutdown-only reclamation after every resident dirty column has been
// persisted to the LittleFS overlay. The save path no longer needs voxel data,
// but metadata commit and region compaction still need the player/world scalars.
static void worldReleaseWindow();
static void releaseWorldMemoryAfterSave() {
#ifdef MINESPCLONE_YSWEEP_REGION_PROOF
  ++ysweep_region_revision;
#endif
  chunkFailResetAll();
  releasePlaneLanes();
  free(subchunk_pool);
  subchunk_pool=nullptr;
  active_pool_slots=allocated_pool_capacity=0;
  pool_in_psram=false;
  poolResetFree();
  worldReleaseWindow();
  rebuildRenderYBounds();
  platformLog("[Pool] Released voxel and renderer working memory after overlay flush\n");
}

// Compute 3D squared distance in sub-chunk units from player's 3D sub-chunk coordinate
static inline int subchunkDistSq3D(int cx, int sy, int cz, int pcx, int psy, int pcz) {
  int dx = cx - pcx;
  int dy = sy - psy;
  int dz = cz - pcz;
  return dx * dx + dy * dy + dz * dz;
}

// Unload a single 8x8x8 sub-chunk (flushing column to LittleFS first if dirty)
static bool unloadSubChunk(int cx, int sy, int cz) {
  ChunkColumn &col = getRingColumn(cx, cz);
  if (chunkColumnDirty(col) && !saveColumnIfDirty(cx,cz)) return false;
  if(chunkNonempty(col,sy)) {
    PoolSlot slot = chunkInline(col,sy)?INVALID_SLOT:chunkSlot(col,sy);
    const int32_t gx=(stream_offset_x>>3)+cx,gz=(stream_offset_z>>3)+cz;
    if(slot<active_pool_slots)worldLogSlotEvent("released",gx,sy,gz,worldRegionCoord(gx),worldRegionCoord(gz),slot);
    chunkReleaseRecord(col,sy);
    chunkSetNonempty(col,sy,false);
  }
  // DIRTY is deliberately independent: saveColumnIfDirty() must have cleared
  // it before residency can be discarded.
  chunkSetSubChunkResidency(col, sy, SUBCHUNK_UNLOADED);
  return true;
}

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
  LOAD_QUEUED         // V63fn: generation handed to the worker; stays LOADING until worldGenCommit() finishes it
};

// Generate or load exactly one 8x8x8 subchunk. State transitions are:
// UNLOADED -> LOADING -> RESIDENT_EMPTY / RESIDENT_DATA.
// Any failed attempt returns to UNLOADED so the scheduler can retry later.
// V63ds: while a new world's spawn area is preloaded, the slot's stored region files (the world being replaced) are
// ignored, so they can stay on flash until the new world is ready; a failed New World leaves the old save intact.
// Put a generated sub-chunk (pyramid already built) into the window: a pool slot if it holds blocks, otherwise
// known-empty. Shared by the inline generator and (V63fn) the worker's results.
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
    resSlotLoaded(slot);   // V64e (R4)
    platformLog("[chunk] generated %ld,%d,%ld region %ld,%ld source=%s recent_reload=%u in %lu us\n",
      (long)gx,sy,(long)gz,(long)rx,(long)rz,request_source,recent_reload ? 1U : 0U,
      (unsigned long)(platformMicros()-loadStarted));
    worldLogSlotEvent("generated",gx,sy,gz,rx,rz,slot);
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

// ---- V63fn: generation jobs (a worker on another core) -------------------------------------------------------------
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

