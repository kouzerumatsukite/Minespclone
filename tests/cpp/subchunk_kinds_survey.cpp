// Experiment 5 survey (docs/ENGINE_EXPERIMENTS_DRAFT.md, "Measure eligibility before changing the allocator", steps 1
// and 2): how many subchunks could use a binary record (1 unit) or a 0-unit uniform state instead of a packed record.
// Measures only; nothing here changes the engine.
//
//  Part 1, generated: for every preset (newest generator version it exists in) and five seeds, generates 16 x 16
//    columns x 4 subchunks and counts the distinct block ids in each subchunk, air included:
//      air      known air (0 units today)
//      uniform  one non-air id, no air (stone deep down, water)
//      air+1    air and one other id
//      two      two non-air ids, no air (bedrock + stone at the bottom)
//      3 kinds, 4 kinds   packed today
//      5+ kinds           extended today
//    then the pool units the same subchunks would take under each design (see units() and kDesign):
//      today          packed 2 units, extended 3
//      +binary        one unit for at most two ids, air counted (the PR 105 binary record)
//      +uniform       a 0-unit state for one non-air id with no air; both = binary and uniform
//      floor          the full bedrock layer at y = 0 is implicit (the player can't mine bedrock and the generator
//                     puts it only there), so it doesn't count as an id
//      vis-local      only ids the renderer can see count; a buried voxel keeps its occupancy and takes any visible
//                     id. Buried means all six neighbours are opaque voxels of the same subchunk, so the record
//                     depends on that subchunk alone and only its own edits can expose a voxel
//      vis-world      the same, but neighbours in other subchunks count too (unloaded ones as see-through), so a
//                     neighbour's load, eviction or edit can expose a voxel and force a rebuild from the source
//  Part 2, resident: the V64 R0 path (settle, walk +X, 180 degree turn, walk back, dig down) for every preset, then a
//    small build of four block kinds next to the shaft, on the real engine. After each frame (80 ms of host clock)
//    every resident subchunk is classified from its pool slot, once among all residents and once more if the
//    renderer read its slot that frame (visible). Counting per frame weights each subchunk by the time it was
//    resident, so a cell that is loaded and evicted many times counts only for the frames it was in RAM. Also counts
//    promotions: a slot, still at the same place, showing an id its visible record (vis-local / vis-world) lacked.
//
//   g++ -std=gnu++17 -O2 tests/cpp/subchunk_kinds_survey.cpp -o subchunk_kinds_survey -lm
// Run from a scratch directory (part 2 creates and wipes ./saves). Engine chatter goes to stdout; results to stderr.
// `./subchunk_kinds_survey gen` runs part 1 only; `policy` runs part 3 and boundary checks.
// The policy run also uses ./saves. `policy-check` runs the in-memory boundary checks only.
//  Part 3, policy: the owner's near / far rule on the same path (see policySurvey()): chunks load full, far ones
//    demote to a binary record once their neighbours are confirmed, near ones promote back to full. Prints units,
//    peak units with the conversion in flight, and loads, demotions and promotions per second by cause.
#define MINESPCLONE_TEST_HOOKS 1
#include "../../desktop/native_platform.h"
#include "../../firmware/minespclone/src/core/engine.h"
#include <filesystem>
#include <cstring>
#include <cmath>
#include <map>
#include <algorithm>
#include <string>
#include <cassert>
#include <vector>

enum Cls { C_AIR, C_UNI, C_AIR1, C_TWO, C_K3, C_K4, C_K5, C_N };
static const char *kClsName[C_N] = { "air", "uniform", "air+1", "two", "3 kinds", "4 kinds", "5+ kinds" };

// Units for one subchunk of class c. Design 0 today (packed 2, extended 3), 1 + binary record (1 unit for at most
// two ids, air counted), 2 + 0-unit uniform state, 3 both. Known air is 0 in every design.
static int units(int design, int c) {
  switch (c) {
    case C_AIR: return 0;
    case C_UNI: return (design & 2) ? 0 : (design & 1) ? 1 : 2;
    case C_AIR1: case C_TWO: return (design & 1) ? 1 : 2;
    case C_K3: case C_K4: return 2;
    default: return 3;
  }
}
// vis-local: hidden by the subchunk's own voxels only; vis-world: by the loaded world around it as well.
static const char *kDesign[10] = { "today", "+binary", "+uniform", "both", "floor", "floor+binary",
                                   "vis-local+binary", "vis-local+both", "vis-world+binary", "vis-world+both" };
static const int kVariant[10] = { 0, 1, 2, 3, 0, 1, 1, 3, 1, 3 };   // the units() design each one uses
static const int ND = 10;

struct Tally {
  double n[C_N] = {};
  double nf[C_N] = {};   // the same subchunks with an implicit bedrock floor: a full bedrock layer y = 0 not counted
  double nv[C_N] = {};   // visible ids only: hidden solid voxels (no air or glass face) take any visible id
  double nl[C_N] = {};   // the same, but every face on the subchunk's border counts as open (local rule)
  double uniKind[BLOCK_COUNT] = {};
  void add(int c, int uniformId, double w, int cf = -1, int cv = -1, int cl = -1) {
    n[c] += w; nf[cf < 0 ? c : cf] += w; nv[cv < 0 ? c : cv] += w; nl[cl < 0 ? c : cl] += w;
    if (c == C_UNI) uniKind[uniformId] += w;
  }
  double data() const { double s = 0; for (int c = 1; c < C_N; ++c) s += n[c]; return s; }
  double all() const { return n[C_AIR] + data(); }
  // Designs 4, 5: today and + binary with the implicit bedrock floor. 6, 7, 8: today, + binary and both on the
  // visible ids. Data subchunks are counted by their exact ids in every design.
  double units(int d) const {
    double s = 0;
    for (int c = 1; c < C_N; ++c) {
      const double *v = d < 4 ? n : d < 6 ? nf : d < 8 ? nl : nv;
      s += v[c] * ::units(kVariant[d], c);
    }
    return s;
  }
  void merge(const Tally &o) { for (int c = 0; c < C_N; ++c) { n[c] += o.n[c]; nf[c] += o.nf[c]; nv[c] += o.nv[c]; nl[c] += o.nl[c]; } for (int k = 0; k < BLOCK_COUNT; ++k) uniKind[k] += o.uniKind[k]; }
};

static int classifyIds(uint16_t mask, int &uniformId) {
  const bool air = mask & 1U;
  const uint16_t solid = mask & ~1U;
  const int ns = __builtin_popcount(solid), k = ns + (air ? 1 : 0);
  uniformId = 0;
  if (ns == 0) return C_AIR;
  if (k == 1) { uniformId = __builtin_ctz(solid); return C_UNI; }
  if (k == 2) return air ? C_AIR1 : C_TWO;
  if (k == 3) return C_K3;
  if (k == 4) return C_K4;
  return C_K5;
}

// Class with an implicit bedrock floor: for a bottom subchunk whose layer y = 0 is all bedrock, the ids of y = 1..7.
// (The player can't mine bedrock and the generator puts it only at y = 0.) A floor with only air above counts as air.
template<class Get> static int floorClass(int sy, int cls, uint16_t mask, Get get) {
  if (sy != 0 || !(mask & (1U << BLOCK_BEDROCK))) return cls;
  for (int z = 0; z < 8; ++z) for (int x = 0; x < 8; ++x) if (get(x, 0, z) != BLOCK_BEDROCK) return cls;
  uint16_t m = 0;
  for (int y = 1; y < 8; ++y) for (int z = 0; z < 8; ++z) for (int x = 0; x < 8; ++x) m |= (uint16_t)(1U << get(x, y, z));
  int u; return classifyIds(m, u);
}

// Ids the renderer can see: air if present, plus every solid voxel with a face on air or glass (the see-through
// blocks; water and leaves stop rays). A buried voxel only needs to stay occupied, so it may take any visible id.
// at(x, y, z) reads -1..8 around the subchunk; unknown neighbours read as air (exposed), below the world as solid.
// Returns the id mask; a subchunk with solids but none exposed gets its most common id (a buried subchunk).
template<class At> static uint16_t visibleMask(At at) {
  uint16_t mask = 0; unsigned hist[BLOCK_COUNT] = {}; bool exposedSolid = false;
  for (int y = 0; y < 8; ++y) for (int z = 0; z < 8; ++z) for (int x = 0; x < 8; ++x) {
    const uint8_t b = at(x, y, z);
    if (b == BLOCK_AIR) { mask |= 1U; continue; }
    ++hist[b];
    static const int d[6][3] = { {1,0,0}, {-1,0,0}, {0,1,0}, {0,-1,0}, {0,0,1}, {0,0,-1} };
    for (auto &o : d) {
      const uint8_t n = at(x + o[0], y + o[1], z + o[2]);
      if (n == BLOCK_AIR || n == BLOCK_GLASS) { mask |= (uint16_t)(1U << b); exposedSolid = true; break; }
    }
  }
  if (!exposedSolid) {
    int best = 0; for (int k = 1; k < BLOCK_COUNT; ++k) if (hist[k] > hist[best]) best = k;
    if (best) mask |= (uint16_t)(1U << best);
  }
  return mask;
}

// Most common id sets among 5+ kind subchunks, to say what makes a subchunk extended.
static std::map<uint16_t, double> g_extSets;
static std::string setName(uint16_t m) {
  static const char *nm[BLOCK_COUNT] = { "air", "bedrock", "stone", "dirt", "grass", "sand", "water", "wood", "leaves",
                                         "cobble", "planks", "lava", "snow", "ice", "glass", "cactus" };
  std::string s;
  for (int k = 0; k < BLOCK_COUNT; ++k) if (m & (1U << k)) { if (!s.empty()) s += ","; s += nm[k]; }
  return s;
}

static void printRow(const char *name, const Tally &t) {
  const double all = t.all(), data = t.data();
  std::fprintf(stderr, "[KINDS] %-12s n=%7.0f", name, all);
  for (int c = 0; c < C_N; ++c) std::fprintf(stderr, " %s=%4.1f%%", kClsName[c], all ? 100.0 * t.n[c] / all : 0.0);
  // Of the data subchunks: binary-eligible (uniform + air+1 + two) and the packed / extended split today.
  const double bin = t.n[C_UNI] + t.n[C_AIR1] + t.n[C_TWO], ext = t.n[C_K5];
  std::fprintf(stderr, " | of data: <=2 ids %4.1f%% uniform %4.1f%% extended %4.1f%%", data ? 100 * bin / data : 0.0,
               data ? 100 * t.n[C_UNI] / data : 0.0, data ? 100 * ext / data : 0.0);
  std::fprintf(stderr, " | units/100 data");
  for (int d = 0; d < ND; ++d) std::fprintf(stderr, " %s=%.0f", kDesign[d], data ? 100 * t.units(d) / data : 0.0);
  std::fprintf(stderr, "\n");
}

// ---- part 1: generated subchunks ------------------------------------------------------------------------------
static void genSurvey() {
  const uint32_t seeds[] = { 1u, 7u, 42u, 0x1234ABCDu, 0xDEADBEEFu };
  const int SIDE = 16, NS = 4;
  setDefaultConfig();
  std::fprintf(stderr, "[KINDS] part 1: generated, %d x %d columns (the inner %d x %d counted) x %d subchunks x %d seeds per preset\n", SIDE, SIDE, SIDE - 2, SIDE - 2, NS,
               (int)(sizeof(seeds) / sizeof(seeds[0])));
  Tally total, layer[4];
  for (unsigned preset = 0; preset < PRESET_COUNT; ++preset) {
    unsigned ver = CURRENT_GENERATOR; while (ver > 0 && !validPresetVersion(preset, ver)) --ver;
    Tally t;
    for (uint32_t seed : seeds) {
      applyWorldPreset((uint8_t)preset); generatorVersion = (uint8_t)ver; worldSeed = seed;
      cfg.world_h = 32; active_world_h = 32; active_sub_y = NS;
      const int base = -64 + (int)(seed % 97) * 8;
      static uint8_t area[SIDE * 8][NS * 8][SIDE * 8];
      for (int cz = 0; cz < SIDE; ++cz) for (int cx = 0; cx < SIDE; ++cx) for (int sy = 0; sy < NS; ++sy) {
        RawSubChunk sc = {};
        generateSubchunk(base + cx * 8, base + cz * 8, sy, active_world_h,
          [&](int x, int y, int z, uint8_t b) { subchunkSetVoxelRaw(&sc, x, y & 7, z, b); return true; },
          [&](int x, int y, int z) { return subchunkGetVoxel(&sc, x, y & 7, z); });
        for (int y = 0; y < 8; ++y) for (int z = 0; z < 8; ++z) for (int x = 0; x < 8; ++x)
          area[cx * 8 + x][sy * 8 + y][cz * 8 + z] = subchunkGetVoxel(&sc, x, y, z);
      }
      // Interior columns only, so every neighbour a visibility test reads was generated.
      for (int cz = 1; cz < SIDE - 1; ++cz) for (int cx = 1; cx < SIDE - 1; ++cx) for (int sy = 0; sy < NS; ++sy) {
        auto get = [&](int x, int y, int z) -> uint8_t { return area[cx * 8 + x][sy * 8 + y][cz * 8 + z]; };
        auto at = [&](int x, int y, int z) -> uint8_t {
          const int wy = sy * 8 + y;
          if (wy < 0) return BLOCK_STONE;
          if (wy >= NS * 8) return BLOCK_AIR;
          return area[cx * 8 + x][wy][cz * 8 + z];
        };
        uint16_t mask = 0;
        for (int y = 0; y < 8; ++y) for (int z = 0; z < 8; ++z) for (int x = 0; x < 8; ++x) mask |= (uint16_t)(1U << get(x, y, z));
        int u; const int c = classifyIds(mask, u);
        const int cf = floorClass(sy, c, mask, get);
        auto local = [&](int x, int y, int z) -> uint8_t {
          if (sy == 0 && y < 0) return BLOCK_STONE;
          if ((unsigned)x > 7 || (unsigned)y > 7 || (unsigned)z > 7) return BLOCK_AIR;
          return get(x, y, z);
        };
        int uv; const int cv = c == C_AIR ? C_AIR : classifyIds(visibleMask(at), uv);
        const int cl = c == C_AIR ? C_AIR : classifyIds(visibleMask(local), uv);
        t.add(c, u, 1.0, cf, cv, cl); layer[sy].add(c, u, 1.0, cf, cv, cl);
        if (c == C_K5) g_extSets[mask] += 1.0;
      }
    }
    char name[32]; std::snprintf(name, sizeof name, "%s v%u", terrainName(preset), ver);
    printRow(name, t);
    total.merge(t);
  }
  printRow("all presets", total);
  for (int sy = 0; sy < 4; ++sy) { char n[16]; std::snprintf(n, sizeof n, "layer sy=%d", sy); printRow(n, layer[sy]); }
  std::fprintf(stderr, "[KINDS] uniform by id (all presets):");
  for (int k = 1; k < BLOCK_COUNT; ++k) if (total.uniKind[k] > 0) std::fprintf(stderr, " %s=%.0f", setName((uint16_t)(1U << k)).c_str(), total.uniKind[k]);
  std::fprintf(stderr, "\n[KINDS] most common id sets of 5+ kind (extended) subchunks, all presets:\n");
  std::multimap<double, uint16_t, std::greater<double>> top;
  double ext = 0; for (auto &e : g_extSets) { top.emplace(e.second, e.first); ext += e.second; }
  int shown = 0;
  for (auto &e : top) { if (shown++ == 8) break; std::fprintf(stderr, "[KINDS]   %5.1f%%  %s\n", 100 * e.first / ext, setName(e.second).c_str()); }
}

// ---- part 2: residents on the R0 path ------------------------------------------------------------------------
struct SurveyEdit { int x, y, z; uint8_t before, after; };
static std::vector<SurveyEdit> g_policyEdits;
static void (*g_policySample)() = nullptr;   // part 3 samples instead of part 2 when set
static uint32_t g_now = 1000000;
static uint32_t nowHook() { return g_now; }
static const uint32_t FRAME_MS = 80;

static bool newWorld(int preset, uint32_t seed, int poolSlots, int cols) {
  g_test_now_hook = nullptr;
  std::filesystem::remove_all("saves"); std::filesystem::create_directories("saves");
  regionstore::invalidateCache();
  setDefaultConfig(); cfg.max_pool_slots = (uint8_t)(poolSlots > 255 ? 255 : poolSlots);
  cfg.cols_xz = (uint8_t)cols;
  applyWorldPreset((uint8_t)preset); cfg.play_mode = 1;
  worldSeed = seed;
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

struct Scene { Tally all, vis; double frames = 0, peakUnits[10] = {}, promotions = 0, unitPromotions = 0, wPromotions = 0, wUnitPromotions = 0; };
struct SlotSeen { uint32_t where = 0; uint16_t mask = 0, wmask = 0; uint8_t cls = 0, wcls = 0; };
static SlotSeen g_slotSeen[MAX_POOL_SLOTS];

static void sample(Scene &s) {
  double u[10] = {};
  for (int cz = 0; cz < active_cols_xz; ++cz) for (int cx = 0; cx < active_cols_xz; ++cx) {
    const ChunkColumn &col = getRingColumn(cx, cz);
    for (int sy = 0; sy < active_sub_y; ++sy) {
      const SubChunkResidency r = chunkSubChunkResidency(col, sy);
      if (r == SUBCHUNK_RESIDENT_EMPTY) { s.all.add(C_AIR, 0, 1.0); continue; }
      if (r != SUBCHUNK_RESIDENT_DATA) continue;
      if (!((col.nonempty_mask >> sy) & 1U)) { s.all.add(C_AIR, 0, 1.0); continue; }
      const PoolSlot slot = col.slot_idx[sy];
      const SubChunk *sc = &subchunk_pool[slot];
      uint16_t mask = 0;
      for (int y = 0; y < 8; ++y) for (int z = 0; z < 8; ++z) for (int x = 0; x < 8; ++x) mask |= (uint16_t)(1U << subchunkGetVoxel(sc, x, y, z));
      int id; const int c = classifyIds(mask, id);
      const int cf = floorClass(sy, c, mask, [&](int x, int y, int z) { return subchunkGetVoxel(sc, x, y, z); });
      const uint16_t vm = visibleMask([&](int x, int y, int z) -> uint8_t {
        const int wy = sy * 8 + y;
        if (wy < 0) return BLOCK_STONE;
        return worldGetVoxel(cx * 8 + x, wy, cz * 8 + z);   // air outside the window and in unloaded subchunks
      });
      int iv; const int cv = classifyIds(vm, iv);
      const uint16_t lm = visibleMask([&](int x, int y, int z) -> uint8_t {
        if (sy == 0 && y < 0) return BLOCK_STONE;
        if ((unsigned)x > 7 || (unsigned)y > 7 || (unsigned)z > 7) return BLOCK_AIR;
        return subchunkGetVoxel(sc, x, y, z);
      });
      const int cl = classifyIds(lm, iv);
      // A promotion (local rule): the same slot, still at the same place, shows an id its record didn't hold.
      // Only edits to the subchunk itself can do that, since the local rule ignores the neighbours.
      SlotSeen &ss = g_slotSeen[slot];
      const uint32_t where = (uint32_t)(cx + 1) | ((uint32_t)(cz + 1) << 10) | ((uint32_t)sy << 20) | (1U << 31);
      if (ss.where == where && (lm & ~ss.mask)) { s.promotions += 1; if (units(1, cl) > units(1, ss.cls)) s.unitPromotions += 1; }
      // The same for the world rule: a neighbour's load, eviction or edit can show a buried voxel too.
      if (ss.where == where && (vm & ~ss.wmask)) { s.wPromotions += 1; if (units(1, cv) > units(1, ss.wcls)) s.wUnitPromotions += 1; }
      if (ss.where != where) { ss.where = where; ss.mask = lm; ss.cls = (uint8_t)cl; ss.wmask = vm; ss.wcls = (uint8_t)cv; }
      else {
        int t; ss.mask |= lm; ss.cls = (uint8_t)classifyIds(ss.mask, t);
        ss.wmask |= vm; ss.wcls = (uint8_t)classifyIds(ss.wmask, t);
      }
      s.all.add(c, id, 1.0, cf, cv, cl);
      if ((res_touched[slot >> 3] >> (slot & 7)) & 1U) s.vis.add(c, id, 1.0, cf, cv, cl);
      for (int d = 0; d < ND; ++d) u[d] += units(kVariant[d], d < 4 ? c : d < 6 ? cf : d < 8 ? cl : cv);
    }
  }
  s.frames += 1;
  for (int d = 0; d < ND; ++d) if (u[d] > s.peakUnits[d]) s.peakUnits[d] = u[d];
}
static void frame(Scene &s, float fwd, bool walkOnGround) {
  g_now += FRAME_MS;
  if (walkOnGround) player.y = (float)groundY();
  engineStepPhysics(FRAME_MS / 1000.0f, g_now, fwd, 0.0f, false, false, false, false);
  if (walkOnGround) player.y = (float)groundY();
  engineRenderViewport();
  if (g_policySample) g_policySample(); else sample(s);
}

static void surveySetVoxel(int x, int y, int z, uint8_t id) {
  const uint8_t before = g_policySample ? worldGetVoxel(x, y, z) : id;
  if (worldSetVoxel(x, y, z, id, false) && g_policySample && before != id)
    g_policyEdits.push_back({stream_offset_x + x, y, stream_offset_z + z, before, id});
}

static bool runPath(int preset, uint32_t seed, int poolSlots, int cols, Scene &s) {
  if (!newWorld(preset, seed, poolSlots, cols)) return false;
  for (auto &e : g_slotSeen) e = SlotSeen{};
  player.freefly = true; player.noclip = true;
  for (int i = 0; i < 40; ++i) frame(s, 0.0f, true);                                   // settle
  for (int i = 0; i < 100; ++i) frame(s, 1.0f, true);                                  // walk +X
  for (int i = 0; i < 4; ++i) { player.yaw += 3.14159265f / 4; frame(s, 0.0f, true); } // turn
  for (int i = 0; i < 60; ++i) frame(s, 0.0f, true);
  for (int i = 0; i < 50; ++i) frame(s, 1.0f, true);                                   // walk back
  // Dig a 1x1 shaft down, as R0 does, then build a small wall of four kinds next to it.
  player.freefly = false; player.noclip = false; player.pitch = -1.25f;
  const int sx = (int)floorf(player.x), sz = (int)floorf(player.z), top = groundY();
  for (int i = 0; i < 160; ++i) {
    if ((i & 3) == 0 && player.on_ground) {
      const int bx = (int)floorf(player.x), by = (int)floorf(player.y + 0.01f) - 1, bz = (int)floorf(player.z);
      if (by >= 2) surveySetVoxel(bx, by, bz, BLOCK_AIR);
    }
    frame(s, 0.0f, false);
  }
  static const uint8_t kinds[4] = { BLOCK_PLANKS, BLOCK_COBBLESTONE, BLOCK_GLASS, BLOCK_WOOD };
  for (int i = 0; i < 12; ++i) {
    surveySetVoxel(sx + 2, top + (i / 4), sz - 1 + (i % 4), kinds[i & 3]);
    frame(s, 0.0f, false);
  }
  return true;
}

static void printScene(const char *tag, const Scene &s, int poolSlots) {
  printRow(tag, s.all);
  char v[48]; std::snprintf(v, sizeof v, "%s visible", tag);
  printRow(v, s.vis);
  // Residents that fit the same unit budget: today's peak units (pool slots x 2, minus the 8-unit edit reserve when
  // the pool was full) divided by the mean units per data resident of each design.
  const double data = s.all.data();
  std::fprintf(stderr, "[KINDS] %-12s pool=%d slots (%d units) peak units", tag, poolSlots, poolSlots * 2);
  for (int d = 0; d < ND; ++d) std::fprintf(stderr, " %s=%.0f", kDesign[d], s.peakUnits[d]);
  std::fprintf(stderr, " | data residents per 100 units");
  for (int d = 0; d < ND; ++d) std::fprintf(stderr, " %s=%.1f", kDesign[d], s.all.units(d) ? 100 * data / s.all.units(d) : 0.0);
  std::fprintf(stderr, " | promotions over %.0f frames: vis-local %.0f (needing more units with binary %.0f), "
               "vis-world %.0f (%.0f)\n", s.frames, s.promotions, s.unitPromotions, s.wPromotions, s.wUnitPromotions);
}

static void residentSurvey(int poolSlots, int cols, const char *label) {
  std::fprintf(stderr, "[KINDS] part 2: R0 path + build, %dx%d window, %d slots (%s), seeds 1 and 42, time-weighted (80 ms frames)\n",
               cols, cols, poolSlots, label);
  Scene total;
  for (unsigned preset = 0; preset < PRESET_COUNT; ++preset) {
    Scene s;
    bool ok = true;
    for (uint32_t seed : { 1u, 42u }) ok = runPath((int)preset, seed, poolSlots, cols, s) && ok;
    if (!ok) { std::fprintf(stderr, "[KINDS] %s: new world failed\n", terrainName(preset)); continue; }
    char name[32]; std::snprintf(name, sizeof name, "%s", terrainName(preset));
    printScene(name, s, poolSlots);
    total.all.merge(s.all); total.vis.merge(s.vis);
    total.promotions += s.promotions; total.unitPromotions += s.unitPromotions; total.frames += s.frames;
    total.wPromotions += s.wPromotions; total.wUnitPromotions += s.wUnitPromotions;
    for (int d = 0; d < ND; ++d) if (s.peakUnits[d] > total.peakUnits[d]) total.peakUnits[d] = s.peakUnits[d];
  }
  printScene("all presets", total, poolSlots);
}


// ---- part 3: the owner's near / far policy -------------------------------------------------------------------
// Every chunk loads full (packed / extended). A far chunk (more than R columns from the player's column, by the
// larger of the X and Z distances) whose six neighbours are all resident, and whose visible ids judged against those
// neighbours are at most two, is demoted to a binary record (1 unit, an in-RAM conversion). It is promoted back to
// full (a rebuild from the generator or the save) when it comes within R columns, when a visible id it lacks shows up
// (an edit, or a neighbour that loads and opens a face), or, with Unknown chunks Air (the default), when a neighbour
// unloads and its face becomes visible through the hole. With Unknown chunks Fog rays stop at an unloaded neighbour,
// so an unload exposes nothing. Compared with the terrain-height idea: visibility judged against the generated
// world (edits only in the chunk itself), binary everywhere, no near ring; and the owner's policy with that
// terrain-height judgment in place of the resident-neighbour check (height, near R).
// Direction bits follow d6: +X, -X, +Y, -Y, +Z, -Z.
static const int kPolicyDirs[6][3] = { {1,0,0}, {-1,0,0}, {0,1,0}, {0,-1,0}, {0,0,1}, {0,0,-1} };
static unsigned outsideFaces(int x, int z, int n) {
  return (x == n - 1 ? 1U : 0U) | (x == 0 ? 2U : 0U) |
         (z == n - 1 ? 16U : 0U) | (z == 0 ? 32U : 0U);
}
// Each material records the directions through which it is exposed. Closing a face
// removes only that direction, so corners and diagonal shifts are counted once.
static uint16_t policyMask(const unsigned *dirs, bool air, int best, unsigned closed) {
  uint16_t mask = air ? 1U : 0U;
  bool exposed = false;
  for (int b = 1; b < BLOCK_COUNT; ++b) if (dirs[b] & ~closed) {
    mask |= (uint16_t)(1U << b); exposed = true;
  }
  if (!exposed && best) mask |= (uint16_t)(1U << best);
  return mask;
}
static bool binaryEligible(uint16_t mask) {
  int id; const int c = classifyIds(mask, id);
  return c == C_UNI || c == C_AIR1 || c == C_TWO;
}
struct PolicyVisibility {
  unsigned open[BLOCK_COUNT] = {}, fog[BLOCK_COUNT] = {};
  bool air = false; int best = 0;
  uint16_t mask(bool airMode, unsigned closed) const {
    return policyMask(airMode ? open : fog, air, best, closed);
  }
};
template <typename GetVoxel>
static PolicyVisibility policyVisibility(GetVoxel at) {
  PolicyVisibility v; unsigned hist[BLOCK_COUNT] = {};
  for (int y = 0; y < 8; ++y) for (int z = 0; z < 8; ++z) for (int x = 0; x < 8; ++x) {
    const int b = at(x, y, z);
    if (b == BLOCK_AIR) { v.air = true; continue; }
    ++hist[b];
    for (int d = 0; d < 6; ++d) {
      const int *e = kPolicyDirs[d];
      const int n = at(x + e[0], y + e[1], z + e[2]);
      // Only horizontal subchunk boundary faces can be closed.
      const bool side = (d == 0 && x == 7) || (d == 1 && x == 0) ||
                        (d == 4 && z == 7) || (d == 5 && z == 0);
      const unsigned face = side ? (1U << d) : 64U;
      if (n == BLOCK_AIR || n == BLOCK_GLASS) {
        v.open[b] |= face; v.fog[b] |= face;
      } else if (n == 255) v.open[b] |= face;
    }
  }
  for (int b = 1; b < BLOCK_COUNT; ++b) if (hist[b] > hist[v.best]) v.best = b;
  return v;
}
static void policyBoundaryChecks() {
  assert(outsideFaces(8, 8, 9) == (1U | 16U));
  assert(outsideFaces(7, 7, 9) == 0); // +X/+Z shift retains the corner
  assert(outsideFaces(0, 0, 9) == (2U | 32U)); // reversal
  assert(outsideFaces(1, 1, 9) == 0);
  assert(((63U & ~(1U | 16U)) | (1U | 16U)) == 63U);
  assert(((63U & ~2U) | 1U) != 63U); // unknown interior neighbour stays unknown
  auto scene = [](int outside, bool corner) {
    return policyVisibility([&](int x, int y, int z) -> int {
      if (x < 0 || x > 7 || y < 0 || y > 7 || z < 0 || z > 7) return outside;
      if (x == 0 && y == 0 && z == 0) return BLOCK_AIR;
      if (x == 7 && y == 3 && z == (corner ? 7 : 3)) return BLOCK_WOOD;
      return BLOCK_STONE;
    });
  };
  const auto unknown = scene(255, false);
  const auto savedEdit = scene(BLOCK_AIR, false); // saved removal in the incoming neighbour
  for (bool air : {false, true}) {
    const uint16_t old = unknown.mask(air, 1U);
    assert(binaryEligible(old));
    assert(!(old & (1U << BLOCK_WOOD)));
    const uint16_t now = savedEdit.mask(air, 0);
    assert((now & (1U << BLOCK_WOOD)) && !binaryEligible(now));
    assert(!(savedEdit.mask(air, 1U) & ~old)); // reclosed former edge
  }
  assert(unknown.mask(true, 0) & (1U << BLOCK_WOOD));
  assert(!(unknown.mask(false, 0) & (1U << BLOCK_WOOD)));
  const auto interiorUnknown = policyVisibility([](int x, int y, int z) -> int {
    if (x == -1 && y == 3 && z == 3) return 255;
    if (x < 0 || x > 7 || y < 0 || y > 7 || z < 0 || z > 7) return BLOCK_STONE;
    return x == 0 && y == 3 && z == 3 ? BLOCK_WOOD : BLOCK_STONE;
  });
  assert(interiorUnknown.mask(true, 1U) & (1U << BLOCK_WOOD));
  assert(!(interiorUnknown.mask(false, 1U) & (1U << BLOCK_WOOD)));
  const auto corner = scene(BLOCK_AIR, true);
  assert(!(corner.mask(true, 1U | 16U) & (1U << BLOCK_WOOD)));
  assert(corner.mask(true, 1U) & (1U << BLOCK_WOOD));
}
// Exercise an actual saved neighbour record, including the third visible ID.
// Like the path survey, this check requires an isolated working directory.
static void policySavedEditCheck() {
  const bool ready = newWorld(0, 1, 76, 9);
  assert(ready);
  RawSubChunk neighbour = {}, loaded = {};
  for (int y = 0; y < 8; ++y) for (int z = 0; z < 8; ++z) for (int x = 0; x < 8; ++x)
    subchunkSetVoxelRaw(&neighbour, x, y, z, BLOCK_STONE);
  subchunkSetVoxelRaw(&neighbour, 0, 3, 3, BLOCK_AIR);
  char path[64]; regionstore::path(path, sizeof path, cfg.world_slot, 1, 0);
  const bool saved = regionstore::append(path, regionstore::key(1, 0, 0), neighbour.voxels);
  assert(saved);
  const int status = regionstore::scan(path, regionstore::key(1, 0, 0), loaded.voxels);
  assert(status == 1);
  auto at = [&](int x, int y, int z) -> int {
    if (x == 8 && (unsigned)y < 8 && (unsigned)z < 8) return subchunkGetVoxel(&loaded, 0, y, z);
    if ((unsigned)x >= 8 || (unsigned)y >= 8 || (unsigned)z >= 8) return BLOCK_STONE;
    if (x == 0 && y == 0 && z == 0) return BLOCK_AIR;
    if (x == 7 && y == 3 && z == 3) return BLOCK_WOOD;
    return BLOCK_STONE;
  };
  const auto vis = policyVisibility(at);
  for (bool air : {false, true}) {
    const uint16_t before = vis.mask(air, 1U), after = vis.mask(air, 0);
    assert(binaryEligible(before) && !(before & (1U << BLOCK_WOOD)));
    assert((after & (1U << BLOCK_WOOD)) && !binaryEligible(after));
  }
}
struct PolicyState {
  uint32_t lastFrame = 0; bool bin = false; uint16_t rec = 0;
  uint64_t hash = 0; unsigned faces = 0; uint32_t opened[6] = {};
};
static void updatePolicyFaces(PolicyState &s, unsigned boundary, uint32_t shift) {
  for (int d : {0, 1, 4, 5}) if (s.faces & (1U << d)) {
    if (boundary & (1U << d)) s.opened[d] = 0;
    else if (!s.opened[d]) s.opened[d] = shift;
  }
}
static void policyShiftChecks() {
  PolicyState s; s.faces = 1U | 16U;
  updatePolicyFaces(s, 1U | 16U, 1);
  assert(!s.opened[0] && !s.opened[4]);
  updatePolicyFaces(s, 0, 2); // both faces open on a diagonal shift
  assert(s.opened[0] == 2 && s.opened[4] == 2);
  updatePolicyFaces(s, 1U | 16U, 3); // reversal closes both faces
  assert(!s.opened[0] && !s.opened[4]);
  updatePolicyFaces(s, 16U, 4);
  assert(s.opened[0] == 4 && !s.opened[4]);
}
struct Policy {
  int radius; bool airMode; const char *name; bool height = false; bool closeEdges = false;
  std::map<uint64_t, PolicyState> st;
  double unitSum = 0, dataSum = 0, peak = 0, loads = 0, demotions = 0, promoNear = 0, promoUnload = 0, promoExpose = 0;
  double binResident = 0, promoEdit = 0, edgeRebuilds = 0, edgeImmediate = 0, edgeMoreUnits = 0, edgeRedemotions = 0;
  double newlyEligible = 0, distinctEligible = 0;
  std::map<uint64_t, bool> eligibleSeen;
  std::map<uint32_t, unsigned> shiftBursts;
};
struct GenVis { uint64_t hash = 0; uint16_t mask = 0; };
static const int NPOL = 10;
static Policy g_pol[NPOL] = { {1, true, "near 1, Air"}, {2, true, "near 2, Air"}, {1, false, "near 1, Fog"}, {2, false, "near 2, Fog"},
                              {1, true, "height, near 1", true}, {2, true, "height, near 2", true},
                              {1, true, "edge 1, Air", false, true}, {2, true, "edge 2, Air", false, true},
                              {1, false, "edge 1, Fog", false, true}, {2, false, "edge 2, Fog", false, true} };
static std::map<uint64_t, GenVis> g_genVis;
static std::map<uint64_t, RawSubChunk> g_genCache;
static double g_genUnits = 0, g_genPromotions = 0, g_exactUnits = 0, g_binUnits = 0, g_frames3 = 0, g_dataSum3 = 0;
static uint32_t g_frameNo = 0, g_shiftNo = 0, g_shifts = 0, g_diagonal = 0;
static int g_prevOx = 0, g_prevOz = 0;
static bool g_haveOrigin = false;

static uint64_t chunkKey(int wcx, int sy, int wcz) {
  return ((uint64_t)(uint32_t)(wcx + 0x100000) << 32) | ((uint64_t)(uint32_t)(wcz + 0x100000) << 4) | (uint64_t)sy;
}
static int floorDiv8(int v) { return v >= 0 ? v / 8 : -((-v + 7) / 8); }
static uint8_t generatedVoxel(int wx, int wy, int wz) {   // the generator's block, no edits
  if (wy < 0) return BLOCK_STONE;
  if (wy >= active_world_h) return BLOCK_AIR;
  const int wcx = floorDiv8(wx), wcz = floorDiv8(wz), sy = wy >> 3;
  const uint64_t k = chunkKey(wcx, sy, wcz);
  auto it = g_genCache.find(k);
  if (it == g_genCache.end()) {
    RawSubChunk sc = {};
    generateSubchunk(wcx * 8, wcz * 8, sy, active_world_h,
      [&](int x, int y, int z, uint8_t b) { subchunkSetVoxelRaw(&sc, x, y & 7, z, b); return true; },
      [&](int x, int y, int z) { return subchunkGetVoxel(&sc, x, y & 7, z); });
    it = g_genCache.emplace(k, sc).first;
  }
  return subchunkGetVoxel(&it->second, wx - wcx * 8, wy & 7, wz - wcz * 8);
}

// An edit inside the record or an adjacent face that opened to air/glass.
static bool policyEditTouches(int wcx, int sy, int wcz) {
  for (const auto &e : g_policyEdits) {
    const int x = e.x - wcx * 8, y = e.y - sy * 8, z = e.z - wcz * 8;
    const bool inX = (unsigned)x < 8, inY = (unsigned)y < 8, inZ = (unsigned)z < 8;
    if (inX && inY && inZ) return true;
    const bool face = ((x == -1 || x == 8) && inY && inZ) ||
                      ((y == -1 || y == 8) && inX && inZ) ||
                      ((z == -1 || z == 8) && inX && inY);
    if (face && e.before != BLOCK_AIR && e.before != BLOCK_GLASS &&
        (e.after == BLOCK_AIR || e.after == BLOCK_GLASS)) return true;
  }
  return false;
}

static void policySample() {
  ++g_frameNo; g_frames3 += 1;
  const int pcx = ((int)floorf(player.x)) >> 3, pcz = ((int)floorf(player.z)) >> 3;
  const int ocx = floorDiv8(stream_offset_x), ocz = floorDiv8(stream_offset_z);
  const bool shifted = g_haveOrigin && (ocx != g_prevOx || ocz != g_prevOz);
  if (shifted) {
    ++g_shiftNo; ++g_shifts;
    if (ocx != g_prevOx && ocz != g_prevOz) ++g_diagonal;
  }
  g_prevOx = ocx; g_prevOz = ocz; g_haveOrigin = true;
  double unitsP[NPOL] = {}, transient[NPOL] = {}, genU = 0, exactU = 0, binU = 0, data = 0;
  auto known = [&](int cx, int sy, int cz) {
    if (sy < 0 || sy >= active_sub_y) return true;   // below the world is solid, above it air
    if ((unsigned)cx >= (unsigned)active_cols_xz || (unsigned)cz >= (unsigned)active_cols_xz) return false;
    return chunkSubChunkIsResident(getRingColumn(cx, cz), sy);
  };
  for (int cz = 0; cz < active_cols_xz; ++cz) for (int cx = 0; cx < active_cols_xz; ++cx) {
    const ChunkColumn &col = getRingColumn(cx, cz);
    for (int sy = 0; sy < active_sub_y; ++sy) {
      if (chunkSubChunkResidency(col, sy) != SUBCHUNK_RESIDENT_DATA || !((col.nonempty_mask >> sy) & 1U)) continue;
      const SubChunk *sc = &subchunk_pool[col.slot_idx[sy]];
      uint16_t mask = 0; uint64_t h = 1469598103934665603ULL;
      for (int y = 0; y < 8; ++y) for (int z = 0; z < 8; ++z) for (int x = 0; x < 8; ++x) {
        const uint8_t b = subchunkGetVoxel(sc, x, y, z);
        mask |= (uint16_t)(1U << b); h = (h ^ b) * 1099511628211ULL;
      }
      int id; const int c = classifyIds(mask, id);
      data += 1; exactU += units(0, c); binU += units(1, c);
      // Visible ids with the loaded neighbours: unknown neighbours open (Air) or closed (Fog).
      // Bounds are checked before any ring access. 255 denotes an unknown
      // neighbour for the original policies, including one beyond the window.
      auto at = [&](int x, int y, int z) -> int {
        if ((unsigned)x < 8 && (unsigned)y < 8 && (unsigned)z < 8) return subchunkGetVoxel(sc, x, y, z);
        const int wy = sy * 8 + y;
        if (wy < 0) return BLOCK_STONE;
        if (wy >= active_world_h) return BLOCK_AIR;
        const int lx = cx * 8 + x, lz = cz * 8 + z;
        if (lx < 0 || lz < 0 || lx >= active_cols_xz * 8 || lz >= active_cols_xz * 8) return 255;
        if (!known(lx >> 3, wy >> 3, lz >> 3)) return 255;
        return worldGetVoxel(lx, wy, lz);
      };
      const PolicyVisibility vis = policyVisibility(at);
      const uint16_t vOpen = vis.mask(true, 0), vClosed = vis.mask(false, 0);
      const unsigned boundary = outsideFaces(cx, cz, active_cols_xz);
      unsigned knownDirs = 0;
      for (int d = 0; d < 6; ++d) {
        const int *e = kPolicyDirs[d];
        if (known(cx + e[0], sy + e[1], cz + e[2])) knownDirs |= 1U << d;
      }
      const bool nbKnown = knownDirs == 63U;
      const bool edgeKnown = (knownDirs | boundary) == 63U;
      const uint16_t edgeOpen = vis.mask(true, boundary);
      const uint16_t edgeFog = vis.mask(false, boundary);
      const int wcx = ocx + cx, wcz = ocz + cz;
      const uint64_t key = chunkKey(wcx, sy, wcz);
      const int near = std::max(std::abs(cx - pcx), std::abs(cz - pcz));
      // Terrain-height idea: visibility against the generated world around the chunk, recomputed when its
      // contents change (an edit in the chunk); a new id it lacked is a promotion.
      GenVis &G = g_genVis[key];
      if (G.hash != h) {
        const uint16_t gm = visibleMask([&](int x, int y, int z) -> uint8_t {
          if ((unsigned)x < 8 && (unsigned)y < 8 && (unsigned)z < 8) return subchunkGetVoxel(sc, x, y, z);
          return generatedVoxel(wcx * 8 + x, sy * 8 + y, wcz * 8 + z);
        });
        if (G.hash && (gm & ~G.mask)) g_genPromotions += 1;
        G.hash = h; G.mask = gm;
      }
      int ig; genU += units(1, classifyIds(G.mask, ig));
      for (int pi = 0; pi < NPOL; ++pi) {
        Policy &P = g_pol[pi];
        PolicyState &S = P.st[key];
        if (S.lastFrame != g_frameNo - 1) { S = PolicyState{}; P.loads += 1; transient[pi] = std::max(transient[pi], (double)units(0, c)); }
        S.lastFrame = g_frameNo;
        const uint16_t vm = P.height ? G.mask : P.closeEdges ? (P.airMode ? edgeOpen : edgeFog) : (P.airMode ? vOpen : vClosed);
        const bool safe = P.height || (P.closeEdges ? edgeKnown : nbKnown);
        if (P.closeEdges && boundary && near > P.radius && safe && binaryEligible(vm) &&
            !(nbKnown && binaryEligible(P.airMode ? vOpen : vClosed))) {
          P.newlyEligible += 1; P.eligibleSeen[key] = true;
        }
        if (S.bin && P.closeEdges) updatePolicyFaces(S, boundary, g_shiftNo);
        bool edgePromoted = false;
        if (S.bin) {
          int cause = 0;
          if (near <= P.radius) cause = 1;
          else if (P.airMode && !safe) cause = 2;
          else if (vm & ~S.rec) cause = 3;
          if (cause) {
            bool edgeCause = false; uint32_t opening = 0;
            if (P.closeEdges && S.hash == h && near > P.radius && (S.faces & ~boundary)) {
              const unsigned reclosed = boundary | S.faces;
              const bool counterSafe = (knownDirs | reclosed) == 63U;
              const uint16_t counter = vis.mask(P.airMode, reclosed);
              edgeCause = (!P.airMode || counterSafe) && !(counter & ~S.rec);
              if (edgeCause) for (int d : {0, 1, 4, 5}) opening = std::max(opening, S.opened[d]);
              edgeCause = edgeCause && opening != 0;
            }
            S.bin = false; transient[pi] = std::max(transient[pi], (double)units(0, c));
            if (near > P.radius && (S.hash != h || policyEditTouches(wcx, sy, wcz))) P.promoEdit += 1;
            else if (edgeCause) {
              edgePromoted = true; P.edgeRebuilds += 1; P.shiftBursts[opening] += 1;
              if (shifted && opening == g_shiftNo) P.edgeImmediate += 1;
              if (units(0, c) > 1) P.edgeMoreUnits += 1;
            } else (cause == 1 ? P.promoNear : cause == 2 ? P.promoUnload : P.promoExpose) += 1;
          }
        }
        if (!S.bin && near > P.radius && safe && binaryEligible(vm)) {
          if (edgePromoted) P.edgeRedemotions += 1;
          S.bin = true; S.rec = vm; S.hash = h; S.faces = P.closeEdges ? boundary : 0;
          for (auto &o : S.opened) o = 0;
          P.demotions += 1; transient[pi] = std::max(transient[pi], 1.0);
        }
        if (S.bin) S.hash = h;
        unitsP[pi] += S.bin ? 1 : units(0, c);
        if (S.bin) P.binResident += 1;
      }
    }
  }
  g_policyEdits.clear();
  g_dataSum3 += data; g_exactUnits += exactU; g_binUnits += binU; g_genUnits += genU;
  for (int pi = 0; pi < NPOL; ++pi) {
    g_pol[pi].unitSum += unitsP[pi]; g_pol[pi].dataSum += data;
    g_pol[pi].peak = std::max(g_pol[pi].peak, unitsP[pi] + transient[pi]);
  }
}

static void policySurvey(int poolSlots, int cols, const char *label) {
  std::fprintf(stderr, "[POLICY] %dx%d window, %d slots (%s), every preset, seeds 1 and 42, R0 path + build\n", cols, cols, poolSlots, label);
  for (auto &P : g_pol) {
    P.st.clear(); P.eligibleSeen.clear(); P.shiftBursts.clear();
    P.unitSum = P.dataSum = P.peak = P.loads = P.demotions = P.promoNear = P.promoUnload = P.promoExpose = P.binResident = 0;
    P.promoEdit = P.edgeRebuilds = P.edgeImmediate = P.edgeMoreUnits = P.edgeRedemotions = P.newlyEligible = P.distinctEligible = 0;
  }
  g_genUnits = g_genPromotions = g_exactUnits = g_binUnits = g_frames3 = g_dataSum3 = 0;
  g_shiftNo = g_shifts = g_diagonal = 0; g_haveOrigin = false;
  g_policySample = policySample;
  for (unsigned preset = 0; preset < PRESET_COUNT; ++preset) for (uint32_t seed : { 1u, 42u }) {
    g_genVis.clear(); g_genCache.clear(); g_haveOrigin = false;
    for (auto &P : g_pol) P.st.clear();
    g_frameNo += 2;   // a new world: nothing resident last frame
    Scene dummy;
    if (!runPath((int)preset, seed, poolSlots, cols, dummy)) std::fprintf(stderr, "[POLICY] %s seed %u: new world failed\n", terrainName(preset), seed);
    for (auto &P : g_pol) { P.distinctEligible += P.eligibleSeen.size(); P.eligibleSeen.clear(); }
  }
  g_policySample = nullptr;
  const double secs = g_frames3 * FRAME_MS / 1000.0, d = g_dataSum3;
  std::fprintf(stderr, "[POLICY]   units per 100 data residents: today %.0f, binary everywhere %.0f, terrain-height buried + binary %.0f "
               "(%.2f promotions/s from own edits)\n", 100 * g_exactUnits / d, 100 * g_binUnits / d, 100 * g_genUnits / d, g_genPromotions / secs);
  std::fprintf(stderr, "[POLICY] observed shifts=%u (diagonal=%u), %.3f/s; %.0f frames, %.2f seconds\n",
               g_shifts, g_diagonal, g_shifts / secs, g_frames3, secs);
  for (auto &P : g_pol) {
    unsigned worst = 0; for (auto &entry : P.shiftBursts) worst = std::max(worst, entry.second);
    std::fprintf(stderr, "[POLICY]   %-14s units/100=%.3f binary share=%.3f%% peak units=%.0f of %d | per second: loads %.3f "
                 "demotions %.3f promotions %.3f (near %.3f, unload %.3f, exposure %.3f, edit %.3f, former edge %.3f)\n", P.name,
                 100 * P.unitSum / P.dataSum, 100 * P.binResident / P.dataSum, P.peak, poolSlots * 2, P.loads / secs,
                 P.demotions / secs, (P.promoNear + P.promoUnload + P.promoExpose + P.promoEdit + P.edgeRebuilds) / secs,
                 P.promoNear / secs, P.promoUnload / secs, P.promoExpose / secs, P.promoEdit / secs, P.edgeRebuilds / secs);
    if (P.closeEdges)
      std::fprintf(stderr, "[POLICY]     newly eligible resident-frames=%.0f distinct world records=%.0f | former-edge rebuilds=%.0f "
                   "(shift sample %.0f, delayed %.0f), larger-unit %.0f, immediate redemotions %.0f, "
                   "mean/shift %.3f worst/shift %u\n", P.newlyEligible, P.distinctEligible, P.edgeRebuilds,
                   P.edgeImmediate, P.edgeRebuilds - P.edgeImmediate, P.edgeMoreUnits, P.edgeRedemotions,
                   g_shifts ? P.edgeRebuilds / g_shifts : 0, worst);
  }
}

#include "inline8_survey.h"
#include "surface_binary_survey.h"
#include "surface_binary_live.h"

int main(int argc, char **argv) {
  // Historical surveys model the legacy packed/extended allocator directly.
  world_binary_pool_enabled=false;world_inline_pool_enabled=false;world_surface_cap=-1;
  if (argc > 1 && !std::strcmp(argv[1], "surface-check")) {
    surface120::checks(); surface120::transactionChecks(); return 0;
  }
  if (argc > 1 && !std::strcmp(argv[1], "surface")) {
    surface120::checks(); surface120::transactionChecks();
    surface120::survey(76, 9); surface120::survey(212, 12); return 0;
  }
  if (argc > 1 && !std::strcmp(argv[1], "surface-live")) {
    surface120::liveSurvey(76, 9); surface120::liveSurvey(212, 12); return 0;
  }
  if (argc > 1 && !std::strcmp(argv[1], "surface-bench")) {
    surface120::bench(); return 0;
  }
  if (argc > 1 && !std::strcmp(argv[1], "inline8-bench")) {
    inline8::bench(); return 0;
  }
  if (argc > 1 && !std::strcmp(argv[1], "inline8-check")) {
    inline8::checks(); inline8::savedCheck(); return 0;
  }
  if (argc > 1 && !std::strcmp(argv[1], "inline8")) {
    inline8::checks(); inline8::savedCheck();
    inline8::survey(76, 9); inline8::survey(212, 12); return 0;
  }
  if (argc > 1 && !std::strcmp(argv[1], "policy-check")) {
    policyBoundaryChecks(); policyShiftChecks(); return 0;
  }
  if (argc > 1 && !std::strcmp(argv[1], "policy")) {
    policyBoundaryChecks(); policyShiftChecks();
    policySavedEditCheck();
    policySurvey(76, 9, "the espemu Arduino run");
    policySurvey(212, 12, "the espemu nosdk run");
    return 0;
  }
  genSurvey();
  if (argc > 1 && !std::strcmp(argv[1], "gen")) return 0;
  residentSurvey(149, 5, "the R0 104-slot control in 240 B slots, nothing evicted");
  residentSurvey(76, 9, "the espemu Arduino run");
  residentSurvey(212, 12, "the espemu nosdk run, 12x12 window");
  policySurvey(76, 9, "the espemu Arduino run");
  policySurvey(212, 12, "the espemu nosdk run");
  return 0;
}
