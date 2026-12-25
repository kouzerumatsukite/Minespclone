// V64a (R0): scripted-camera residency benchmark. The same path for every V64 step, so R1-R5 have numbers to beat:
//   settle at spawn, walk straight +X across several ring shifts, turn 180 degrees, walk back, dig straight down.
// Runs the real physics step (ring shifts, streaming tick, crosshair), then renders a frame (HDDA, Interlace on,
// as on the board), on the host clock (80 ms per frame, about the ESP8266 HDDA frame time).
// Pool sizes: the owner's 20 and 28 slots, plus a 104-slot pool (whole 5x5 window) as the control,
// counted in the RAM those slots took at 344 B (V64at: slots are 240 B and packed, so the same RAM holds more),
// default 5x5 window. Prints one [RESPATH] line per phase and pool; the checks only cover the metric machinery.
//   g++ -std=c++17 -O1 tests/cpp/residency_path_test.cpp -o residency_path_test -lm
// Run from a scratch directory (it creates and wipes ./saves). Engine chatter goes to stdout; results to stderr.
#define MINESPCLONE_TEST_HOOKS 1
#include "../../desktop/native_platform.h"
#include "../../firmware/minespclone/src/core/engine.h"
#include <filesystem>
#include <cstring>

static int g_fail = 0;
#define CHECK(c) do { if (!(c)) { ++g_fail; std::fprintf(stderr, "[RESPATH] FAIL line %d: %s\n", __LINE__, #c); } } while (0)

static uint32_t g_now = 1000000;
static uint32_t nowHook() { return g_now; }
static const uint32_t FRAME_MS = 80;

// V64at: pool sizes in the benchmark are the RAM of that many 344 B slots (before packed subchunks).
static int slotsForRam(int oldSlots) { return (int)((size_t)oldSlots * 344U / sizeof(SubChunk)); }
static bool newWorldCols(int poolSlots, int cols);
static bool newWorld(int poolSlots) { return newWorldCols(poolSlots, 0); }
static bool newWorldCols(int poolSlots, int cols) {
  g_test_now_hook = nullptr;
  std::filesystem::remove_all("saves"); std::filesystem::create_directories("saves");
  regionstore::invalidateCache();
  setDefaultConfig(); cfg.max_pool_slots = (uint8_t)poolSlots;
  if (cols) cfg.cols_xz = (uint8_t)cols;
  applyWorldPreset(0); cfg.play_mode = 1;   // V63hn moved the defaults to Riverlands and play mode 0; the benchmark keeps the preset it was measured on
  worldSeed = 1;   // preset 0, seed 1: the spawn area fits a 20-slot pool (16 data slots + 4 kept for edits)
  renderer_mode = 0; vertical_sweep = false;
  initTexturesAndPalette(); fs_ready = true;
  const bool ok = initNewWorld();
  g_now = 1000000; g_test_now_hook = nowHook;
  player.yaw = 0.0f; player.pitch = -0.12f;
  resReset();
  return ok;
}

static int groundY() {
  const int gx = stream_offset_x + (int)player.x, gz = stream_offset_z + (int)player.z;
  int h = terrainHeight(gx, gz);
  if (h < cfg.water_level) h = cfg.water_level;
  return h + 1;
}

struct PhaseStats {
  unsigned frames = 0, framesWithHoles = 0, holesMax = 0, touchedMax = 0;
  uint64_t holes = 0;
  uint32_t loads0 = 0, evict0 = 0, reloads0 = 0, filled0 = 0, unfilled0 = 0;
  void begin() {
    *this = PhaseStats{};
    loads0 = g_pool_diag.loads; evict0 = g_pool_diag.evictions; reloads0 = g_pool_diag.recent_reloads;
    filled0 = res_metrics.shift_filled; unfilled0 = res_metrics.shift_unfilled;
  }
  void frame() {
    ++frames; holes += res_metrics.last_holes;
    if (res_metrics.last_holes) ++framesWithHoles;
    if (res_metrics.last_holes > holesMax) holesMax = res_metrics.last_holes;
    if (res_metrics.last_touched > touchedMax) touchedMax = res_metrics.last_touched;
  }
};

// One frame: physics (with shifts and streaming), then render.
static void frame(PhaseStats& st, float fwd, bool walkOnGround, bool mine) {
  g_now += FRAME_MS;
  if (walkOnGround) player.y = (float)groundY();
  engineStepPhysics(FRAME_MS / 1000.0f, g_now, fwd, 0.0f, false, false, mine, false);
  if (walkOnGround) player.y = (float)groundY();
  engineRenderViewport();
  st.frame();
}

// V64i: which chunk loading switches are off, for the report line.
static const char* featureTag() {
  static char t[64]; t[0] = 0;
  static const struct { uint8_t f; const char* n; } k[] = {{RES_F_DEMAND, "demand"}, {RES_F_PREDICT, "predict"},
    {RES_F_EVICT_VIEW, "evict"}, {RES_F_PRESAVE, "presave"}, {RES_F_COOLDOWN, "cooldown"}, {RES_F_SWAP, "swap"}, {RES_F_NEAR, "near"}};
  for (auto& e : k) if (!(res_features & e.f)) { std::strcat(t, " -"); std::strcat(t, e.n); }
  return t;
}

static void report(int pool, const char* phase, const PhaseStats& st) {
  const uint32_t loads = g_pool_diag.loads - st.loads0, ev = g_pool_diag.evictions - st.evict0;
  const uint32_t reloads = g_pool_diag.recent_reloads - st.reloads0;
  const unsigned avg10 = st.frames ? (unsigned)((st.holes * 10 + st.frames / 2) / st.frames) : 0;
  std::fprintf(stderr,
    "[RESPATH] pool=%d%s%s %-6s slots=%d frames=%u holes/frame avg=%u.%u max=%u frames-with-holes=%u touched-max=%u "
    "loads=%u evictions=%u recent-reloads=%u thrash=%u%% shift-fill filled=%u unfilled=%u last=%lu max=%lu ms "
    "turn-fill last=%lu ms turns=%u\n",
    pool, stream_order_view ? "" : " nearest", res_features == RES_F_ALL ? "" : featureTag(), phase, active_pool_slots, st.frames, avg10 / 10, avg10 % 10, st.holesMax, st.framesWithHoles, st.touchedMax,
    (unsigned)loads, (unsigned)ev, (unsigned)reloads, loads ? (unsigned)(reloads * 100 / loads) : 0,
    (unsigned)(res_metrics.shift_filled - st.filled0), (unsigned)(res_metrics.shift_unfilled - st.unfilled0),
    (unsigned long)res_metrics.shift_fill_last_ms, (unsigned long)res_metrics.shift_fill_max_ms,
    (unsigned long)res_metrics.turn_fill_last_ms, (unsigned)res_metrics.turns);
}

static void runPath(int pool) {
  if (!newWorld(slotsForRam(pool))) { std::fprintf(stderr, "[RESPATH] pool=%d: new world failed\n", pool); ++g_fail; return; }
  player.freefly = true; player.noclip = true;   // walk: follow the terrain height, never blocked
  PhaseStats st;
  st.begin(); for (int i = 0; i < 40; ++i) frame(st, 0.0f, true, false); report(pool, "settle", st);
  st.begin(); for (int i = 0; i < 100; ++i) frame(st, 1.0f, true, false); report(pool, "walk", st);
  const uint16_t turns0 = res_metrics.turns;
  st.begin();
  for (int i = 0; i < 4; ++i) { player.yaw += 3.14159265f / 4; frame(st, 0.0f, true, false); }
  for (int i = 0; i < 60; ++i) frame(st, 0.0f, true, false);
  report(pool, "turn", st);
  CHECK(res_metrics.turns == turns0 + 1);
  st.begin(); for (int i = 0; i < 50; ++i) frame(st, 1.0f, true, false); report(pool, "back", st);
  // Dig down: normal physics (gravity, collision); every 4th frame the block under the feet is mined, as a
  // player digging a 1x1 shaft would, down to the layer above bedrock.
  player.freefly = false; player.noclip = false; player.pitch = -1.25f;
  const float y0 = player.y;
  st.begin();
  for (int i = 0; i < 160; ++i) {
    if ((i & 3) == 0 && player.on_ground) {
      const int bx = (int)floorf(player.x), by = (int)floorf(player.y + 0.01f) - 1, bz = (int)floorf(player.z);
      if (by >= 2) worldSetVoxel(bx, by, bz, BLOCK_AIR, false);
    }
    frame(st, 0.0f, false, false);
  }
  report(pool, "dig", st);
  std::fprintf(stderr, "[RESPATH] pool=%d dig went from y=%.1f to y=%.1f\n", pool, y0, player.y);
  CHECK(player.y < y0 - 3.0f);
  resReport();   // the serial line as the board prints it (stdout)
}

// Each renderer counts a hole when a subchunk in view is not resident, and none when everything is.
static void holeCountsPerRenderer() {
  CHECK(newWorld(0));
  for (int i = 0; i < 300; ++i) { g_now += 100; update3DChunkStreaming(4, "stream"); }
  int unknown = 0;
  for (int cz = 0; cz < active_cols_xz; ++cz) for (int cx = 0; cx < active_cols_xz; ++cx)
    for (int sy = 0; sy < active_sub_y; ++sy) if (!worldSubChunkIsKnown(cx, sy, cz)) ++unknown;
  CHECK(unknown == 0);
  const int pcx = ((int)player.x) >> 3, pcz = ((int)player.z) >> 3, psy = ((int)(player.y + 1.6f)) >> 3;
  for (int mode = 0; mode < 5; ++mode) {
    renderer_mode = (uint8_t)mode; vertical_sweep = mode == 1;
    if (mode >= 2) {if(mode==4)plane_width=16;CHECK(preparePlaneLanes(plane_width));}
    cfg.interlaced_lcd = false;
    player.yaw = 0.0f; player.pitch = -0.12f;
    engineRenderViewport();
    const unsigned full = res_metrics.last_holes, touched = res_metrics.last_touched;
    // A free-fly eye above the world: the layers over the world height are not unloaded space.
    const float keepY = player.y;
    player.y = (float)active_world_h + 12.0f; player.pitch = 0.0f;
    engineRenderViewport();
    const unsigned above = res_metrics.last_holes;
    CHECK(above == 0);
    player.y = keepY; player.pitch = -0.12f;
    // Unload the subchunk in front of the eye (+X) at eye height.
    world_chunks_frozen = true;
    CHECK(unloadSubChunk(pcx + 1, psy, pcz));
    engineRenderViewport();
    const unsigned holes = res_metrics.last_holes;
    std::fprintf(stderr, "[RESPATH] renderer %-9s holes all-loaded=%u above-world=%u one-unloaded=%u touched=%u\n",
                 rendererName(), full, above, holes, touched);
    CHECK(full == 0);
    CHECK(holes > 0);
    CHECK(touched > 0);
    world_chunks_frozen = false;
    for (int i = 0; i < 20; ++i) { g_now += 100; update3DChunkStreaming(4, "stream"); }
    CHECK(worldSubChunkIsKnown(pcx + 1, psy, pcz));
  }
  releasePlaneLanes();
  renderer_mode = 0; vertical_sweep = false; cfg.interlaced_lcd = true;
}

// V64b (R1): Unknown chunks = Fog stops every renderer at unloaded space, Air keeps the old look, and each ray
// marks only the first unloaded subchunk it meets (R3 will load those first).
static unsigned frameHash(unsigned *differs, const uint16_t *other) {
  unsigned h = 2166136261u, d = 0;
  for (int i = 0; i < 128 * 128; ++i) { h = (h ^ native_framebuffer[i]) * 16777619u; if (other && other[i] != native_framebuffer[i]) ++d; }
  if (differs) *differs = d;
  return h;
}
static void writePpm(const char *name) {   // 128x128 RGB565 framebuffer as a PPM, for looking at Air / Fog by eye
  FILE *f = std::fopen(name, "wb");
  if (!f) return;
  std::fprintf(f, "P6\n128 128\n255\n");
  for (int i = 0; i < 128 * 128; ++i) {
    const uint16_t c = native_framebuffer[i];
    const unsigned char rgb[3] = { (unsigned char)((c >> 11) << 3), (unsigned char)(((c >> 5) & 63) << 2), (unsigned char)((c & 31) << 3) };
    std::fwrite(rgb, 1, 3, f);
  }
  std::fclose(f);
}
static void unknownFog() {
  CHECK(newWorld(0));
  for (int i = 0; i < 300; ++i) { g_now += 100; update3DChunkStreaming(4, "stream"); }
  const int pcx = ((int)player.x) >> 3, pcz = ((int)player.z) >> 3, psy = ((int)(player.y + 1.6f)) >> 3;
  static uint16_t air[128 * 128];
  for (int mode = 0; mode < 5; ++mode) {   // HDDA, V-Sweep, Plane SoA, Plane AoS
    renderer_mode = (uint8_t)mode; vertical_sweep = mode == 1;
    if (mode >= 2) {if(mode==4)plane_width=16;CHECK(preparePlaneLanes(plane_width));}
    cfg.interlaced_lcd = false;
    player.yaw = 0.0f; player.pitch = 0.0f;
    // All loaded: Fog and Air draw the same frame.
    unknown_fog = 0; engineRenderViewport(); std::memcpy(air, native_framebuffer, sizeof(air));
    unknown_fog = 1; engineRenderViewport();
    unsigned sameDiff = 0; frameHash(&sameDiff, air);
    CHECK(sameDiff == 0);
    // Two unloaded subchunks in a row ahead (+X) at eye height.
    world_chunks_frozen = true;
    CHECK(unloadSubChunk(pcx + 1, psy, pcz));
    CHECK(unloadSubChunk(pcx + 2, psy, pcz));
    unknown_fog = 0; engineRenderViewport(); std::memcpy(air, native_framebuffer, sizeof(air));
    char name[32];
    std::snprintf(name, sizeof name, "unknown_r%d_air.ppm", mode); writePpm(name);
    const bool airFirst = resFirstUnknownAt(pcx + 1, pcz, psy), airSecond = resFirstUnknownAt(pcx + 2, pcz, psy);
    const unsigned airFirstCount = res_first_unknown_count;
    unknown_fog = 1; engineRenderViewport();
    unsigned fogDiff = 0; frameHash(&fogDiff, air);
    std::snprintf(name, sizeof name, "unknown_r%d_fog.ppm", mode); writePpm(name);
    const bool fogFirst = resFirstUnknownAt(pcx + 1, pcz, psy), fogSecond = resFirstUnknownAt(pcx + 2, pcz, psy);
    std::fprintf(stderr, "[RESPATH] fog %-9s same-when-loaded=%s pixels-changed=%u first-unknown air=%u fog=%u "
                 "first=%d/%d second=%d/%d\n", rendererName(), sameDiff == 0 ? "yes" : "no", fogDiff,
                 airFirstCount, (unsigned)res_first_unknown_count, airFirst, fogFirst, airSecond, fogSecond);
    CHECK(fogDiff > 0);               // Fog hides what Air showed through the hole
    CHECK(airFirst && fogFirst);      // the first unloaded subchunk is requested in both modes
    CHECK(!airSecond && !fogSecond);  // the one behind it is not
    world_chunks_frozen = false;
    for (int i = 0; i < 40; ++i) { g_now += 100; update3DChunkStreaming(4, "stream"); }
    CHECK(worldSubChunkIsKnown(pcx + 1, psy, pcz) && worldSubChunkIsKnown(pcx + 2, psy, pcz));
  }
  unknown_fog = 0;
  releasePlaneLanes();
  renderer_mode = 0; vertical_sweep = false; cfg.interlaced_lcd = true;
}

// V64c (R2): every window column gets a summary within a few ticks, sky subchunks above it are set empty from it,
// and a stored record (an edit up in the sky) still wins over the prediction.
static void predictedEmpty() {
  CHECK(newWorld(0));
  for (int i = 0; i < 300; ++i) { g_now += 100; update3DChunkStreaming(4, "stream"); }
  const int cols = active_cols_xz * active_cols_xz;
  CHECK(resSummaryCount() == cols);
  const unsigned streamed = res_predicted;
  // A column whose top subchunk is predicted empty.
  int ex = -1, ez = -1;
  const int sky = active_sub_y - 1;
  for (int cz = 0; cz < active_cols_xz && ex < 0; ++cz) for (int cx = 1; cx < active_cols_xz && ex < 0; ++cx)   // not column 0: it leaves on the shift below
    if (resPredictEmpty(cx, sky, cz) && resPredictEmpty((cx + 1) % active_cols_xz, sky, cz)) { ex = cx; ez = cz; }
  CHECK(ex >= 0);
  if (ex < 0) return;
  const int ox = (ex + 1) % active_cols_xz;
  // Unedited: unload and reload, it comes back empty without the generator.
  CHECK(unloadSubChunk(ox, sky, ez));
  const unsigned before = res_predicted;
  CHECK(loadSubChunkResult(ox, sky, ez, "test") == LOAD_OK);
  CHECK(res_predicted == before + 1);
  CHECK(chunkSubChunkResidency(getRingColumn(ox, ez), sky) == SUBCHUNK_RESIDENT_EMPTY);
  // Edited: a block placed up in the sky, saved and unloaded, loads back from storage.
  const int x = ex * 8 + 3, y = sky * 8 + 5, z = ez * 8 + 4;
  CHECK(worldSetVoxel(x, y, z, BLOCK_STONE));
  CHECK(unloadSubChunk(ex, sky, ez));            // saves the dirty column first
  CHECK(worldGetVoxel(x, y, z) == BLOCK_AIR);    // unloaded reads as air
  const unsigned before2 = res_predicted;
  CHECK(loadSubChunkResult(ex, sky, ez, "test") == LOAD_OK);
  CHECK(res_predicted == before2);               // not predicted: the stored record was read
  CHECK(worldGetVoxel(x, y, z) == BLOCK_STONE);
  // A ring shift keeps the summaries of the columns that stay and recomputes only the new edge.
  CHECK(shiftWorldRing(1, 0));
  CHECK(resSummaryCount() == cols - active_cols_xz);
  for (int i = 0; i < 40; ++i) { g_now += 100; update3DChunkStreaming(4, "stream"); }
  CHECK(resSummaryCount() == cols);
  std::fprintf(stderr, "[RESPATH] predict summaries=%d/%d predicted-while-streaming=%u stored-edit-kept=%s\n",
               resSummaryCount(), cols, streamed, worldGetVoxel(x - 8, y, z) == BLOCK_STONE ? "yes" : "no");
  CHECK(worldGetVoxel(x - 8, y, z) == BLOCK_STONE);   // the edit, one column over after the +X shift
}

// The shift timer closes when the incoming edge is resident, and counts an edge that never filled.
// V64d (R3): with Load order View, a subchunk the rays asked for loads before an equally near one behind the player,
// the protection bubble loads before both, and once the first unloaded subchunk on a ray is in, the next frame asks
// for the one behind it. Load order Nearest keeps the V63 order (the one behind, earlier in the scan, first).
static void loadOrder() {
  for (int view = 1; view >= 0; --view) {
    CHECK(newWorld(0));
    stream_order_view = (uint8_t)view;
    for (int i = 0; i < 300; ++i) { g_now += 100; update3DChunkStreaming(4, "stream"); }
    const int pcx = ((int)player.x) >> 3, pcz = ((int)player.z) >> 3, psy = ((int)(player.y + 1.0f)) >> 3;
    CHECK(pcx >= 1 && pcx + 2 < active_cols_xz);
    player.yaw = 0.0f; player.pitch = 0.0f; cfg.interlaced_lcd = false;
    world_chunks_frozen = true;
    CHECK(unloadSubChunk(pcx - 1, psy, pcz));        // behind the player
    CHECK(unloadSubChunk(pcx + 1, psy, pcz));        // ahead, same distance, first unloaded on the rays
    CHECK(unloadSubChunk(pcx + 2, psy, pcz));        // behind that one on the same rays
    const int feet = ((int)floorf(player.y)) >> 3, below = feet > 0 ? feet - 1 : 0;
    // View only: the subchunk under the feet (bubble) is as near as the one behind and must still come first.
    const bool belowUnloaded = view && unloadSubChunk(pcx, below, pcz);
    engineRenderViewport();
    CHECK(resFirstUnknownAt(pcx + 1, pcz, psy));
    CHECK(!resFirstUnknownAt(pcx + 2, pcz, psy));
    world_chunks_frozen = false;
    const uint16_t bubble0 = res_class_loads[RES_CLASS_BUBBLE], demand0 = res_class_loads[RES_CLASS_DEMAND];
    if (belowUnloaded) {
      g_now += 100; update3DChunkStreaming(1, "stream");
      CHECK(worldSubChunkIsKnown(pcx, below, pcz));
      CHECK(res_class_loads[RES_CLASS_BUBBLE] == bubble0 + 1);
    }
    g_now += 100; update3DChunkStreaming(1, "stream");
    const bool aheadFirst = worldSubChunkIsKnown(pcx + 1, psy, pcz), behindFirst = worldSubChunkIsKnown(pcx - 1, psy, pcz);
    world_chunks_frozen = true; engineRenderViewport(); world_chunks_frozen = false;
    const bool nextAsked = resFirstUnknownAt(pcx + 2, pcz, psy);
    std::fprintf(stderr, "[RESPATH] load order %-7s bubble-first=%s then ahead=%d behind=%d next-on-ray-asked=%d "
                 "loads bubble=%u demand=%u\n", view ? "view" : "nearest", belowUnloaded ? "yes" : "n/a",
                 aheadFirst, behindFirst, nextAsked, (unsigned)(res_class_loads[RES_CLASS_BUBBLE] - bubble0),
                 (unsigned)(res_class_loads[RES_CLASS_DEMAND] - demand0));
    if (view) {
      CHECK(aheadFirst && !behindFirst && res_class_loads[RES_CLASS_DEMAND] == demand0 + 1);
      CHECK(nextAsked);                                // the request moved outwards along the rays
    } else {
      CHECK(behindFirst && !aheadFirst);
    }
    for (int i = 0; i < 40; ++i) { g_now += 100; update3DChunkStreaming(4, "stream"); }
    CHECK(worldSubChunkIsKnown(pcx - 1, psy, pcz) && worldSubChunkIsKnown(pcx + 2, psy, pcz));
  }
  stream_order_view = 1; cfg.interlaced_lcd = true;
}

// V64e (R4): with Load Order View and a full pool, background (rest) loads never evict, a victim that is neither on
// screen lately nor in the view cone goes first, and a clean one before a dirty one.
static void evictOrder() {
  CHECK(newWorld(slotsForRam(28)));
  stream_order_view = 1; cfg.interlaced_lcd = false; player.yaw = 0.0f; player.pitch = -0.12f;
  for (int i = 0; i < 60; ++i) { g_now += 100; update3DChunkStreaming(4, "stream"); engineRenderViewport(); }
  CHECK(poolFreeCount() <= EMERGENCY_MIN_FREE_SLOTS + 1);
  const int pcx = ((int)floorf(player.x)) >> 3, pcz = ((int)floorf(player.z)) >> 3;
  const int psy = ((int)floorf(player.y + 1.0f)) >> 3;
  StreamOrder o; streamOrderPrepare(o, pcx, pcz);
  // Victims a demand load may take: loaded, not seen lately, ranked below demand, outside the protection envelope.
  int pminx, pmaxx, pminy, pmaxy, pminz, pmaxz;
  worldPlayerProtectionBounds(pminx, pmaxx, pminy, pmaxy, pminz, pmaxz);
  int victims = 0, idle = 0, keep_cx = -1, keep_cz = -1;
  bool victim_col[MAX_COLS_XZ][MAX_COLS_XZ] = {};
  for (int cz = 0; cz < active_cols_xz; ++cz) for (int cx = 0; cx < active_cols_xz; ++cx) {
    const ChunkColumn &col = getRingColumn(cx, cz);
    for (int sy = 0; sy < active_sub_y; ++sy) if ((col.nonempty_mask >> sy) & 1U) {
      const uint8_t k = streamOrderClass(o, cx, sy, cz);
      if (resSlotSeen(col.slot_idx[sy]) || k <= RES_CLASS_DEMAND) continue;
      if (worldSubChunkProtectsPlayer(cx, sy, cz, pminx, pmaxx, pminy, pmaxy, pminz, pmaxz)) continue;
      ++victims; victim_col[cx][cz] = true; keep_cx = cx; keep_cz = cz;
      if (k == RES_CLASS_REST) ++idle;
    }
  }
  const int used0 = active_pool_slots - poolFreeCount();
  CHECK(!evictForLoad(o, pcx, psy, pcz, RES_CLASS_REST, 0, "test", "test"));   // background never evicts
  CHECK(active_pool_slots - poolFreeCount() == used0);
  // Clean before dirty: with no idle victim, edit every victim column but one; the victim must come from that one.
  int dirtied = 0;
  if (idle == 0 && victims > 0)
    for (int cz = 0; cz < active_cols_xz; ++cz) for (int cx = 0; cx < active_cols_xz; ++cx)
      if (victim_col[cx][cz] && !(cx == keep_cx && cz == keep_cz)) {
        const ChunkColumn &col = getRingColumn(cx, cz);
        for (int sy = 0; sy < active_sub_y; ++sy) if ((col.nonempty_mask >> sy) & 1U) {
          worldSetVoxel(cx * 8 + 3, sy * 8 + 3, cz * 8 + 3, BLOCK_PLANKS, false);   // an edit marks the column dirty
          if (getRingColumn(cx, cz).dirty) ++dirtied;
          break;
        }
      }
  const uint8_t keep_mask0 = keep_cx >= 0 ? getRingColumn(keep_cx, keep_cz).nonempty_mask : 0;
  const uint16_t unseen0 = res_evict_unseen, dirty0 = res_evict_dirty, seen0 = res_evict_seen;
  const bool ev = evictForLoad(o, pcx, psy, pcz, RES_CLASS_DEMAND, 0, "test", "test");
  std::fprintf(stderr, "[RESPATH] evict order: victims=%d idle=%d dirtied=%d, demand load evicted=%d unseen=%u dirty=%u seen=%u\n",
               victims, idle, dirtied, ev, (unsigned)(res_evict_unseen - unseen0), (unsigned)(res_evict_dirty - dirty0),
               (unsigned)(res_evict_seen - seen0));
  CHECK(victims > 0 && ev);
  CHECK(res_evict_unseen == unseen0 + 1 && res_evict_seen == seen0);   // an unseen one went
  if (dirtied > 0) {
    CHECK(res_evict_dirty == dirty0);                                   // a clean one went...
    CHECK(getRingColumn(keep_cx, keep_cz).nonempty_mask != keep_mask0); // ...from the one clean victim column
  }
  cfg.interlaced_lcd = true;
}

// V64i: each Chunk Loading switch turns off its part only.
static void featureSwitches() {
  // Predict empty off: a predictable sky subchunk is generated, not predicted.
  CHECK(newWorld(0));
  for (int i = 0; i < 300; ++i) { g_now += 100; update3DChunkStreaming(4, "stream"); }
  const int sky = active_sub_y - 1;
  int ex = -1, ez = -1;
  for (int cz = 0; cz < active_cols_xz && ex < 0; ++cz) for (int cx = 0; cx < active_cols_xz && ex < 0; ++cx)
    if (resPredictEmpty(cx, sky, cz)) { ex = cx; ez = cz; }
  CHECK(ex >= 0);
  if (ex >= 0) {
    res_features = RES_F_ALL & ~RES_F_PREDICT;
    CHECK(unloadSubChunk(ex, sky, ez));
    const unsigned p0 = res_predicted;
    CHECK(loadSubChunkResult(ex, sky, ez, "test") == LOAD_OK);
    CHECK(res_predicted == p0);                                    // generated, not predicted
    CHECK(worldSubChunkIsKnown(ex, sky, ez));
    res_features = RES_F_ALL;
    CHECK(unloadSubChunk(ex, sky, ez));
    CHECK(loadSubChunkResult(ex, sky, ez, "test") == LOAD_OK);
    CHECK(res_predicted == p0 + 1);                                // back on: predicted again
  }
  // Ray demand off: the first unloaded subchunk on the rays is still marked, but ranks as view cone / rest.
  const int pcx = ((int)player.x) >> 3, pcz = ((int)player.z) >> 3, psy = ((int)(player.y + 1.0f)) >> 3;
  player.yaw = 0.0f; player.pitch = 0.0f; cfg.interlaced_lcd = false;
  world_chunks_frozen = true;
  CHECK(unloadSubChunk(pcx + 1, psy, pcz));
  engineRenderViewport();
  world_chunks_frozen = false;
  CHECK(resFirstUnknownAt(pcx + 1, pcz, psy));
  StreamOrder o; streamOrderPrepare(o, pcx, pcz);
  CHECK(streamOrderClass(o, pcx + 1, psy, pcz) == RES_CLASS_DEMAND);
  res_features = RES_F_ALL & ~RES_F_DEMAND;
  CHECK(streamOrderClass(o, pcx + 1, psy, pcz) > RES_CLASS_DEMAND);
  res_features = RES_F_ALL; cfg.interlaced_lcd = true;
  // Edge pre-save switch applies specifically to the legacy periodic queue.
#if MINESPCLONE_SAVE_DEBOUNCE
  const bool oldDebounce=dirty_save_debounce_enabled; dirty_save_debounce_enabled=false;
#endif
  for (int off = 1; off >= 0; --off) {
    CHECK(newWorld(0));
    for (int i = 0; i < 300; ++i) { g_now += 100; update3DChunkStreaming(4, "stream"); }
    res_features = off ? (uint8_t)(RES_F_ALL & ~RES_F_PRESAVE) : (uint8_t)RES_F_ALL;
    player.x = (float)((active_cols_xz / 2 + 1) * 8 + 4);   // east of the centre column: a +X shift drops column 0
    const int x = 2, z = (active_cols_xz / 2) * 8 + 2, y = groundY() + 1;
    CHECK(worldSetVoxel(x, y, z, BLOCK_STONE, false));
    const uint16_t pre0 = res_edge_presaves;
    for (int i = 0; i < 60; ++i) { g_now += 100; serviceDirtySaveQueue(g_now); }
    std::fprintf(stderr, "[RESPATH] edge pre-save %s: background edge saves %u\n", off ? "off" : "on ",
                 (unsigned)(res_edge_presaves - pre0));
    if (off) CHECK(res_edge_presaves == pre0); else CHECK(res_edge_presaves > pre0);
  }
  res_features = RES_F_ALL;
#if MINESPCLONE_SAVE_DEBOUNCE
  dirty_save_debounce_enabled=oldDebounce;
#endif
}

static void shiftTimer() {
  CHECK(newWorld(0));
  for (int i = 0; i < 300; ++i) { g_now += 100; update3DChunkStreaming(4, "stream"); }
  CHECK(shiftWorldRing(+1, 0));
  CHECK(res_metrics.shift_axis == 1);
  g_now += 100; update3DChunkStreaming(1, "stream");
  CHECK(res_metrics.shift_axis == 1);              // one load cannot fill a 5x4 edge
  for (int i = 0; i < 100 && res_metrics.shift_axis; ++i) { g_now += 100; update3DChunkStreaming(4, "stream"); }
  CHECK(res_metrics.shift_axis == 0 && res_metrics.shift_filled == 1);
  CHECK(res_metrics.shift_fill_last_ms >= 200);
  world_chunks_frozen = true;                      // nothing loads: the next edge stays unfilled
  CHECK(shiftWorldRing(0, +1));
  CHECK(shiftWorldRing(0, +1));
  CHECK(res_metrics.shift_unfilled == 1);
  world_chunks_frozen = false;
  std::fprintf(stderr, "[RESPATH] shift timer: filled after %lu ms, unfilled counted %u\n",
               (unsigned long)res_metrics.shift_fill_last_ms, (unsigned)res_metrics.shift_unfilled);
}

// V64as: the window follows the player at every window size. Up to 6 columns the shift lines are the old ones,
// 8 blocks from either edge; a 12-column window shifts as soon as the player is two columns off the centre pair.
static void windowFollow() {
  const int keep = active_cols_xz;
  for (int n = 2; n <= 6; ++n) {
    active_cols_xz = n;
    CHECK(worldShiftLineLo() == 8.0f);
    CHECK(worldShiftLineHi() == (float)(n * CHUNK_W - 8));
  }
  active_cols_xz = keep;
  if (!newWorldCols(104, 12)) { CHECK(false); return; }
  CHECK(active_cols_xz == 12);
  player.noclip = true;
  for (int axis = 0; axis < 2; ++axis) for (int side = 0; side < 2; ++side) {
    float &p = axis ? player.z : player.x;
    const int32_t &off = axis ? stream_offset_z : stream_offset_x;
    // column 10 (or 1): inside the old rule's dead zone, so the old code never shifted here
    p = side ? 10.5f * CHUNK_W : 1.5f * CHUNK_W;
    const long world0 = (long)off + (long)std::floor(p); const int32_t off0 = off;
    for (int i = 0; i < 20; ++i) { PhaseStats st; frame(st, 0.0f, false, false); }
    const int col = (int)std::floor(p) / CHUNK_W;
    std::fprintf(stderr, "[RESPATH] window follow: %c from column %d -> column %d of 12 after %ld shifts\n",
                 axis ? 'z' : 'x', side ? 10 : 1, col, (long)(off - off0) / CHUNK_W);
    CHECK(col >= 4 && col <= 7);                                 // within a chunk and a half of the centre
    CHECK((long)off + (long)std::floor(p) == world0);             // the shifts kept the player's world position
    p = 6.0f * CHUNK_W;
  }
  player.noclip = false;
}

// V64aw: a big window whose view needs more than the pool (the board log: 15 columns, 100 slots, long rays). Walk,
// look around, turn and walk back with Prefetch Pause off and on; on, nothing a full pool just dropped is loaded
// straight back. Counts every load and eviction (the diagnostic ring only remembers 8 evictions).
static void bigWindowPlay() {
  const uint8_t steps0 = cfg.max_ray_steps;
  for (int pass = 0; pass < 2; ++pass) {
    res_features = pass ? RES_F_ALL : (uint8_t)(RES_F_ALL & ~(RES_F_COOLDOWN | RES_F_SWAP));
    if (!newWorldCols(100, 15)) { CHECK(false); return; }
    cfg.max_ray_steps = 120;
    player.freefly = true; player.noclip = true;
    const uint32_t l0 = g_pool_diag.loads, e0 = g_pool_diag.evictions;
    PhaseStats st; st.begin();
    auto run = [&](int n, float fwd, float dyaw) { for (int i = 0; i < n; ++i) { player.yaw += dyaw; frame(st, fwd, true, false); } };
    run(40, 0, 0); run(150, 1, 0); run(60, 0, 0.05f); run(100, 1, 0.01f);
    run(4, 0, 3.14159265f / 4); run(60, 0, 0); run(150, 1, -0.008f); run(80, 0, -0.06f);
    const unsigned avg10 = (unsigned)((st.holes * 10 + st.frames / 2) / st.frames);
    static uint32_t ev_off = 0;
    const uint32_t ev = g_pool_diag.evictions - e0;
    std::fprintf(stderr, "[RESPATH] big window 15 cols 100 slots steps 120, prefetch pause + swap guard %s: loads=%u evictions=%u holes/frame avg=%u.%u\n",
                 pass ? "on " : "off", (unsigned)(g_pool_diag.loads - l0), (unsigned)ev, avg10 / 10, avg10 % 10);
    if (!pass) ev_off = ev; else CHECK(ev < ev_off);
  }
  res_features = RES_F_ALL; cfg.max_ray_steps = steps0;
}


// V64cg: Near Ring. A pool much smaller than the window, the view held one way while walking, then a 180 degree turn:
// how many surface subchunks within 3 columns of the player are missing right after the turn, the screen holes in the
// frames after it, how many of those the rays met within 3 columns, and the turn fill time. Near Ring off, then on.
static int nearMissing(int R) {
  const int pcx = ((int)floorf(player.x)) >> 3, pcz = ((int)floorf(player.z)) >> 3;
  const bool sums = res_sum_key == resSummaryKey();
  int miss = 0;
  for (int cz = pcz - R; cz <= pcz + R; ++cz) for (int cx = pcx - R; cx <= pcx + R; ++cx) {
    if (cx < 0 || cz < 0 || cx >= active_cols_xz || cz >= active_cols_xz) continue;
    const ChunkColumn &col = getRingColumn(cx, cz);
    for (int sy = 0; sy < active_sub_y; ++sy) {
      if (sums) {
        const ResColumnSummary &s = resSummary(cx, cz);
        if (s.top != RES_SUM_NONE && !(sy * CHUNK_W <= (int)s.top && sy * CHUNK_W + CHUNK_W - 1 >= (int)s.low)) continue;
      }
      if (resColumnUnknown(col, sy)) ++miss;
    }
  }
  return miss;
}
static int nearFirstUnknown(int R) {   // subchunks the rays of the last frame first met unloaded, within R columns
  const int pcx = ((int)floorf(player.x)) >> 3, pcz = ((int)floorf(player.z)) >> 3;
  int n = 0;
  for (int cz = pcz - R; cz <= pcz + R; ++cz) for (int cx = pcx - R; cx <= pcx + R; ++cx) {
    if (cx < 0 || cz < 0 || cx >= active_cols_xz || cz >= active_cols_xz) continue;
    for (int sy = 0; sy < active_sub_y; ++sy) if (resFirstUnknownAt(cx, cz, sy)) ++n;
  }
  return n;
}
static void nearRing() {
  const uint8_t steps0 = cfg.max_ray_steps;
  static const struct { uint8_t off; const char *name; } variants[] = {
    {RES_F_NEAR | RES_F_BURIED, "neither    "}, {RES_F_BURIED, "near ring  "}, {RES_F_NEAR, "skip buried"}, {0, "both       "}};
  for (int pool : {120, 220}) {
    int miss[4] = {};
    for (int v = 0; v < 4; ++v) {
      res_features = (uint8_t)(RES_F_ALL & ~variants[v].off);
      if (!newWorldCols(pool, 21)) { CHECK(false); return; }
      applyWorldPreset(4); worldSeed = 1;   // Riverlands, the default: ground deep enough to bury the lowest subchunks
      if (!initNewWorld()) { CHECK(false); return; }
      g_now = 1000000; resReset();
      cfg.max_ray_steps = 120;
      player.freefly = true; player.noclip = true; player.yaw = 0.0f; player.pitch = -0.12f;
      PhaseStats st; st.begin();
      for (int i = 0; i < 150; ++i) { player.yaw = 0.25f * sinf(i * 0.05f); frame(st, 0.0f, true, false); }
      for (int i = 0; i < 120; ++i) frame(st, 1.0f, true, false);
      player.yaw = 0.0f; frame(st, 0.0f, true, false);
      miss[v] = nearMissing(3);
      const uint16_t turns0 = res_metrics.turns;
      const uint32_t e0 = g_pool_diag.evictions;
      st.begin();
      unsigned nearHoles = 0; uint64_t holes10 = 0;
      for (int i = 0; i < 4; ++i) { player.yaw += 3.14159265f / 4; frame(st, 0.0f, true, false); nearHoles += nearFirstUnknown(3); holes10 += res_metrics.last_holes; }
      for (int i = 0; i < 60; ++i) {
        frame(st, 0.0f, true, false);
        if (i < 6) { nearHoles += nearFirstUnknown(3); holes10 += res_metrics.last_holes; }
      }
      CHECK(res_metrics.turns == turns0 + 1);
      std::fprintf(stderr, "[RESPATH] look-around %s pool=%d slots=%d cols=21 ring r=%d: near-missing-at-turn=%d "
                   "near-first-unknown(10 frames)=%u holes(10 frames)=%lu holes/frame avg(64)=%lu turn-fill=%lu ms evictions=%u\n",
                   variants[v].name, pool, active_pool_slots,
                   (res_features & RES_F_NEAR) ? resNearRadius(active_pool_slots, active_cols_xz) : 0, miss[v], nearHoles,
                   (unsigned long)holes10, (unsigned long)(st.holes / st.frames), (unsigned long)res_metrics.turn_fill_last_ms,
                   (unsigned)(g_pool_diag.evictions - e0));
    }
    CHECK(miss[3] < miss[0]);
  }
  res_features = RES_F_ALL; cfg.max_ray_steps = steps0;
}

int main() {
  std::fprintf(stderr, "[RESPATH] metrics RAM: %u B (ResidencyMetrics %u B + touched bitmap %u B for %d slots)\n",
               (unsigned)(sizeof(res_metrics) + sizeof(res_touched)), (unsigned)sizeof(res_metrics),
               (unsigned)sizeof(res_touched), MAX_POOL_SLOTS);
  holeCountsPerRenderer();
  unknownFog();
  predictedEmpty();
  loadOrder();
  evictOrder();
  shiftTimer();
  for (int pool : {104, 28, 20}) runPath(pool);
  // V64d (R3): the same path with Load order Nearest (the V63 order), for comparison on every run.
  stream_order_view = 0;
  for (int pool : {28, 20}) runPath(pool);
  stream_order_view = 1;
  // V64i: the 20-slot path with one Chunk Loading switch off at a time, then all off (V64bv: six with Swap Guard).
  for (uint8_t f : {RES_F_DEMAND, RES_F_PREDICT, RES_F_EVICT_VIEW, RES_F_PRESAVE, RES_F_COOLDOWN, RES_F_SWAP, RES_F_NEAR, RES_F_BURIED, RES_F_ALL}) {
    res_features = (uint8_t)(RES_F_ALL & ~f);
    runPath(20);
  }
  res_features = RES_F_ALL;
  featureSwitches();   // last: its edits are saved, so earlier runs keep their baselines
  windowFollow();
  bigWindowPlay();
  nearRing();
  std::fprintf(stderr, "[RESPATH] %s (%d failed checks)\n", g_fail ? "FAIL" : "PASS", g_fail);
  return g_fail ? 1 : 0;
}
