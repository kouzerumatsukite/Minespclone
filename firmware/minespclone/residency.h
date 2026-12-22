#pragma once
#include "iram_tiers.h"
// V64 R0 (V64a): residency metrics. Measures, without changing any behaviour, how well the loaded window
// matches what the renderer needs, so every later V64 step (R1-R5) has numbers to beat:
//  - holes: rays (HDDA, Plane) or screen columns (V-Sweep) that crossed an UNLOADED / LOADING subchunk in a
//    frame (one interlaced field when Interlace is on). Each ray / column counts once, however many unknown
//    subchunks it crossed.
//  - touched: pool slots the renderer read this frame (one bit per slot).
//  - shift fill: ms from a ring shift until every subchunk of the incoming edge is resident.
//  - turn fill: ms from a turn of 150 degrees or more (within 2 s) until a frame has no holes.
// Reported as one [RESIDENCY] line with [POOL], in /set chunks status, and on the Memory view's World pool page.
// Included from world.h right after getRingColumn(). The renderer hot paths only use the inline helpers below;
// the per-frame and per-shift work lives in ordinary (flash) functions.
// RAM on the ESP8266: sizeof(ResidencyMetrics) + (MAX_POOL_SLOTS + 7) / 8 bytes (see the V64a changelog entry).

#ifndef MINESPCLONE_RESIDENCY_METRICS
#define MINESPCLONE_RESIDENCY_METRICS 1
#endif

struct ResidencyMetrics {
  // current frame
  uint16_t frame_holes;
  // last finished frame (kept for the Memory view and the turn timer)
  uint16_t last_holes, last_touched;
  // window since the last [RESIDENCY] report
  uint16_t win_holes_max, win_touched_max;
  uint32_t win_frames, win_holes_sum, win_frames_with_holes;
  // ring-shift fill: the incoming edge, as a global column index on one axis
  int32_t shift_edge;          // global cx (axis 1) or cz (axis 2)
  uint32_t shift_ms;           // when the shift happened
  uint32_t shift_fill_last_ms, shift_fill_max_ms;
  uint16_t shift_filled, shift_unfilled;
  uint8_t shift_axis;          // 0 none pending, 1 X edge, 2 Z edge
  // 180-degree turn fill
  bool turn_active;
  uint16_t turns, turn_unfilled;
  float turn_ref_yaw;
  uint32_t turn_ref_ms, turn_start_ms;
  uint32_t turn_fill_last_ms, turn_fill_max_ms;
};
static ResidencyMetrics res_metrics = {};
// Always present since V64e: R4 eviction builds on it (the metrics switch only drops the counts).
static uint8_t res_touched[(MAX_POOL_SLOTS + 7) / 8];
// V64e (R4): "touched lately". The frame bitmap is ORed into res_seen[res_seen_cur] at each frame end; every
// RES_SEEN_FRAMES frames the other one is cleared and becomes current, so a slot counts as seen when the renderer read
// it within the last 8..16 frames. A slot that just loaded counts as seen too (grace until it has been drawn).
// The halves also turn over after RES_SEEN_MAX_MS without frames (menus, no display), so "seen" never sticks.
// 2 x 18 B on the ESP8266.
static constexpr uint8_t RES_SEEN_FRAMES = 8;
static constexpr uint32_t RES_SEEN_MAX_MS = 1000;
static uint8_t res_seen[2][(MAX_POOL_SLOTS + 7) / 8];
// V64aw: "loaded lately", turned with res_seen: a slot loaded within the last 8..16 frames (or 1..2 s). With the
// Prefetch Pause switch on, only the protection bubble may evict it, so a ray load is not traded away for another
// ray load in the same moment (seen on the board: loaded, dropped and loaded again within one streaming tick).
// V64cb: on the heap with res_evicted (resGuardSync), only while Swap Guard is on; null otherwise.
static constexpr size_t RES_FRESH_BYTES = (MAX_POOL_SLOTS + 7) / 8;
static uint8_t *res_fresh[2] = {};
static uint8_t res_seen_cur = 0, res_seen_frames = 0;
static uint32_t res_seen_turn_ms = 0;
static void resSeenTurn(uint32_t now) {
  res_seen_frames = 0; res_seen_turn_ms = now;
  res_seen_cur ^= 1U;
  memset(res_seen[res_seen_cur], 0, sizeof(res_seen[0]));
  if (res_fresh[0]) memset(res_fresh[res_seen_cur], 0, RES_FRESH_BYTES);
}
// V64aw: window cells evicted lately, two halves of RES_EVICTED_HALF_MS each, plus the cells evicted in the current
// streaming tick (the 8-entry eviction ring of V64h covered about 0.2 s at the churn of a full 100-slot pool on the
// board). Window-local, cleared on a ring shift. The view cone and the rest skip a cell evicted in either half
// (1..2 s); ray demand skips one evicted in this tick, so a ray's first unloaded subchunk is not loaded straight back
// after a nearer one took its slot. 3 x 72 B on the ESP8266 (12 x 12 columns x 4). V64cb: on the heap, only while
// Prefetch Pause or Swap Guard is on (resGuardSync); null otherwise, and then nothing counts as evicted lately.
#ifndef RES_EVICTED_HALF_MS
#define RES_EVICTED_HALF_MS 1000UL
#endif
static constexpr int RES_CELLS = MAX_COLS_XZ * MAX_COLS_XZ * MAX_SUB_Y;
static size_t window_columns = 0, window_bitmap_bytes = 0;
static uint8_t *res_evicted[3] = {};   // [2]: evicted in this streaming tick
static uint8_t res_evicted_cur = 0;
static uint32_t res_evicted_turn_ms = 0;
static inline int resCell(int cx, int sy, int cz) { return (cz * active_cols_xz + cx) * active_sub_y + sy; }
static void resGuardSync();
static void resEvictedTick(uint32_t now) {   // at the start of each streaming tick
  resGuardSync();   // V64cb: a switch may have changed since the last tick
  if (!res_evicted[2]) return;
  memset(res_evicted[2], 0, window_bitmap_bytes);
  if ((uint32_t)(now - res_evicted_turn_ms) < RES_EVICTED_HALF_MS) return;
  res_evicted_turn_ms = now;
  res_evicted_cur ^= 1U;
  memset(res_evicted[res_evicted_cur], 0, window_bitmap_bytes);
}
static inline void resNoteEvicted(int cx, int sy, int cz) {
  if (!res_evicted[0] || (unsigned)cx >= (unsigned)active_cols_xz || (unsigned)cz >= (unsigned)active_cols_xz || (unsigned)sy >= (unsigned)active_sub_y) return;
  const int i = resCell(cx, sy, cz);
  res_evicted[res_evicted_cur][i >> 3] |= (uint8_t)(1U << (i & 7));
  res_evicted[2][i >> 3] |= (uint8_t)(1U << (i & 7));
}
static inline bool resEvictedLately(int cx, int sy, int cz, bool this_tick_only) {
  if (!res_evicted[0]) return false;
  const int i = resCell(cx, sy, cz);
  const uint8_t b = this_tick_only ? res_evicted[2][i >> 3] : (uint8_t)(res_evicted[0][i >> 3] | res_evicted[1][i >> 3]);
  return (b >> (i & 7)) & 1U;
}
static uint16_t res_evict_unseen = 0, res_evict_seen = 0, res_evict_dirty = 0;   // view-order evictions since start
// V64f (R5): background saves of the edge the next ring shift drops, and subchunks a shift still had to save itself.
static uint16_t res_edge_presaves = 0, res_shift_saves = 0;
// V64b (R1): Render > Unknown Chunks. 0 Air: rays pass through unloaded subchunks (the V63 look). 1 Fog: rays stop
// at the first unloaded subchunk and draw the sky / fog colour. Not part of the metrics switch.
static uint8_t unknown_fog = 0;
// V64i: one switch per V64 loading feature (Settings > Engine > Chunk Loading, renderlab Chunk inspector buttons).
// All on by default. A switch that is off puts back the V63 behaviour for that part only; Load order and Unknown
// chunks keep their own settings.
enum : uint8_t {
  RES_F_DEMAND = 1,      // R3: a ray's first unloaded subchunk is a load request (class DEMAND)
  RES_F_PREDICT = 2,     // R2: subchunks above everything the generator can place load as empty without it
  RES_F_EVICT_VIEW = 4,  // R4: a full pool evicts unseen / off-cone / clean first (off: farthest, as Nearest)
  RES_F_PRESAVE = 8,     // R5: background saves of the edge the next ring shift drops
  RES_F_COOLDOWN = 16,   // V64h: view cone / rest prefetch skips what was evicted in the last 1..2 s
  RES_F_SWAP = 32,       // V64bv: Swap Guard: fresh loads are only the bubble's to evict; ray demand skips this tick's evictions
  RES_F_NEAR = 64,       // V64cg: Near Ring: the surface subchunks all around the player rank above the view cone
  RES_F_BURIED = 128,    // V64cg: Skip Buried: subchunks under the ground of their column and its 8 neighbours never
                         // load as prefetch (only for physics or when a ray meets one) and are the first to go
  RES_F_BYTE25 = 31,     // the five bits saved at settings byte +25 (V64i); Swap Guard, Near Ring, Skip Buried at +35
  RES_F_ALL = 255
};
static uint8_t res_features = RES_F_ALL;
// V64cb: the Swap Guard / Prefetch Pause tables live in one heap block sized for the switches that are on and the
// window: res_fresh (2 x RES_FRESH_BYTES, Swap Guard) and res_evicted (3 x window bitmap, either switch). With both
// off nothing is allocated. resGuardSync() runs at each streaming tick, after a window change and on a menu toggle;
// a new world allocates it with the window, before the pool (resetPoolAndGrid), as the window block held it before.
static uint8_t *res_guard_memory = nullptr;
static size_t res_guard_bytes = 0;
static bool res_guard_failed = false;
static size_t resGuardBytesFor(uint8_t features, size_t bitmap_bytes) {
  if (!bitmap_bytes) return 0;
  return ((features & RES_F_SWAP) ? 2 * RES_FRESH_BYTES : 0) +
         ((features & (RES_F_SWAP | RES_F_COOLDOWN)) ? 3 * bitmap_bytes : 0);
}
#if defined(ENGINE_BROWSER_LIMITS)
static void *browserGuardAllocate(size_t n);   // engine/simulator.cpp: its own arena, so the pool keeps both big ones
static void browserGuardFree(void *p);
static inline void *resGuardAllocate(size_t n) { return browserGuardAllocate(n); }
static inline void resGuardFree(void *p) { browserGuardFree(p); }
#else
static inline void *resGuardAllocate(size_t n) { return malloc(n); }
static inline void resGuardFree(void *p) { free(p); }
#endif
static void resGuardSyncFor(size_t bitmap_bytes) {
  const size_t want = resGuardBytesFor(res_features, bitmap_bytes);
  // Same size means the same layout for this window (Swap Guard alone and with Prefetch Pause both need both tables).
  if (want == res_guard_bytes && (want || !res_guard_memory)) return;
  resGuardFree(res_guard_memory);
  res_guard_memory = nullptr; res_guard_bytes = 0;
  res_fresh[0] = res_fresh[1] = nullptr;
  for (unsigned i = 0; i < 3; ++i) res_evicted[i] = nullptr;
  res_evicted_cur = 0;
  if (!want) return;
  uint8_t *p = (uint8_t*)resGuardAllocate(want);
  if (!p) {
    if (!res_guard_failed) platformLog("[POOL] no heap for %u B of load guards; Swap Guard and Prefetch Pause act as off\n", (unsigned)want);
    res_guard_failed = true;   // tried again each tick; the log line once
    return;
  }
  res_guard_failed = false;
  memset(p, 0, want);
  res_guard_memory = p; res_guard_bytes = want;
  if (res_features & RES_F_SWAP) { res_fresh[0] = p; res_fresh[1] = p + RES_FRESH_BYTES; p += 2 * RES_FRESH_BYTES; }
  for (unsigned i = 0; i < 3; ++i) { res_evicted[i] = p; p += bitmap_bytes; }
}
static void resGuardSync() { resGuardSyncFor(window_bitmap_bytes); }
// V64b (R1): subchunks where screen rays first met unloaded space in the last frame, window-local (cx, cz, sy),
// one bit each (18 B on the ESP8266). R3 turns them into load requests. Cleared each frame and on a ring shift.
static constexpr unsigned RES_FIRST_BITS = (unsigned)MAX_COLS_XZ * MAX_COLS_XZ * MAX_SUB_Y;
static uint8_t *res_first_unknown = nullptr;

static uint16_t res_first_unknown_count = 0;   // set bits after the last frame
// V64c (R2): per window column, the lowest terrain of its 64 block columns and the highest block the generator can
// place in it (terrain, water, trees reaching in from 4 blocks around). Same physical ring index as world_cols, so a
// ring shift only invalidates the incoming edge. A subchunk whose bottom is above `top` is empty without generating.
struct ResColumnSummary { uint8_t low, top; };
static constexpr uint8_t RES_SUM_NONE = 0xFF;   // top: not computed yet
static ResColumnSummary *res_col_sum = nullptr;
static uint32_t res_sum_key = 0;                // world and window placement the summaries were computed for
static uint16_t res_predicted = 0;              // subchunks set empty from a summary since the world started
// V64d (R3): load order classes (lower loads first; nearest first within a class) and loads per class since the
// world started, for [RESIDENCY] and the Memory view (10 B).
// V64cg: RES_CLASS_NEAR, the near ring (RES_F_NEAR): surface subchunks within near_r columns all around the player.
// V64cg: RES_CLASS_BURIED (RES_F_BURIED): never prefetched, evicted first.
enum : uint8_t { RES_CLASS_BUBBLE = 0, RES_CLASS_DEMAND, RES_CLASS_NEAR, RES_CLASS_CONE_SURFACE, RES_CLASS_CONE,
                 RES_CLASS_REST, RES_CLASS_BURIED, RES_CLASS_COUNT };
static uint16_t res_class_loads[RES_CLASS_COUNT];
static constexpr uint32_t RES_TURN_WINDOW_MS = 2000UL;  // a turn must happen within this time
static constexpr float    RES_TURN_RAD       = 2.6f;    // ~150 degrees counts as "turned around"

// ---- renderer hooks (hot paths: keep tiny) -----------------------------------------------------------------
// True when subchunk sy of the column is not RESIDENT_EMPTY / RESIDENT_DATA (bit 1 of its 2-bit state).
// Layers at or above the world height (a free-fly camera above the world) are never unknown.
static inline bool IRAM_TIER2 resColumnUnknown(const ChunkColumn &col, int sy) {
  return sy < active_sub_y && ((col.residency >> (2 * sy + 1)) & 1U) == 0U;
}
// Bits of the subchunks of a column that are not resident (bit sy).
static inline uint8_t resColumnUnknownMask(const ChunkColumn &col) {
  const uint8_t r = col.residency;
  uint8_t m = 0;
  for (int sy = 0; sy < active_sub_y; ++sy) if (((r >> (2 * sy + 1)) & 1U) == 0U) m |= (uint8_t)(1U << sy);
  return m;
}
// Bits 8*sy..8*sy+7 set for every unloaded subchunk of the column (the 32-row layout of sweepOccupancy()).
static inline uint32_t resColumnUnknownRows(const ChunkColumn &col) {
  const uint8_t m = resColumnUnknownMask(col);
  uint32_t rows = 0;
  for (int sy = 0; sy < MAX_SUB_Y; ++sy) if (m & (1U << sy)) rows |= 0xFFUL << (sy * 8);
  return rows;
}
static inline void resNoteFirstUnknown(int cx, int cz, int sy) {
  const unsigned i = ((unsigned)cz * active_cols_xz + (unsigned)cx) * MAX_SUB_Y + (unsigned)sy;
  res_first_unknown[i >> 3] |= (uint8_t)(1U << (i & 7));
}
static inline bool resFirstUnknownAt(int cx, int cz, int sy) {
  const unsigned i = ((unsigned)cz * active_cols_xz + (unsigned)cx) * MAX_SUB_Y + (unsigned)sy;
  return (res_first_unknown[i >> 3] >> (i & 7)) & 1U;
}
static inline void IRAM_TIER2 resTouchSlot(PoolSlot slot) {
  res_touched[slot >> 3] |= (uint8_t)(1U << (slot & 7));
}
static inline bool resSlotSeen(PoolSlot slot) {   // V64e (R4)
  return ((res_seen[0][slot >> 3] | res_seen[1][slot >> 3]) >> (slot & 7)) & 1U;
}
static inline void resSlotLoaded(PoolSlot slot) {   // V64e (R4): a fresh load counts as seen
  if (slot < MAX_POOL_SLOTS) {
    res_seen[res_seen_cur][slot >> 3] |= (uint8_t)(1U << (slot & 7));
    if (res_fresh[0]) res_fresh[res_seen_cur][slot >> 3] |= (uint8_t)(1U << (slot & 7));   // V64aw
  }
}
static inline bool resSlotFresh(PoolSlot slot) {   // V64aw: loaded within the last 8..16 frames
  if (!res_fresh[0]) return false;
  return ((res_fresh[0][slot >> 3] | res_fresh[1][slot >> 3]) >> (slot & 7)) & 1U;
}
static inline void resNoteHole() {
#if MINESPCLONE_RESIDENCY_METRICS
  if (res_metrics.frame_holes != 0xFFFFU) ++res_metrics.frame_holes;
#endif
}
static inline void resAddHoles(unsigned n) {
#if MINESPCLONE_RESIDENCY_METRICS
  const unsigned v = res_metrics.frame_holes + n;
  res_metrics.frame_holes = (uint16_t)(v > 0xFFFFU ? 0xFFFFU : v);
#else
  (void)n;
#endif
}
// Marks every data slot of a column (V-Sweep reads them all when it enters the column).
static inline void resTouchColumn(const ChunkColumn &col) {
  uint32_t bits = col.nonempty_mask;
  while (bits) { const int sy = __builtin_ctz(bits); bits &= bits - 1; if(!chunkInline(col,sy))resTouchSlot(col.slot_idx[sy]); }
}

// ---- frame, shift and streaming hooks ----------------------------------------------------------------------
static void resFrameBegin() {
  memset(res_first_unknown, 0, window_bitmap_bytes);
  memset(res_touched, 0, sizeof(res_touched));
#if MINESPCLONE_RESIDENCY_METRICS
  res_metrics.frame_holes = 0;
#endif
}

static unsigned resTouchedCount() {
  unsigned n = 0;
  for (unsigned i = 0; i < sizeof(res_touched); ++i) n += (unsigned)__builtin_popcount(res_touched[i]);
  return n;
}

static void resFrameEnd(uint32_t now) {
  {
    unsigned n = 0;
    for (unsigned i = 0; i < window_bitmap_bytes; ++i) n += (unsigned)__builtin_popcount(res_first_unknown[i]);
    res_first_unknown_count = (uint16_t)n;
  }
  {  // V64e (R4): fold this frame into "seen lately", rotate every RES_SEEN_FRAMES frames
    uint8_t *seen = res_seen[res_seen_cur];
    for (unsigned i = 0; i < sizeof(res_touched); ++i) seen[i] |= res_touched[i];
    if (++res_seen_frames >= RES_SEEN_FRAMES || (uint32_t)(now - res_seen_turn_ms) >= RES_SEEN_MAX_MS) resSeenTurn(now);
  }
#if MINESPCLONE_RESIDENCY_METRICS
  ResidencyMetrics &m = res_metrics;
  m.last_holes = m.frame_holes;
  m.last_touched = (uint16_t)resTouchedCount();
  ++m.win_frames;
  m.win_holes_sum += m.last_holes;
  if (m.last_holes) ++m.win_frames_with_holes;
  if (m.last_holes > m.win_holes_max) m.win_holes_max = m.last_holes;
  if (m.last_touched > m.win_touched_max) m.win_touched_max = m.last_touched;
  // Turn timer: a yaw change of RES_TURN_RAD or more inside RES_TURN_WINDOW_MS starts it; the first frame
  // without holes stops it.
  float d = player.yaw - m.turn_ref_yaw;
  while (d > 3.14159265f) d -= 6.2831853f;
  while (d < -3.14159265f) d += 6.2831853f;
  if (d >= RES_TURN_RAD || d <= -RES_TURN_RAD) {
    if (m.turn_active) ++m.turn_unfilled;          // the previous turn never filled
    m.turn_active = true; m.turn_start_ms = now; ++m.turns;
    m.turn_ref_yaw = player.yaw; m.turn_ref_ms = now;
  } else if ((uint32_t)(now - m.turn_ref_ms) > RES_TURN_WINDOW_MS) {
    m.turn_ref_yaw = player.yaw; m.turn_ref_ms = now;
  }
  if (m.turn_active && m.last_holes == 0) {
    const uint32_t ms = now - m.turn_start_ms;
    m.turn_fill_last_ms = ms;
    if (ms > m.turn_fill_max_ms) m.turn_fill_max_ms = ms;
    m.turn_active = false;
  }
#else
  (void)now;
#endif
}

// Number of non-resident subchunks on the pending incoming edge; -1 when the edge left the window.
static int resShiftEdgeMissing() {
  const ResidencyMetrics &m = res_metrics;
  const int32_t base = m.shift_axis == 1 ? (stream_offset_x >> 3) : (stream_offset_z >> 3);
  const int32_t local = m.shift_edge - base;
  if (local < 0 || local >= active_cols_xz) return -1;
  int missing = 0;
  for (int i = 0; i < active_cols_xz; ++i) {
    const ChunkColumn &col = m.shift_axis == 1 ? getRingColumn((int)local, i) : getRingColumn(i, (int)local);
    for (int sy = 0; sy < active_sub_y; ++sy) if (resColumnUnknown(col, sy)) ++missing;
  }
  return missing;
}

// Called after the streamer ran (every physics tick): closes the shift timer once the edge is resident.
static void resStreamTickEnd(uint32_t now) {
  if ((uint32_t)(now - res_seen_turn_ms) >= RES_SEEN_MAX_MS) resSeenTurn(now);   // V64e: no frames lately
#if MINESPCLONE_RESIDENCY_METRICS
  ResidencyMetrics &m = res_metrics;
  if (!m.shift_axis) return;
  const int missing = resShiftEdgeMissing();
  if (missing < 0) { ++m.shift_unfilled; m.shift_axis = 0; return; }
  if (missing) return;
  const uint32_t ms = now - m.shift_ms;
  m.shift_fill_last_ms = ms;
  if (ms > m.shift_fill_max_ms) m.shift_fill_max_ms = ms;
  ++m.shift_filled;
  m.shift_axis = 0;
#else
  (void)now;
#endif
}

static void resSummaryShift(int axis, int new_local, int delta);
// Called after a successful ring shift. new_local is the incoming edge's local column (X shift) or row (Z shift),
// delta the shift (+1 / -1) on that axis.
static void resNoteShift(int axis, int new_local, int delta, uint32_t now) {
  memset(res_first_unknown, 0, window_bitmap_bytes);   // window-local positions moved
  if (res_evicted[0]) for (unsigned i=0;i<3;++i) memset(res_evicted[i], 0, window_bitmap_bytes);   // V64aw: so did the evicted-lately cells
  res_first_unknown_count = 0;
  resSummaryShift(axis, new_local, delta);
#if MINESPCLONE_RESIDENCY_METRICS
  ResidencyMetrics &m = res_metrics;
  if (m.shift_axis) ++m.shift_unfilled;            // the previous edge was still filling
  m.shift_axis = (uint8_t)axis;
  m.shift_edge = (axis == 1 ? (stream_offset_x >> 3) : (stream_offset_z >> 3)) + new_local;
  m.shift_ms = now;
#else
  (void)axis; (void)new_local; (void)now;
#endif
}

// New world, continue, pool rebuild: forget timers and window counts.
static void resReset() {
  res_metrics = ResidencyMetrics{};
  res_metrics.turn_ref_yaw = player.yaw;
  memset(res_touched, 0, sizeof(res_touched));
  memset(res_first_unknown, 0, window_bitmap_bytes);
  res_first_unknown_count = 0;
  memset(res_col_sum, 0xFF, (window_columns * sizeof(ResColumnSummary)));   // V64c
  res_sum_key = 0; res_predicted = 0;
  memset(res_class_loads, 0, sizeof(res_class_loads));   // V64d
  memset(res_seen, 0, sizeof(res_seen)); res_seen_cur = 0; res_seen_frames = 0; res_seen_turn_ms = 0;   // V64e
  if (res_guard_memory) memset(res_guard_memory, 0, res_guard_bytes);   // V64aw: fresh and evicted-lately tables
  res_evicted_cur = 0; res_evicted_turn_ms = 0;
  res_evict_unseen = res_evict_seen = res_evict_dirty = 0;
  res_edge_presaves = res_shift_saves = 0;   // V64f
}

static int resSummaryCount();
static void resReport(bool reset_window) {
#if MINESPCLONE_RESIDENCY_METRICS
  ResidencyMetrics &m = res_metrics;
  const unsigned avg10 = m.win_frames ? (unsigned)((m.win_holes_sum * 10UL + m.win_frames / 2) / m.win_frames) : 0U;
  platformSerialPrintf("[RESIDENCY] frames=%lu holes/frame avg=%u.%u max=%u last=%u frames-with-holes=%lu touched=%u max=%u first-unknown=%u unknown-fog=%u\n",
    (unsigned long)m.win_frames, avg10 / 10U, avg10 % 10U, (unsigned)m.win_holes_max, (unsigned)m.last_holes,
    (unsigned long)m.win_frames_with_holes, (unsigned)m.last_touched, (unsigned)m.win_touched_max,
    (unsigned)res_first_unknown_count, (unsigned)unknown_fog);
  platformSerialPrintf("[RESIDENCY] shift-fill last=%lu max=%lu ms filled=%u unfilled=%u filling=%u turn-fill last=%lu max=%lu ms turns=%u unfilled=%u filling=%u predicted-empty=%u summaries=%u edge-presaves=%u shift-saves=%u\n",
    (unsigned long)m.shift_fill_last_ms, (unsigned long)m.shift_fill_max_ms, (unsigned)m.shift_filled,
    (unsigned)m.shift_unfilled, (unsigned)(m.shift_axis != 0),
    (unsigned long)m.turn_fill_last_ms, (unsigned long)m.turn_fill_max_ms, (unsigned)m.turns,
    (unsigned)m.turn_unfilled, (unsigned)m.turn_active, (unsigned)res_predicted, (unsigned)resSummaryCount(),
    (unsigned)res_edge_presaves, (unsigned)res_shift_saves);
  platformSerialPrintf("[RESIDENCY] load-order=%s loads bubble=%u demand=%u near=%u cone-surface=%u cone=%u rest=%u evict unseen=%u seen=%u dirty=%u\n",
    stream_order_view ? "view" : "nearest", (unsigned)res_class_loads[RES_CLASS_BUBBLE],
    (unsigned)res_class_loads[RES_CLASS_DEMAND], (unsigned)res_class_loads[RES_CLASS_NEAR], (unsigned)res_class_loads[RES_CLASS_CONE_SURFACE],
    (unsigned)res_class_loads[RES_CLASS_CONE], (unsigned)res_class_loads[RES_CLASS_REST],
    (unsigned)res_evict_unseen, (unsigned)res_evict_seen, (unsigned)res_evict_dirty);
  if (!reset_window) return;
  m.win_frames = m.win_holes_sum = m.win_frames_with_holes = 0;
  m.win_holes_max = m.win_touched_max = 0;
#endif
}

// ---- V64c (R2): column summaries and empty prediction ------------------------------------------------------------
static inline ResColumnSummary &resSummary(int cx, int cz) {   // window-local column, physical ring slot
  int rx = (cx + ring_origin_cx) % active_cols_xz, rz = (cz + ring_origin_cz) % active_cols_xz;
  if (rx < 0) rx += active_cols_xz;
  if (rz < 0) rz += active_cols_xz;
  return res_col_sum[rz * active_cols_xz + rx];
}
// Everything a summary depends on: where the window sits (offset, ring origin, size) and the world's generator inputs.
static uint32_t resSummaryKeyAt(int32_t ox, int32_t oz, int rcx, int rcz) {
  uint32_t h = 2166136261u;
  const uint32_t parts[6] = { (uint32_t)ox, (uint32_t)oz,
    (uint32_t)rcx | ((uint32_t)rcz << 8) | ((uint32_t)active_cols_xz << 16) | ((uint32_t)active_world_h << 24),
    worldSeed, (uint32_t)cfg.world_preset | ((uint32_t)generatorVersion << 8) | ((uint32_t)cfg.water_level << 16)
               | ((uint32_t)cfg.base_ground << 24), (uint32_t)active_sub_y };
  for (unsigned i = 0; i < 6; ++i) h = (h ^ parts[i]) * 16777619u;
  return h | 1U;   // 0 means "nothing computed"
}
static inline uint32_t resSummaryKey() { return resSummaryKeyAt(stream_offset_x, stream_offset_z, ring_origin_cx, ring_origin_cz); }

// Lowest terrain and highest possible block of the 8x8 block columns starting at world (bx, bz). Mirrors what
// generateSubchunk() can place above the terrain, erring high: water up to the water level, a v2+ tree from any
// candidate origin within 4 blocks (trunk + 2 crown, no density or climate test), a v0/v1 tree 6 above.
static ResColumnSummary resComputeColumnSummary(int32_t bx, int32_t bz) {
  int low = 255, high = 0;
  for (int z = 0; z < 8; ++z) for (int x = 0; x < 8; ++x) {
    const int h = terrainHeight((int)bx + x, (int)bz + z);
    if (h < low) low = h;
    if (h > high) high = h;
  }
  int top = high;
  if (cfg.world_preset != 3) {
    if (cfg.water_level > top) top = cfg.water_level;
    if (generatorVersion >= 2) {
      const int radius = 4;
      for (int cz = noiseCell((int)bz - radius, 8); cz <= noiseCell((int)bz + 7 + radius, 8); ++cz)
        for (int cx = noiseCell((int)bx - radius, 8); cx <= noiseCell((int)bx + 7 + radius, 8); ++cx) {
          const uint32_t pos = hash2d(cx, cz, fieldSeed(2003));
          const int wx = cx * 8 + int(pos & 7), wz = cz * 8 + int((pos >> 3) & 7);
          if (wx < bx - radius || wx > bx + 7 + radius || wz < bz - radius || wz > bz + 7 + radius) continue;
          const int h = terrainHeight(wx, wz);
          if (h >= 25 || h <= cfg.water_level + 1) continue;   // treeAllowed() needs both
          int trunk = 3 + int(hash2d(wx, wz, fieldSeed(2005)) % 5);
          if (h + trunk + 2 >= active_world_h) trunk = active_world_h - h - 3;
          if (trunk < 3) continue;
          if (h + trunk + 2 > top) top = h + trunk + 2;
        }
      if (generatorVersion >= 8 && (cfg.world_preset == 5 || cfg.world_preset == 8)) {
        for (int cz = noiseCell((int)bz, 4); cz <= noiseCell((int)bz + 7, 4); ++cz)
          for (int cx = noiseCell((int)bx, 4); cx <= noiseCell((int)bx + 7, 4); ++cx) {
            const uint32_t pos = hash2d(cx, cz, fieldSeed(2010));
            const int wx = cx * 4 + int(pos % 3U), wz = cz * 4 + int((pos >> 4) % 3U);
            if (wx < bx || wx > bx + 7 || wz < bz || wz > bz + 7) continue;
            const int h = terrainHeight(wx, wz);
            if (h <= cfg.water_level || h >= 28) continue;
            const int ch = cactusHeightAt(wx, wz, h, active_world_h);
            if (ch >= 1 && h + ch > top) top = h + ch;
          }
      }
    } else if (high + 6 > top) top = high + 6;
  }
  if (top > 254) top = 254;
  return ResColumnSummary{ (uint8_t)low, (uint8_t)top };
}

static int resSummaryCount() {
  if (!res_col_sum) return 0;
  int n = 0;
  for (int cz = 0; cz < active_cols_xz; ++cz) for (int cx = 0; cx < active_cols_xz; ++cx)
    if (resSummary(cx, cz).top != RES_SUM_NONE) ++n;
  return n;
}

// One column per streaming tick, nearest the player first, so a ring shift does not stall on 5..6 columns at once.
static void resSummaryStep(int pcx, int pcz) {
  const uint32_t key = resSummaryKey();
  if (key != res_sum_key) { memset(res_col_sum, 0xFF, (window_columns * sizeof(ResColumnSummary))); res_sum_key = key; }
  int best = -1, bestCx = 0, bestCz = 0;
  for (int cz = 0; cz < active_cols_xz; ++cz) for (int cx = 0; cx < active_cols_xz; ++cx) {
    if (resSummary(cx, cz).top != RES_SUM_NONE) continue;
    const int d = (cx - pcx) * (cx - pcx) + (cz - pcz) * (cz - pcz);
    if (best < 0 || d < best) { best = d; bestCx = cx; bestCz = cz; }
  }
  if (best < 0) return;
  resSummary(bestCx, bestCz) = resComputeColumnSummary(stream_offset_x + bestCx * 8, stream_offset_z + bestCz * 8);
}

// The incoming edge's summaries belong to the outgoing columns: drop them, keep the rest if they were current.
static void resSummaryShift(int axis, int new_local, int delta) {
  const int n = active_cols_xz;
  const int32_t ox = stream_offset_x - (axis == 1 ? delta * 8 : 0), oz = stream_offset_z - (axis == 2 ? delta * 8 : 0);
  const int rcx = axis == 1 ? ((ring_origin_cx - delta) % n + n) % n : ring_origin_cx;
  const int rcz = axis == 2 ? ((ring_origin_cz - delta) % n + n) % n : ring_origin_cz;
  if (res_sum_key != resSummaryKeyAt(ox, oz, rcx, rcz)) return;   // already stale: the next step starts over
  for (int i = 0; i < n; ++i) {
    ResColumnSummary &s = axis == 1 ? resSummary(new_local, i) : resSummary(i, new_local);
    s.low = s.top = RES_SUM_NONE;
  }
  res_sum_key = resSummaryKey();
}

// True when subchunk sy of window column (cx, cz) can be set RESIDENT_EMPTY without running the generator.
static inline bool resPredictEmpty(int cx, int sy, int cz) {
  const ResColumnSummary &s = resSummary(cx, cz);
  return s.top != RES_SUM_NONE && sy * 8 > (int)s.top && res_sum_key == resSummaryKey();
}
