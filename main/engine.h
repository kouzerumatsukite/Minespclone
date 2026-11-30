#pragma once
// Single-translation-unit engine. Include after the platform adapter.
// See README for the adapter contract.
#include <stdint.h>
#include <stddef.h>
#include "codec.h"
#ifndef ENGINE_FREESTANDING
#include <stdlib.h>
#include <stdio.h>
#include <math.h>
#include <string.h>
#include <new>
#endif

// play_mode: 0 = LCD Only (Remote Control on client), 1 = Server (Client physics/GL), 2 = LCD + Server
struct EngineConfig {
  uint32_t magic;
  uint8_t  max_pool_slots;
  uint8_t  play_mode;
  uint8_t  world_slot;
  uint8_t  world_h;
  uint8_t  cols_xz;
  uint8_t  base_ground;
  uint8_t  water_level;
  uint8_t  world_preset;
  uint8_t  fov_pct;
  uint8_t  max_ray_steps;
  bool     fog_enabled;
  bool     show_crosshair;
  bool     interlaced_lcd;
  uint8_t  wifi_mode;
  char     sta_ssid[32];
  char     sta_pass[32];
};

static EngineConfig cfg;
static constexpr uint8_t CURRENT_GENERATOR=7;
static constexpr unsigned PRESET_COUNT=9;
static bool validPresetVersion(unsigned p,unsigned v){return v<=CURRENT_GENERATOR&&(p<5||(v>=3&&p<7)||(v>=4&&p<8)||(v>=5&&p<9));}
static uint32_t worldSeed=0;
static uint8_t generatorVersion=CURRENT_GENERATOR;
static uint32_t deriveSeed(uint32_t parent,uint32_t tag){
  uint32_t h=parent^tag; h^=h>>16; h*=0x7feb352du; h^=h>>15; h*=0x846ca68bu; return h^(h>>16);
}
static uint32_t fieldSeed(uint32_t tag){
  if(!generatorVersion)return tag; // exact V59/V59b legacy terrain
  uint32_t group=tag>=1200&&tag<1300?0x3000u:tag>=2000&&tag<3000?0x4000u:tag>=3000?0x2000u:0x1000u;
  return deriveSeed(deriveSeed(worldSeed,group),tag);
}
// Stored separately in existing EEPROM spare bytes, preserving old config layout.
static uint8_t renderer_mode = 0; // 0 HDDA, 1 Vertical Sweep, 2 Plane Sweep
static volatile int8_t requested_renderer = -1;
static volatile bool requested_stats_toggle = false;
static bool sweep_diagnostics = false;
static uint8_t plane_width = 32;
static int render_ylo=0, render_yhi=31;
static uint8_t saved_plane_width = 32;
static volatile uint8_t requested_plane_width = 0;
static bool validPlaneWidth(unsigned w) { return w==4 || w==8 || w==16 || w==32; }
// V44: instruction placement experiment. Set 0 for the flash baseline.
#ifndef PLANE_USE_IRAM
#define PLANE_USE_IRAM 0
#endif
#if PLANE_USE_IRAM && defined(ESP8266)
#define PLANE_ATTR ENGINE_IRAM
#else
#define PLANE_ATTR
#endif

// Optional cache diagnostics (Serial, enabled with T). Off in performance builds.
#ifndef PLANE_CACHE_STATS
#define PLANE_CACHE_STATS 0
#endif
struct BenchRequest { unsigned id, mode, width, ms; };
static BenchRequest bench_request;
static volatile bool bench_requested=false, bench_cancel=false;
static bool bench_active=false, bench_hold=false, bench_render_failed=false;
static uint32_t bench_hold_since=0;
static uint32_t bench_begin=0, bench_frames=0, bench_render_us=0;
static unsigned bench_id=0, bench_duration=3000;
static bool bench_warmup=false;
#ifndef FAST_SWEEP_RECIPROCAL
#define FAST_SWEEP_RECIPROCAL 2
#endif
// V50: original V48 selector is default; V49 experimental selector remains optional.
#ifndef PLANE_FAST_AXIS
#define PLANE_FAST_AXIS 0
#endif
#ifndef TRAVERSAL_PROFILE
#define TRAVERSAL_PROFILE 0
#endif
#if TRAVERSAL_PROFILE
struct TraversalProfile {
  unsigned rows, rejectedRows, rays, visits, cacheHits, cacheMisses, emptyReuse;
  unsigned size[9], fast8, fallback8, iterativeEvents, batchedEvents, planeIterations, planesSkipped;
  unsigned hits, initUs, traverseUs, lcdUs;
};
static TraversalProfile prof={};
static uint32_t cubeHistogram[9][23]={};
#define PROF(x) do { if(bench_active && !bench_warmup) { x; } } while(0)
#else
#define PROF(x) do {} while(0)
#endif

struct SweepStats {
  uint32_t chunk_tests, chunk_rejects, skipped_cells, fine_cells;
  uint32_t packet_tests, packet_rejects, pixel_tests;
};
static SweepStats sweep_stats = {};
static const char *rendererName() {
  switch (renderer_mode) {
    case 1: return "V-Sweep";
    case 2: return "Plane Sweep";
    default: return "HDDA";
  }
}
static bool vertical_sweep = false;
static bool     fs_ready = false;
static bool     saved_world_exists = false;
static uint8_t  lcd_interlace_phase = 0;

static constexpr uint32_t CFG_MAGIC = 0x4D433840UL;
static void applyWorldPreset(uint8_t preset_id);
static void saveConfig();
static void initNewWorld();
static bool continueSavedWorld();
static bool saveFullWorldStateToFlash();
static void refreshSavedWorldFlag();
// ============================================================================
// 2. WORLD, BLOCK & SPARSE SUB-CHUNK ARCHITECTURE CONSTANTS
// ============================================================================
static constexpr int SCREEN_W     = 128;
static constexpr int SCREEN_H     = 128;
static constexpr int HUD_H        = 16;
static constexpr int VIEW_H       = SCREEN_H - HUD_H;
static constexpr int STRIP_LINES  = 1;
#if defined(ENGINE_BROWSER_LIMITS)
static constexpr int MAX_COLS_XZ = 31;
static constexpr int MAX_POOL_SLOTS = 3844;
using PoolSlot = uint16_t;
static int browserPoolSlots = 40;
#elif defined(ESP8266) || defined(ENGINE_SMALL_POOL)
static constexpr int MAX_COLS_XZ = 6;
static constexpr int MAX_POOL_SLOTS = 144;
using PoolSlot = uint8_t;
#else
static constexpr int MAX_COLS_XZ = 16;
static constexpr int MAX_POOL_SLOTS = 1024;
using PoolSlot = uint16_t;
#endif
static constexpr PoolSlot INVALID_SLOT = (PoolSlot)~PoolSlot(0);
static constexpr int MAX_MANUAL_POOL = MAX_POOL_SLOTS < 252 ? MAX_POOL_SLOTS : 252;
static constexpr int CHUNK_W      = 8;
static constexpr int MAX_SUB_Y    = 4;

static constexpr int RESERVED_EDIT_SLOTS = 4;

// Greedy 3D Sub-Chunk Streaming & Emergency-Only Eviction Thresholds
// Always loads sub-chunks across the entire active world window until the slab pool or
// free DRAM approaches capacity; only evicts farthest sub-chunks during an emergency.
#if defined(ESP32)
static constexpr uint32_t EMERGENCY_FREE_HEAP_BYTES = 32768;
#else
static constexpr uint32_t EMERGENCY_FREE_HEAP_BYTES = 10240;
#endif
// // 10 KB Wi-Fi/TCP stack safety floor
static constexpr int      EMERGENCY_MIN_FREE_SLOTS  = RESERVED_EDIT_SLOTS;

static int active_pool_slots = 32;
static int active_cols_xz = 5;
static int active_sub_y   = 4;
static int active_world_w = 40;
static int active_world_d = 40;
static int active_world_h = 32;

enum BlockID : uint8_t {
  BLOCK_AIR         = 0,
  BLOCK_BEDROCK     = 1,
  BLOCK_STONE       = 2,
  BLOCK_DIRT        = 3,
  BLOCK_GRASS       = 4,
  BLOCK_SAND        = 5,
  BLOCK_WATER       = 6,
  BLOCK_WOOD        = 7,
  BLOCK_LEAVES      = 8,
  BLOCK_COBBLESTONE = 9,
  BLOCK_PLANKS      = 10,
  BLOCK_CLOUD       = 11,
  BLOCK_SNOW        = 12,
  BLOCK_ICE         = 13,
  BLOCK_COUNT       = 14
};

struct __attribute__((aligned(4))) SubChunk {
  uint8_t voxels[256];
  uint8_t vertical_mask[64]; // [z * 8 + x], bit y = occupied
  uint8_t y4[4]; // 4x4 XZ summaries
  uint8_t y2[16]; // 2x2 XZ summaries
  uint8_t l3;
  uint8_t y_summary; // OR of every vertical mask
  uint8_t _pad[2];
};

struct ChunkColumn {
  uint8_t nonempty_mask;
  uint8_t dirty;
  PoolSlot slot_idx[MAX_SUB_Y];
};

static SubChunk   *subchunk_pool = nullptr;
static int         allocated_pool_capacity = 0;
// Optional sidecar: 64 X masks + 64 Z masks per physical pool slot.

static uint32_t pool_free_words[(MAX_POOL_SLOTS+31)/32];
static int pool_free_count = 0;
static inline int poolFreeCount() { return pool_free_count; }
static inline PoolSlot poolTake() {
  for (int i=0;i<(active_pool_slots+31)/32;++i) {
    uint32_t bits=pool_free_words[i];
    if(bits) { unsigned bit=__builtin_ctz(bits); pool_free_words[i]=bits&(bits-1); --pool_free_count; return (PoolSlot)(i*32+bit); }
  }
  return INVALID_SLOT;
}
static inline void poolRelease(PoolSlot slot) {
  if(slot>=active_pool_slots) return;
  uint32_t bit=1U<<(slot&31); uint32_t &word=pool_free_words[slot>>5];
  if(!(word&bit)) { word|=bit; ++pool_free_count; }
}
static void poolResetFree() {
  memset(pool_free_words,0,sizeof(pool_free_words));
  for(int i=0;i<active_pool_slots;++i) pool_free_words[i>>5]|=1U<<(i&31);
  pool_free_count=active_pool_slots;
}
static ChunkColumn world_cols[MAX_COLS_XZ][MAX_COLS_XZ];

static int32_t stream_offset_x = 0;
static int32_t stream_offset_z = 0;
static int     ring_origin_cx  = 0;
static int     ring_origin_cz  = 0;

// tex_atlas[block][v * 16 + u] (v = 0 top, v = 15 bottom)
// top_atlas[block][v * 16 + u] for top cap (hit_axis == 1 && stepY < 0)
static uint8_t  tex_atlas[BLOCK_COUNT][256];
static uint8_t  top_atlas[BLOCK_COUNT][256];
static uint16_t palette_lut[4][32];
static uint16_t strip_buf[SCREEN_W * STRIP_LINES];

// ============================================================================
// 3. Q12.20 FIXED-POINT MATH & PLAYER STATE
// ============================================================================
static constexpr int32_t FP_SHIFT = 20;
static constexpr int32_t FP_ONE   = (1L << FP_SHIFT);

struct RayHit {
  bool    hit;
  uint8_t block_id;
  int16_t vx, vy, vz;
  int8_t  nx, ny, nz;
};

struct PlayerState {
  float x, y, z;
  float vx, vy, vz;
  float yaw;
  float pitch;
  bool  on_ground;
  bool  auto_demo;
  uint32_t last_input_ms;
  uint8_t selected_block;
  RayHit target;
};

static PlayerState player = {
  20.5f, 13.0f, 20.5f,
  0.0f, 0.0f, 0.0f,
  -0.65f, -0.12f,
  true,
  true,
  0,
  BLOCK_COBBLESTONE,
  { false, BLOCK_AIR, 0, 0, 0, 0, 1, 0 }
};

// ============================================================================
// 4. PROCEDURAL 16x16 TEXTURE ATLASES & SHADED RGB565 PALETTE GENERATOR
// ============================================================================
static inline uint16_t rgb565(uint8_t r, uint8_t g, uint8_t b) {
  return ((uint16_t)(r & 0xF8) << 8) | ((uint16_t)(g & 0xFC) << 3) | (b >> 3);
}

static inline uint32_t hash2d(uint32_t x, uint32_t y, uint32_t seed) {
  uint32_t h = x * 374761393U + y * 668265263U + seed * 1442695041U;
  h = (h ^ (h >> 13)) * 1274126177U;
  return h ^ (h >> 16);
}

static constexpr uint8_t base_rgb[32][3] = {
    {  15,  23,  42 }, {  71,  85, 105 }, { 100, 116, 139 }, { 148, 163, 184 },
    { 101,  53,  15 }, { 138,  76,  24 }, {  22, 163,  74 }, {  34, 197,  94 },
    {  74, 222, 128 }, { 234, 179,   8 }, { 253, 224,  71 }, {  14, 165, 233 },
    {  56, 189, 248 }, { 120,  53,  15 }, { 161,  82,  26 }, {  27,  88,  35 },
    {  43, 126,  46 }, {  63, 151,  58 }, { 148, 163, 184 }, { 203, 213, 225 },
    { 180,  83,   9 }, { 245, 158,  11 }, { 226, 232, 240 }, { 248, 250, 252 },
    { 135, 206, 250 }, { 186, 230, 253 }, { 255, 255, 255 }, { 250, 204,  21 },
    {  30,  41,  59 }, {  51,  65,  85 }, {  16, 185, 129 }, { 244,  63,  94 },
  };

static void initTexturesAndPalette() {
  const uint8_t shade_mul[4] = { 255, 210, 174, 134 };
  for (int s = 0; s < 4; s++) {
    for (int c = 0; c < 32; c++) {
      uint8_t r = (uint16_t(base_rgb[c][0]) * shade_mul[s]) >> 8;
      uint8_t g = (uint16_t(base_rgb[c][1]) * shade_mul[s]) >> 8;
      uint8_t b = (uint16_t(base_rgb[c][2]) * shade_mul[s]) >> 8;
      palette_lut[s][c] = rgb565(r, g, b);
    }
  }

  for (int y = 0; y < 16; y++) {
    for (int x = 0; x < 16; x++) {
      int idx = y * 16 + x;
      uint32_t n = hash2d(x, y, 42);
      uint8_t grass_g = (n & 3) == 0 ? 8 : ((n & 1) ? 7 : 6);
      uint8_t dirt_b  = (n & 3) == 0 ? 4 : 5;

      tex_atlas[BLOCK_AIR][idx]         = 24;
      tex_atlas[BLOCK_BEDROCK][idx]     = (n & 3) == 0 ? 0 : ((n & 1) ? 1 : 2);
      tex_atlas[BLOCK_STONE][idx]       = ((x + (n & 3)) & 3) == 0 ? 2 : 3;
      tex_atlas[BLOCK_DIRT][idx]        = dirt_b;

      // Side face of grass block: whole green cap near top (y < 4 or ragged edge y == 4), dirt below
      if (y < 4 || (y == 4 && ((hash2d(x, 4, 77) & 3) != 0))) {
        tex_atlas[BLOCK_GRASS][idx]     = grass_g;
      } else {
        tex_atlas[BLOCK_GRASS][idx]     = dirt_b;
      }

      // Top face of grass block: 100% solid green grass across the entire surface
      top_atlas[BLOCK_GRASS][idx]       = grass_g;
      // Top face of dirt/sand/stone/planks/etc.: matches block texture cleanly
      top_atlas[BLOCK_DIRT][idx]        = dirt_b;
      top_atlas[BLOCK_STONE][idx]       = tex_atlas[BLOCK_STONE][idx];
      top_atlas[BLOCK_BEDROCK][idx]     = tex_atlas[BLOCK_BEDROCK][idx];

      tex_atlas[BLOCK_SAND][idx]        = (n & 3) == 0 ? 9 : 10;
      top_atlas[BLOCK_SAND][idx]        = tex_atlas[BLOCK_SAND][idx];

      tex_atlas[BLOCK_WATER][idx]       = ((x + y * 2 + (n & 1)) & 3) == 0 ? 12 : 11;
      top_atlas[BLOCK_WATER][idx]       = tex_atlas[BLOCK_WATER][idx];

      // Wood bark on sides; concentric/banded wood grain on top/bottom cut faces
      tex_atlas[BLOCK_WOOD][idx]        = ((x + (n & 1)) & 3) == 0 ? 13 : 14;
      int dx = x - 7, dy = y - 7;
      int ring = (int)sqrtf((float)(dx * dx + dy * dy));
      top_atlas[BLOCK_WOOD][idx]        = (ring % 3 == 0) ? 13 : ((ring & 1) ? 20 : 21);

      tex_atlas[BLOCK_LEAVES][idx]      = (n & 3) == 0 ? 15 : ((n & 1) ? 16 : 17);
      top_atlas[BLOCK_LEAVES][idx]      = tex_atlas[BLOCK_LEAVES][idx];

      bool mortar = (y % 4 == 0) || ((x + (y / 4) * 3) % 5 == 0);
      tex_atlas[BLOCK_COBBLESTONE][idx] = mortar ? 2 : ((n & 1) ? 18 : 19);
      top_atlas[BLOCK_COBBLESTONE][idx] = tex_atlas[BLOCK_COBBLESTONE][idx];

      bool plank_seam = (y % 4 == 0) || (x == ((y / 4) * 7) % 16);
      tex_atlas[BLOCK_PLANKS][idx]      = plank_seam ? 13 : ((n & 1) ? 20 : 21);
      top_atlas[BLOCK_PLANKS][idx]      = tex_atlas[BLOCK_PLANKS][idx];

      tex_atlas[BLOCK_CLOUD][idx]       = (y > 11) ? 22 : 23;
      top_atlas[BLOCK_CLOUD][idx]       = 23;
      tex_atlas[BLOCK_SNOW][idx] = top_atlas[BLOCK_SNOW][idx] = (n&7)==0?22:26;
      tex_atlas[BLOCK_ICE][idx] = top_atlas[BLOCK_ICE][idx] = (n&3)==0?25:24;
    }
  }
}

// ============================================================================
// 5. SPARSE SUB-CHUNK SLAB POOL, TOROIDAL RING & LITTLEFS PERSISTENCE
// ============================================================================
static inline uint8_t subchunkGetVoxel(const SubChunk *sc, int lx, int ly, int lz) {
  int idx = (ly << 6) | (lz << 3) | lx;
  uint8_t packed = sc->voxels[idx >> 1];
  return (idx & 1) ? (packed >> 4) : (packed & 0x0F);
}

static void subchunkRebuildPyramid(SubChunk *sc) {
  memset(sc->vertical_mask, 0, sizeof(sc->vertical_mask));
  memset(sc->y4, 0, sizeof(sc->y4));
  memset(sc->y2, 0, sizeof(sc->y2));
  sc->l3 = 0;
  sc->y_summary = 0;

  for (int ly = 0; ly < 8; ly++) {
    for (int lz = 0; lz < 8; lz++) {
      for (int lx = 0; lx < 8; lx++) {
        if (subchunkGetVoxel(sc, lx, ly, lz) != BLOCK_AIR) {
          sc->vertical_mask[(lz << 3) | lx] |= (uint8_t)(1U << ly);
          sc->y4[((lz >> 2) << 1) | (lx >> 2)] |= (uint8_t)(1U << ly);
          sc->y2[((lz >> 1) << 2) | (lx >> 1)] |= (uint8_t)(1U << ly);
          sc->l3 = 1;
          sc->y_summary |= (uint8_t)(1U << ly);
        }
      }
    }
  }
}

static inline void subchunkSetVoxelRaw(SubChunk *sc, int lx, int ly, int lz, uint8_t id) {
  int idx = (ly << 6) | (lz << 3) | lx;
  uint8_t &packed = sc->voxels[idx >> 1];
  if (idx & 1) packed = (packed & 0x0F) | ((id & 0x0F) << 4);
  else         packed = (packed & 0xF0) | (id & 0x0F);
}

static inline ChunkColumn &getRingColumn(int cx, int cz) {
  int rx = (cx + ring_origin_cx) % active_cols_xz;
  int rz = (cz + ring_origin_cz) % active_cols_xz;
  if (rx < 0) rx += active_cols_xz;
  if (rz < 0) rz += active_cols_xz;
  return world_cols[rz][rx];
}

// Snapshot only the resident geometry that the LCD renderers can see.
// Missing subchunks are treated as air by all three renderers.
static void rebuildRenderYBounds() {
  render_ylo=0; render_yhi=active_world_h-1;
  if(renderer_mode==1 || !subchunk_pool) return;
  uint32_t mask=0;
  for(int cz=0;cz<active_cols_xz;++cz) for(int cx=0;cx<active_cols_xz;++cx) {
    const ChunkColumn &col=world_cols[cz][cx];
    for(int sy=0;sy<active_world_h/8;++sy) if(col.nonempty_mask&(1U<<sy))
      mask |= uint32_t(subchunk_pool[col.slot_idx[sy]].y_summary)<<(sy*8);
  }
  // An empty scene is safe with any bounds; retain full bounds for simplicity.
  if(mask) {render_ylo=__builtin_ctz(mask); render_yhi=31-__builtin_clz(mask);}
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
  if (((col.nonempty_mask >> sy) & 1U) == 0) return BLOCK_AIR;
  return subchunkGetVoxel(&subchunk_pool[col.slot_idx[sy]], x & 7, y & 7, z & 7);
}

static inline uint8_t &getRingLoadedMask(int cx, int cz);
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
  if (!reserve_guard && !(getRingLoadedMask(cx,cz)&(1U<<sy))) return false;
  bool allocated = ((col.nonempty_mask >> sy) & 1U) != 0;

  if (!allocated) {
    if (id == BLOCK_AIR) return true;
    int free_count = poolFreeCount();
    if (reserve_guard && free_count <= RESERVED_EDIT_SLOTS) return false;
    if (poolFreeCount() == 0) return false;
    PoolSlot slot = poolTake();
    memset(&subchunk_pool[slot], 0, sizeof(SubChunk));
    col.slot_idx[sy] = slot;
    col.nonempty_mask |= (1U << sy);
  }

  SubChunk *sc = &subchunk_pool[col.slot_idx[sy]];
  subchunkSetVoxelRaw(sc, x & 7, y & 7, z & 7, id);
  subchunkRebuildPyramid(sc);

  if (!reserve_guard) {
    col.dirty |= 1U << sy;
  }

  if (sc->l3 == 0) {
    PoolSlot slot = col.slot_idx[sy];
    poolRelease(slot);
    col.slot_idx[sy] = INVALID_SLOT;
    col.nonempty_mask &= ~(1U << sy);
  }
  return true;
}

static constexpr uint32_t LEGACY_WORLD_MAGIC = 0x4D433959UL;
static constexpr uint32_t WORLD_MAGIC = 0x4D435345UL;
struct SavedWorldMeta {
  uint32_t magic;
  uint8_t  world_h;
  uint8_t  cols_xz;
  uint8_t  base_ground;
  uint8_t  water_level;
  int32_t  stream_offset_x;
  int32_t  stream_offset_z;
  float    px, py, pz;
  float    yaw, pitch;
  uint8_t terrain_preset;
  uint32_t seed;
  uint8_t generator;
};
static_assert(offsetof(SavedWorldMeta,seed)==40,"Legacy metadata layout");

#include "region.h"

static void getMetaFilePath(char *out, size_t out_sz, uint8_t slot) {
  snprintf(out, out_sz, "/w%u/meta.bin", slot);
}

static void refreshSavedWorldFlag() {
  if (!fs_ready) { saved_world_exists = false; return; }
  char path[32];
  getMetaFilePath(path, sizeof(path), cfg.world_slot);
  saved_world_exists = platformExists(path);
}

static bool saveColumnIfDirty(int cx, int cz) {
  ChunkColumn &col = getRingColumn(cx, cz);
  if (!col.dirty) return true;
  if (!fs_ready) return false;
  char dir[16], path[64]; snprintf(dir,sizeof(dir),"/w%u",cfg.world_slot);
  if (!platformExists(dir)) platformMkdir(dir);
  int32_t gx=(stream_offset_x>>3)+cx,gz=(stream_offset_z>>3)+cz;
  regionstore::path(path,sizeof(path),cfg.world_slot,gx,gz);
  for(int sy=0;sy<active_sub_y;++sy) if(col.dirty&(1U<<sy)) {
    const uint8_t* raw=(col.nonempty_mask&(1U<<sy))?subchunk_pool[col.slot_idx[sy]].voxels:nullptr;
    if(!regionstore::append(path,regionstore::key(gx,sy,gz),raw)) {platformLog("Region save failed\n");return false;}
    col.dirty &= ~(1U<<sy);
  }
  return true;
}

// Track which sub-chunks in a column have already been evaluated/loaded so empty sky sub-chunks
// are not repeatedly re-generated every frame.
static uint8_t col_loaded_mask[MAX_COLS_XZ][MAX_COLS_XZ];

static inline uint8_t &getRingLoadedMask(int cx, int cz) {
  int rx = (cx + ring_origin_cx) % active_cols_xz;
  int rz = (cz + ring_origin_cz) % active_cols_xz;
  if (rx < 0) rx += active_cols_xz;
  if (rz < 0) rz += active_cols_xz;
  return col_loaded_mask[rz][rx];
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
  if (col.dirty && !saveColumnIfDirty(cx,cz)) return false;
  if ((col.nonempty_mask >> sy) & 1U) {
    PoolSlot slot = col.slot_idx[sy];
    if (slot < active_pool_slots) {
      poolRelease(slot);
    }
    col.slot_idx[sy] = INVALID_SLOT;
    col.nonempty_mask &= ~(1U << sy);
  }
  getRingLoadedMask(cx, cz) &= ~(1U << sy);
  return true;
}

// V59 deterministic integer value noise. Floor division is explicit for negative coordinates.
static int noiseCell(int x,int scale){int q=x/scale;return q-(x%scale<0);}
static int noiseLerp(int a,int b,int t){return a+(b-a)*t/256;}
static int noiseFade(int t){return t*t*(768-2*t)/65536;}
static int noise2(int x,int z,int scale,uint32_t seed){
  int ix=noiseCell(x,scale),iz=noiseCell(z,scale);
  int u=noiseFade((x-ix*scale)*256/scale),v=noiseFade((z-iz*scale)*256/scale);
  auto n=[&](int a,int b){return int(hash2d(a,b,seed)&255)-128;};
  return noiseLerp(noiseLerp(n(ix,iz),n(ix+1,iz),u),noiseLerp(n(ix,iz+1),n(ix+1,iz+1),u),v);
}
static int noise3(int x,int y,int z,int scale,uint32_t seed){
  int iy=noiseCell(y,scale),t=noiseFade((y-iy*scale)*256/scale);
  return noiseLerp(noise2(x,z,scale,seed+uint32_t(iy)*719U),noise2(x,z,scale,seed+uint32_t(iy+1)*719U),t);
}
// River field: warped, signed value noise. Near-zero contours form channels.
// Returns distance in noise units, not geometric blocks.
static int riverDistance(int x,int z){
  int wx=x+noise2(x,z,64,fieldSeed(1201))/4;
  int wz=z+noise2(x,z,64,fieldSeed(1202))/4;
  return abs(noise2(wx,wz,96,fieldSeed(1203)));
}
static int temperature(int x,int z){return noise2(x,z,512,fieldSeed(3001));}
static int moisture(int x,int z){return noise2(x,z,384,fieldSeed(3002));}
static int ruggedness(int x,int z){return noise2(x,z,256,fieldSeed(3003));}
static int continentalness(int x,int z){return noise2(x,z,1024,fieldSeed(3004));}
// V59i: warped climate boundary, with continuous aridity and independent detail.
static int coastInfluence(int x,int z){
  int c=continentalness(x,z);
  int t=(80-c)*256/104;
  return noiseFade(t<0?0:t>256?256:t);
}
static int desertSuitability(int x,int z){
  int wx=x+noise2(x,z,192,fieldSeed(3010))/2;
  int wz=z+noise2(x,z,192,fieldSeed(3011))/2;
  int t=temperature(wx,wz),m=moisture(wx,wz);
  int hot=t-30,dry=-m-16;
  int v=(hot<dry?hot:dry)+noise2(x,z,48,fieldSeed(3012))/4+noise2(x,z,12,fieldSeed(3013))/8;
  return v-coastInfluence(x,z)/12;
}
static int climateAt(int x,int z,int h){
  if(cfg.world_preset==5)return 1;
  if(cfg.world_preset==6)return 2;
  if(cfg.world_preset==8){int t=temperature(x,z)-(h>12?(h-12)*5:0),m=moisture(x,z);
    if(t<-42)return 2;
    if(generatorVersion>=7){if(desertSuitability(x,z)>0 && h<=23)return 1;}
    else if(t>30&&m<-16)return 1;
  }
  return 0;
}
// V59h: regional availability in [0,256], independent of river contour.
static int riverAvailability(int x,int z){
  int n=noise2(x,z,512,fieldSeed(1205));
  int m=moisture(x,z);
  int v=(n*3+m)/4;
  // Coastal bias only in Mixed worlds, not the standalone Riverlands preset.
  if(generatorVersion>=7&&cfg.world_preset==8)v+=coastInfluence(x,z)*32/256;
  int t=(v+35)*256/95;
  return noiseFade(t<0?0:t>256?256:t);
}
static int carveRegionalRiver(int x,int z,int h,int sea){
  int a=riverAvailability(x,z);if(!a)return h;
  int d=riverDistance(x,z),core=(7*a+128)/256,outer=(24*a+128)/256;
  if(d>=outer)return h;
  int bed=sea-2-noise2(x,z,32,fieldSeed(1204))/96;
  if(bed<1)bed=1;
  int target=noiseLerp(h,bed,a);
  if(target>=h)return h;
  return d<=core?target:noiseLerp(target,h,noiseFade((d-core)*256/(outer-core)));
}
// Suitability controls coastal surface material, not elevation.
static int beachSuitability(int x,int z){return noise2(x,z,128,fieldSeed(3005));}
static int terrainHeight(int x,int z){
  if(cfg.world_preset==3)return cfg.base_ground;
  int broad=noise2(x,z,96,fieldSeed(101)),detail=noise2(x,z,16,fieldSeed(303)),small=noise2(x,z,8,fieldSeed(404));
  int h=cfg.base_ground;
  if(cfg.world_preset==8){
    int c=continentalness(x,z),r=ruggedness(x,z),sea=cfg.water_level;
    int plains=cfg.base_ground+(broad*3+detail*2+small)/128;
    int hills=cfg.base_ground+2+(broad*5+noise2(x,z,32,fieldSeed(202))*5+detail*3+small)/128;
    int mask=noise2(x,z,128,fieldSeed(505))+128;
    int ridge=128-abs(noise2(x+noise2(x,z,64,fieldSeed(606))/8,z,32,fieldSeed(707)));
    int mountains=cfg.base_ground+4+(broad*4+detail*3+small*2)/128+mask*ridge*20/32768;
    int land=r<0?noiseLerp(plains,hills,noiseFade((r+128)*2)):noiseLerp(hills,mountains,noiseFade(r*2));
    int floor=sea-4+(c*4+broad*2+detail)/128;
    if(c<=-24)h=floor;
    else if(c<24)h=noiseLerp(floor,land,noiseFade((c+24)*256/48));else h=land;
    // Same river field, common sea level, static channels. Transition off shore naturally.
    if(c>-24&&generatorVersion>=6)h=carveRegionalRiver(x,z,h,sea);
    else if(c>-24){int d=riverDistance(x,z),bed=sea-2-noise2(x,z,32,fieldSeed(1204))/96;
      if(d<=7){if(h>bed)h=bed;}else if(d<24){int bank=noiseLerp(bed,h,noiseFade((d-7)*256/17));if(bank<h)h=bank;}
    }
    return h<1?1:h>29?29:h;
  }
  if(cfg.world_preset==7){int c=continentalness(x,z);h=cfg.base_ground+(c*9+broad*3+detail*2)/128;return h<1?1:h>23?23:h;}
  if(cfg.world_preset==5)h+=(broad*3+noise2(x,z,24,fieldSeed(1301))*4+small)/128;
  else if(cfg.world_preset==6)h+=(broad*5+noise2(x,z,32,fieldSeed(202))*5+detail*3+small)/128;
  else if(cfg.world_preset==0)h+= (broad*3+detail*2+small)/128;
  else if(cfg.world_preset==1||cfg.world_preset==4)h+=(broad*5+noise2(x,z,32,fieldSeed(202))*5+detail*3+small)/128;
  else {
    int mask=noise2(x,z,128,fieldSeed(505))+128;
    int ridge=128-abs(noise2(x+noise2(x,z,64,fieldSeed(606))/8,z,32,fieldSeed(707)));
    h+=(broad*4+detail*3+small*2)/128 + mask*ridge*20/32768;
  }
  if(cfg.world_preset==4&&generatorVersion>=6){h=carveRegionalRiver(x,z,h,cfg.water_level);return h<1?1:h>29?29:h;}
  if(cfg.world_preset==4){
    int d=riverDistance(x,z), water=cfg.water_level;
    int bed=water-2-noise2(x,z,32,fieldSeed(1204))/96;
    if(bed<1)bed=1;
    if(d<=7)h=h<bed?h:bed;
    else if(d<24){
      int t=noiseFade((d-7)*256/17);
      int bank=noiseLerp(bed,h,t);
      if(bank<h)h=bank;
    }
    return h<1?1:h>29?29:h;
  }
  return h<3?3:h>29?29:h;
}
// Evaluate only near water level; slope and actual neighboring wet terrain
// distinguish beaches from inland lowlands. Cold shores retain snow/ice.
static int shoreType(int x,int z,int h,int climate){
  if(climate==2)return 0;
  if(climate==1){
    // Narrow moist corridors along actual potential river channels.
    if(generatorVersion>=7&&cfg.world_preset==8&&h>=cfg.water_level&&h<=cfg.water_level+2&&riverAvailability(x,z)>96&&riverDistance(x,z)<10)return 0;
    return 1;
  }
  if(cfg.world_preset==3)return 0;
  int sea=cfg.water_level;
  if(h<sea)return 1; // sandy submerged sediment
  if(h>sea+2)return 0;
  int suit=beachSuitability(x,z);
  if(suit<-35)return 0;
  int a=terrainHeight(x-1,z),b=terrainHeight(x+1,z),c=terrainHeight(x,z-1),d=terrainHeight(x,z+1);
  if(abs(a-h)>3||abs(b-h)>3||abs(c-h)>3||abs(d-h)>3)return 2;
  int reach=2+(suit+128)*6/255;
  if(a<sea||b<sea||c<sea||d<sea)return 1;
  for(int r=2;r<=reach;r+=2){
    if(terrainHeight(x-r,z)<sea||terrainHeight(x+r,z)<sea||terrainHeight(x,z-r)<sea||terrainHeight(x,z+r)<sea)return 1;
  }
  return 0;
}
static bool terrainCave(int x,int y,int z,int height){
  if(cfg.world_preset==0||cfg.world_preset==3||y<2||y>height-2)return false;
  int a=noise3(x,y,z,12,fieldSeed(801)),b=noise3(x,y,z,8,fieldSeed(902));
  // Intersect two near-zero density bands to form winding tunnels.
  int width=cfg.world_preset==2||(cfg.world_preset==8&&ruggedness(x,z)>32)?35:25;
  return abs(a)<width && abs(b)<width && noise2(x,z,48,fieldSeed(1003))>-55;
}
static const char* terrainName(unsigned p){switch(p){case 0:return "Plains";case 1:return "Hills";case 2:return "Mountains";case 3:return "Superflat";case 4:return "Riverlands";case 5:return "Desert";case 6:return "Snowlands";case 7:return "Ocean";case 8:return "Mixed";default:return "Unknown";}}
static int treeDensity(int x,int z){return noise2(x,z,64,fieldSeed(2002));}
static bool treeAllowed(int x,int z,int h){return (climateAt(x,z,h)==0||(generatorVersion>=7&&cfg.world_preset==8&&climateAt(x,z,h)==1&&shoreType(x,z,h,1)==0))&&h>cfg.water_level+1&&h<25&&(generatorVersion<6||shoreType(x,z,h,0)==0);}
template<class Put,class Get>
static bool generateTrees(int bx,int bz,int lo,int hi,int world_h,Put put,Get get){
  // Each 8x8 candidate cell has one jittered origin. Neighbor origins are evaluated independently.
  const int radius=4;
  for(int cz=noiseCell(bz-radius,8);cz<=noiseCell(bz+7+radius,8);++cz)
  for(int cx=noiseCell(bx-radius,8);cx<=noiseCell(bx+7+radius,8);++cx){
    uint32_t pos=hash2d(cx,cz,fieldSeed(2003));
    int wx=cx*8+int(pos&7),wz=cz*8+int((pos>>3)&7);
    if(wx<bx-radius||wx>bx+7+radius||wz<bz-radius||wz>bz+7+radius)continue;
    int density=treeDensity(wx,wz),chance=24+(density+128)*104/255;
    if(int(hash2d(cx,cz,fieldSeed(2004))&255)>=chance)continue;
    int h=terrainHeight(wx,wz);if(!treeAllowed(wx,wz,h))continue;
    uint32_t shape=hash2d(wx,wz,fieldSeed(2005));
    int trunk=3+int(shape%5),r=1+int((shape>>4)%3);
    if(h+trunk+2>=world_h)trunk=world_h-h-3;
    if(trunk<3||hi<h+1||lo>h+trunk+2)continue;
    auto voxel=[&](int x,int y,int z,uint8_t id){
      x-=bx;z-=bz;if(x<0||x>7||z<0||z>7||y<lo||y>hi)return true;
      uint8_t old=get(x,y,z);if(old!=BLOCK_AIR&&!(id==BLOCK_WOOD&&old==BLOCK_LEAVES))return true;
      return put(x,y,z,id);
    };
    for(int y=h+1;y<=h+trunk;++y)if(!voxel(wx,y,wz,BLOCK_WOOD))return false;
    // Branches are short cardinal arms, with a raised tip; maximum horizontal reach 2.
    if(trunk>=5){int branches=1+int((shape>>8)&1);for(int k=0;k<branches;++k){
      int dir=int((shape>>(10+2*k))&3),dx=dir==0?1:dir==1?-1:0,dz=dir==2?1:dir==3?-1:0;
      int by=h+trunk-2-k;
      for(int n=1;n<=2;++n)if(!voxel(wx+dx*n,by,wz+dz*n,BLOCK_WOOD))return false;
      if(!voxel(wx+2*dx,by+1,wz+2*dz,BLOCK_WOOD))return false;
      for(int zz=-1;zz<=1;++zz)for(int xx=-1;xx<=1;++xx)if(!voxel(wx+2*dx+xx,by+2,wz+2*dz+zz,BLOCK_LEAVES))return false;
    }}
    for(int dy=-2;dy<=2;++dy){int rr=(abs(dy)==2)?r-1:r;for(int z=-rr;z<=rr;++z)for(int x=-rr;x<=rr;++x){
      if(abs(x)+abs(z)>rr+1)continue;
      if(!voxel(wx+x,h+trunk+dy,wz+z,BLOCK_LEAVES))return false;
    }}
  }
  return true;
}
template<class Put,class Get>
static bool generateSubchunk(int base_wx,int base_wz,int sy,int world_h,Put put,Get get){
  int lo=sy*8,hi=lo+7;if(hi>=world_h)hi=world_h-1;
  for(int z=0;z<8;++z)for(int x=0;x<8;++x){
    int wx=base_wx+x,wz=base_wz+z,h=terrainHeight(wx,wz),climate=climateAt(wx,wz,h);
    int shore=generatorVersion>=6?shoreType(wx,wz,h,climate):0;
    for(int y=lo;y<=hi;++y){
      uint8_t b=BLOCK_AIR;
      if(y==0)b=BLOCK_BEDROCK;
      else if(y<=h&&!terrainCave(wx,y,wz,h)){
        bool sand=climate==1||(cfg.world_preset!=3&&h<=cfg.water_level+1);
        bool rock=(cfg.world_preset==2||cfg.world_preset==8)&&h>=25&&climate!=2;
        if(generatorVersion>=6){sand=shore==1;rock=rock||shore==2;}
        b=y<h-2||rock?BLOCK_STONE:y==h?(climate==2?BLOCK_SNOW:sand?BLOCK_SAND:BLOCK_GRASS):(sand?BLOCK_SAND:BLOCK_DIRT);
      }else if(y>h&&y<=cfg.water_level&&cfg.world_preset!=3)b=(climate==2&&y==cfg.water_level)?BLOCK_ICE:BLOCK_WATER;
      if(b&&!put(x,y,z,b))return false;
    }
  }
  if(cfg.world_preset!=3&&generatorVersion>=2)return generateTrees(base_wx,base_wz,lo,hi,world_h,put,get);
  if(cfg.world_preset!=3){
    int wx=base_wx+3,wz=base_wz+3,h=terrainHeight(wx,wz);
    if(h>cfg.water_level+1&&h<25&&(hash2d(noiseCell(wx,8),noiseCell(wz,8),generatorVersion?fieldSeed(2001):99)&7U)==0){
      for(int y=h+1;y<=h+4;++y)if(y>=lo&&y<=hi&&!put(3,y,3,BLOCK_WOOD))return false;
      for(int y=h+3;y<=h+6;++y)if(y>=lo&&y<=hi){int r=y==h+6?1:2;
        for(int z=3-r;z<=3+r;++z)for(int x=3-r;x<=3+r;++x)if(get(x,y,z)==BLOCK_AIR&&!put(x,y,z,BLOCK_LEAVES))return false;
      }
    }
  }
  return true;
}

// Generate or load from LittleFS ONLY the single 8x8x8 sub-chunk (cx, sy, cz)
static bool loadSingleSubChunk(int cx, int sy, int cz) {
  uint8_t &lmask = getRingLoadedMask(cx, cz);
  if ((lmask >> sy) & 1U) return true;

  ChunkColumn &col = getRingColumn(cx, cz);

  if (fs_ready) {
    int32_t gx=(stream_offset_x>>3)+cx,gz=(stream_offset_z>>3)+cz;
    char path[64]; regionstore::path(path,sizeof(path),cfg.world_slot,gx,gz);
    uint8_t raw[256];int status=regionstore::scan(path,regionstore::key(gx,sy,gz),raw);
    if(status<0){platformLog("Region read failed\n");return false;}
    if(status==1){
      bool occupied=false;for(unsigned i=0;i<256;++i)if(raw[i]){occupied=true;break;}
      if(occupied){
        if(poolFreeCount()<=RESERVED_EDIT_SLOTS)return false;
        PoolSlot slot=poolTake();SubChunk* sc=&subchunk_pool[slot];memset(sc,0,sizeof(*sc));
        memcpy(sc->voxels,raw,256);subchunkRebuildPyramid(sc);
        col.slot_idx[sy]=slot;col.nonempty_mask|=1U<<sy;
      }
      lmask|=1U<<sy;return true;
    }
  }

  SubChunk staged={};
  if(!generateSubchunk(cx*8+stream_offset_x,cz*8+stream_offset_z,sy,active_world_h,
     [&](int x,int y,int z,uint8_t b){subchunkSetVoxelRaw(&staged,x,y&7,z,b);return true;},
     [&](int x,int y,int z){return subchunkGetVoxel(&staged,x,y&7,z);}))return false;
  subchunkRebuildPyramid(&staged);
  if(staged.l3){
    if(poolFreeCount()<=RESERVED_EDIT_SLOTS)return false;
    PoolSlot slot=poolTake();subchunk_pool[slot]=staged;
    col.slot_idx[sy]=slot;col.nonempty_mask|=1U<<sy;
  }

  lmask |= (1U << sy);
  return true;
}

// Find and evict the single farthest occupied sub-chunk from (pcx, psy, pcz)
// Returns true if a sub-chunk strictly farther than `min_keep_dist_sq` was evicted.
static bool evictFarthestSubChunk(int pcx, int psy, int pcz, int min_keep_dist_sq) {
  int best_dist = min_keep_dist_sq;
  int best_cx = -1, best_sy = -1, best_cz = -1;

  for (int cz = 0; cz < active_cols_xz; cz++) {
    for (int cx = 0; cx < active_cols_xz; cx++) {
      const ChunkColumn &col = getRingColumn(cx, cz);
      if (col.nonempty_mask == 0) continue;
      for (int sy = 0; sy < active_sub_y; sy++) {
        if ((col.nonempty_mask >> sy) & 1U) {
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
    return unloadSubChunk(best_cx, best_sy, best_cz);
  }
  return false;
}

// Greedy 3D Player-Centered Sub-Chunk Streamer with Emergency-Only Eviction:
// 1. Never unloads chunks proactively—keeps every loaded sub-chunk in RAM for maximum view distance.
// 2. Loads closest unloaded sub-chunks across the entire active world until pool or DRAM is nearly full.
// 3. Triggers farthest-first eviction ONLY in an emergency (pool <= RESERVED_EDIT_SLOTS or low DRAM).
static void update3DChunkStreaming(int max_loads_per_tick = 4) {
  int pcx = ((int)floorf(player.x)) >> 3;
  int psy = ((int)floorf(player.y + 1.0f)) >> 3;
  int pcz = ((int)floorf(player.z)) >> 3;

  // Emergency DRAM pressure check: if free heap drops below safety floor, evict farthest occupied sub-chunk
  if (platformFreeHeap() < EMERGENCY_FREE_HEAP_BYTES) {
    evictFarthestSubChunk(pcx, psy, pcz, -1);
    return;
  }

  for (int step = 0; step < max_loads_per_tick; step++) {
    if (platformFreeHeap() < EMERGENCY_FREE_HEAP_BYTES) break;

    int best_d2 = 0x7FFFFFFF;
    int best_cx = -1, best_sy = -1, best_cz = -1;

    for (int cz = 0; cz < active_cols_xz; cz++) {
      for (int cx = 0; cx < active_cols_xz; cx++) {
        uint8_t lmask = getRingLoadedMask(cx, cz);
        for (int sy = 0; sy < active_sub_y; sy++) {
          if (((lmask >> sy) & 1U) == 0) {
            int d2 = subchunkDistSq3D(cx, sy, cz, pcx, psy, pcz);
            if (d2 < best_d2) {
              best_d2 = d2;
              best_cx = cx;
              best_sy = sy;
              best_cz = cz;
            }
          }
        }
      }
    }

    if (best_cx < 0) break; // Every sub-chunk in the active world window is already loaded!

    // Emergency pool check: only evict the farthest sub-chunk if free slots hit the reserve floor
    int free_count = poolFreeCount();
    if (free_count <= EMERGENCY_MIN_FREE_SLOTS) {
      if (!evictFarthestSubChunk(pcx, psy, pcz, best_d2)) {
        break; // Pool is full and no loaded sub-chunk is farther than this candidate
      }
    }

    if ((step & 15)==0) platformYield();
    if (!loadSingleSubChunk(best_cx, best_sy, best_cz)) {
      // Emergency fallback if pool ran out mid-generation
      if (evictFarthestSubChunk(pcx, psy, pcz, best_d2)) {
        loadSingleSubChunk(best_cx, best_sy, best_cz);
      } else {
        break;
      }
    }
  }
}

static bool saveFullWorldStateToFlash() {
  if (!fs_ready) return false;
  for (int cz = 0; cz < active_cols_xz; cz++) {
    for (int cx = 0; cx < active_cols_xz; cx++) {
      if(!saveColumnIfDirty(cx, cz)) return false;
    }
  }

  char dir_path[16];
  snprintf(dir_path, sizeof(dir_path), "/w%u", cfg.world_slot);
  if (!platformExists(dir_path)) platformMkdir(dir_path);

  if(!regionstore::compactWorld(dir_path)) return false;
  SavedWorldMeta meta={};
  meta.magic           = WORLD_MAGIC;
  meta.terrain_preset = cfg.world_preset;
  meta.seed=worldSeed;meta.generator=generatorVersion;
  meta.world_h         = cfg.world_h;
  meta.cols_xz         = cfg.cols_xz;
  meta.base_ground     = cfg.base_ground;
  meta.water_level     = cfg.water_level;
  meta.stream_offset_x = stream_offset_x;
  meta.stream_offset_z = stream_offset_z;
  meta.px              = player.x;
  meta.py              = player.y;
  meta.pz              = player.z;
  meta.yaw             = player.yaw;
  meta.pitch           = player.pitch;

  char path[32];
  getMetaFilePath(path, sizeof(path), cfg.world_slot);
  PlatformFile f = platformOpen(path, "w");
  if (f) {
    bool ok=f.write((const uint8_t *)&meta, sizeof(meta))==sizeof(meta);
    if(!platformFinishWrite(f)||!ok)return false;
    saved_world_exists = true;
    return true;
  }
  return false;
}

static void deleteSavedWorldSlot(uint8_t slot) {
  if (!fs_ready) return;
  char dir_path[16];
  snprintf(dir_path, sizeof(dir_path), "/w%u", slot);
  if (!platformExists(dir_path)) return;

  regionstore::invalidateCache();
  platformRemoveDirectory(dir_path);
  saved_world_exists = false;
}

static void resetPoolAndGrid() {
  cfg.world_h=32;
  // Zero is auto; nonzero retains the legacy EEPROM byte and manual cap.
  const size_t reserve = EMERGENCY_FREE_HEAP_BYTES + 4096U;
  const size_t available = (size_t)platformFreeHeap() + (size_t)allocated_pool_capacity * sizeof(SubChunk);
  int limit = cfg.cols_xz * cfg.cols_xz * (cfg.world_h >> 3) + RESERVED_EDIT_SLOTS;
  if(limit > MAX_POOL_SLOTS) limit = MAX_POOL_SLOTS;
  int target = cfg.max_pool_slots ? cfg.max_pool_slots : (available > reserve ? (available-reserve)/sizeof(SubChunk) : 0);
  #ifdef ENGINE_BROWSER_LIMITS
  target = browserPoolSlots;
#endif
  if(target > limit) target=limit;
  if(subchunk_pool == nullptr || allocated_pool_capacity != target) {
    free(subchunk_pool); subchunk_pool=nullptr; allocated_pool_capacity=0;
    while(target>=16) {
      size_t bytes=(size_t)target*sizeof(SubChunk);
      if(platformFreeHeap() >= bytes+reserve) subchunk_pool=(SubChunk*)malloc(bytes);
      if(subchunk_pool) { allocated_pool_capacity=target; break; }
      target-=4;
    }
  }

  active_pool_slots = allocated_pool_capacity;
  platformLog("[Pool] %d slots, %u bytes/slot, heap %u B\n",
                active_pool_slots, (unsigned)sizeof(SubChunk), platformFreeHeap());
  if (!active_pool_slots) platformLog("[Pool] Allocation failed: insufficient heap\n");
  active_cols_xz    = cfg.cols_xz;
  active_sub_y      = cfg.world_h >> 3;
  active_world_w    = active_cols_xz * CHUNK_W;
  active_world_d    = active_cols_xz * CHUNK_W;
  active_world_h    = cfg.world_h;

  poolResetFree();
  for (int cz = 0; cz < MAX_COLS_XZ; cz++) {
    for (int cx = 0; cx < MAX_COLS_XZ; cx++) {
      world_cols[cz][cx].nonempty_mask = 0;
      world_cols[cz][cx].dirty = 0;
      col_loaded_mask[cz][cx] = 0;
      for (int sy = 0; sy < MAX_SUB_Y; sy++) {
        world_cols[cz][cx].slot_idx[sy] = INVALID_SLOT;
      }
    }
  }
}

static void initNewWorld() {
  deleteSavedWorldSlot(cfg.world_slot);
  stream_offset_x = 0;
  stream_offset_z = 0;
  ring_origin_cx  = 0;
  ring_origin_cz  = 0;

  resetPoolAndGrid();

  // Set initial player horizontal spawn at center and stream nearby 3D sub-chunks first
  player.x = active_world_w * 0.5f + 0.5f;
  player.z = active_world_d * 0.5f + 0.5f;
  player.y = (float)(terrainHeight((int)player.x,(int)player.z)+1);
  if(generatorVersion>=4&&(cfg.world_preset==7||cfg.world_preset==8)&&player.y<=cfg.water_level)player.y=cfg.water_level+1;
  player.vy = 0.0f;
  player.on_ground = true;

  // Synchronously populate initial 3D bubble around spawn (closest first)
  update3DChunkStreaming(active_cols_xz * active_cols_xz * active_sub_y);

  int sx = (int)floorf(player.x);
  int sz = (int)floorf(player.z);
  for (int y = active_world_h - 1; y >= 0; y--) {
    uint8_t b = worldGetVoxel(sx, y, sz);
    if (b != BLOCK_AIR && b != BLOCK_WATER) {
      player.y = (float)(y + 1);
      break;
    }
  }
  if(generatorVersion>=4&&player.y<=cfg.water_level&&(cfg.world_preset==7||cfg.world_preset==8))player.y=cfg.water_level+1;
  saveFullWorldStateToFlash();
}

static bool continueSavedWorld() {
  if (!fs_ready) return false;
  char path[32];
  getMetaFilePath(path, sizeof(path), cfg.world_slot);
  if (!platformExists(path)) return false;

  PlatformFile f = platformOpen(path, "r");
  if (!f) return false;
  SavedWorldMeta meta={};
  const size_t legacySize=offsetof(SavedWorldMeta,seed),size=f.size();
  bool readOK=(size==legacySize||size==sizeof(meta)) && f.read((uint8_t *)&meta,size)==size;
  f.close();
  if(!readOK)return false;
  if(size==legacySize){if(meta.magic!=LEGACY_WORLD_MAGIC)return false;meta.seed=0;meta.generator=0;}
  else if(meta.magic!=WORLD_MAGIC||meta.generator>CURRENT_GENERATOR)return false;
  if (meta.cols_xz < 4 || meta.cols_xz > MAX_COLS_XZ ||
      meta.world_h!=32 || !validPresetVersion(meta.terrain_preset,meta.generator) || meta.base_ground<3 || meta.base_ground>26 || meta.water_level>27) return false;

  worldSeed=meta.seed;generatorVersion=meta.generator;
  cfg.world_preset = meta.terrain_preset;
  cfg.world_h     = 32;
  cfg.cols_xz     = meta.cols_xz;
  cfg.base_ground = meta.base_ground;
  cfg.water_level = meta.water_level;
  saveConfig();

  stream_offset_x = meta.stream_offset_x;
  stream_offset_z = meta.stream_offset_z;
  ring_origin_cx  = 0;
  ring_origin_cz  = 0;

  resetPoolAndGrid();

  player.x     = meta.px;
  player.y     = meta.py;
  player.z     = meta.pz;
  player.yaw   = meta.yaw;
  player.pitch = meta.pitch;
  player.vy    = 0.0f;
  player.on_ground = true;

  // Synchronously stream initial 3D sub-chunk bubble around saved player position
  update3DChunkStreaming(active_cols_xz * active_cols_xz * active_sub_y);
  return true;
}

static bool shiftWorldRing(int dcx, int dcz) {
  if (dcx != 0) {
    int outgoing_cx = (dcx > 0) ? 0 : (active_cols_xz - 1);
    for(int cz=0;cz<active_cols_xz;++cz) if(!saveColumnIfDirty(outgoing_cx,cz))return false;
    for (int cz = 0; cz < active_cols_xz; cz++) {
      for (int sy = 0; sy < active_sub_y; sy++) unloadSubChunk(outgoing_cx, sy, cz);
    }
    stream_offset_x += dcx * CHUNK_W;
    ring_origin_cx = (ring_origin_cx + dcx + active_cols_xz) % active_cols_xz;
    int new_cx = (dcx > 0) ? (active_cols_xz - 1) : 0;
    for (int cz = 0; cz < active_cols_xz; cz++) {
      getRingLoadedMask(new_cx, cz) = 0;
    }
  }
  if (dcz != 0) {
    int outgoing_cz = (dcz > 0) ? 0 : (active_cols_xz - 1);
    for(int cx=0;cx<active_cols_xz;++cx) if(!saveColumnIfDirty(cx,outgoing_cz))return false;
    for (int cx = 0; cx < active_cols_xz; cx++) {
      for (int sy = 0; sy < active_sub_y; sy++) unloadSubChunk(cx, sy, outgoing_cz);
    }
    stream_offset_z += dcz * CHUNK_W;
    ring_origin_cz = (ring_origin_cz + dcz + active_cols_xz) % active_cols_xz;
    int new_cz = (dcz > 0) ? (active_cols_xz - 1) : 0;
    for (int cx = 0; cx < active_cols_xz; cx++) {
      getRingLoadedMask(cx, new_cz) = 0;
    }
  }
  return true;
}

// ============================================================================
// 6. SPECIALIZED HIERARCHICAL 3D DDA RAYCASTERS IN IRAM (H=16, H=24, H=32)
// ============================================================================
// Step 2 optimization (2D XZ Slab Inner Loop):
// Because rdy, stepY, deltaDistY, and initSideDistY are constant per scanline, the
// ray traverses horizontal Y-slabs (vy = const) from sideDistY - deltaDistY up to
// sideDistY. Inside each Y-slab, the inner loop performs a pure 2D XZ DDA (eliminating
// the 3-way X/Y/Z comparison on every step) while sampling the active sub-chunk directly.
// Return the largest proven-empty aligned XYZ cube containing this voxel.
// The existing vertical summaries encode exact occupancy at each Y level.
#ifndef LAB_COUNT
#define LAB_COUNT(i) ((void)0)
#endif
#ifndef LAB_CUBE_EXIT
#define LAB_CUBE_EXIT(...) ((void)0)
#endif
#ifndef LAB_NATIVE_SELECT
#define LAB_NATIVE_SELECT(...) ((void)0)
#define LAB_NATIVE_STEPS(...) ((void)0)
#define LAB_NATIVE_HIT(...) ((void)0)
#define LAB_SWEEP_COLUMN(...) ((void)0)
#define LAB_SWEEP_PENDING(...) ((void)0)
#define LAB_SWEEP_WORD(...) ((void)0)
#define LAB_SWEEP_PIXEL(...) ((void)0)
#define LAB_SWEEP_HIT(...) ((void)0)
#endif

static inline int hddaEmptySize(const SubChunk &sc, int x, int y, int z) {
  if (!sc.y_summary) return 8;
  LAB_COUNT(2); LAB_COUNT(4);
  if (!(sc.y4[((z >> 2) << 1) | (x >> 2)] & (0x0FU << (y & 4)))) return 4;
  LAB_COUNT(1); LAB_COUNT(4);
  if (!(sc.y2[((z >> 1) << 2) | (x >> 1)] & (0x03U << (y & 6)))) return 2;
  LAB_COUNT(0); LAB_COUNT(4);
  if (!(sc.vertical_mask[(z << 3) | x] & (1U << y))) return 1;
  return 0;
}

// V41: merged 8-cube fast path. All arithmetic is bounded 32-bit.
struct CubeExit { int count[3]; int axis; int32_t dist; };
static inline int cubeCount8(int32_t t,int32_t d,int32_t limit) {
  if(t>limit) return 0;
  int n=0;
  if(t+(d<<2)<=limit) { t+=d<<2; n+=4; }
  if(t+(d<<1)<=limit) { t+=d<<1; n+=2; }
  if(t+d<=limit) ++n;
  return n+1;
}
static inline bool cubeExit8(const int p[3],const int step[3],
    const int32_t t[3],const int32_t d[3],int budget,CubeExit &out) {
  // Reject infinity and extreme values; guarantee t + 8*d fits int32.
  for(int a=0;a<3;++a)
    if(uint32_t(t[a])>0x3fffffffU || d[a]<=0 || d[a]>0x07ffffff) return false;
  const int cx=step[0]>0?8-(p[0]&7):(p[0]&7)+1;
  const int cy=step[1]>0?8-(p[1]&7):(p[1]&7)+1;
  const int cz=step[2]>0?8-(p[2]&7):(p[2]&7)+1;
  const int32_t ex=t[0]+d[0]*(cx-1), ey=t[1]+d[1]*(cy-1), ez=t[2]+d[2]*(cz-1);
  const int axis=(ey<=ex && ey<=ez)?1:(ex<ez?0:2);
  const int32_t end=axis==1?ey:axis==0?ex:ez;
  // Y, Z, X tie priority. The exit axis count is known already.
  out.count[0]=axis==0?cx:cubeCount8(t[0],d[0],end-1);
  out.count[1]=axis==1?cy:cubeCount8(t[1],d[1],end);
  out.count[2]=axis==2?cz:cubeCount8(t[2],d[2],end-(axis==1));
  if(out.count[0]+out.count[1]+out.count[2]>budget) return false;
  out.axis=axis;out.dist=end;return true;
}
static inline int32_t cubeAdvance(int32_t t,int32_t d,int n) {
  return t+d*n; // bounded by cubeExit8 guards
}

// Advance a proven-empty cube. No voxel/slot lookup inside this loop.
// Tie priority Y, Z, X matches the original slab renderer. Count every
// boundary event so HDDA retains the classic ray-step limit.
static void hddaSkipCube(int size, int32_t &vx, int32_t &vy, int32_t &vz,
    int32_t &tx, int32_t &ty, int32_t &tz,
    int32_t dx, int32_t dy, int32_t dz, int32_t sx, int32_t sy, int32_t sz,
    int &steps, int max_steps, int &axis, int32_t &dist) {
  if(size==8) {
    const int p[3]={vx,vy,vz}, sign[3]={sx,sy,sz};
    const int32_t t[3]={tx,ty,tz}, d[3]={dx,dy,dz}; CubeExit e;
    if(cubeExit8(p,sign,t,d,max_steps-steps,e)) {
      vx+=sx*e.count[0]; vy+=sy*e.count[1]; vz+=sz*e.count[2];
      tx=cubeAdvance(tx,dx,e.count[0]); ty=cubeAdvance(ty,dy,e.count[1]); tz=cubeAdvance(tz,dz,e.count[2]);
      steps+=e.count[0]+e.count[1]+e.count[2]; axis=e.axis;dist=e.dist;return;
    }
  }
  const int mask = ~(size - 1);
  const int x0 = vx & mask, y0 = vy & mask, z0 = vz & mask;
  do {
    if (ty <= tx && ty <= tz) {
      dist = ty; ty = (ty > INT32_MAX - dy) ? INT32_MAX : ty + dy; vy += sy; axis = 1;
    } else if (tx < tz) {
      dist = tx; tx = (tx > INT32_MAX - dx) ? INT32_MAX : tx + dx; vx += sx; axis = 0;
    } else {
      dist = tz; tz = (tz > INT32_MAX - dz) ? INT32_MAX : tz + dz; vz += sz; axis = 2;
    }
    ++steps;
  } while (steps < max_steps && (vx & mask) == x0 &&
           (vy & mask) == y0 && (vz & mask) == z0);
}

#ifndef LAB_RAY_RESULT
#define LAB_RAY_RESULT(...) ((void)0)
#endif
#ifndef LAB_RAY_EVENT
#define LAB_RAY_EVENT(...) ((void)0)
#endif
// Distance fog: blend RGB565 channels toward the same sky color as a ray miss.
// Scale the fog distance with the configured traversal budget. The budget
// is a distance proxy, not a geometric clipping plane. Quantize into eight
// blend levels using comparisons (no per-hit division).
static inline uint16_t blendSkyFog(uint16_t color, int32_t t, int32_t slope) {
  const int32_t end = cfg.max_ray_steps ? cfg.max_ray_steps : 1;
  const int32_t start = end >> 2;
  const int32_t d = t >> FP_SHIFT;
  if (d <= start) return color;
  const uint16_t sky = palette_lut[0][slope > 7500 ? 24 : 25];
  if (d >= end) return sky;
  const unsigned span = (unsigned)(end - start);
  const unsigned progress = (unsigned)(d - start) << 3;
  unsigned a = 0;
  if (progress >= (span << 2)) a = 4;
  if (progress >= span * (a + 2)) a += 2;
  if (progress >= span * (a + 1)) ++a;
  const unsigned b = 8 - a;
  const unsigned r = (((color >> 11) * b + (sky >> 11) * a + 4) >> 3);
  const unsigned g = ((((color >> 5) & 63) * b + ((sky >> 5) & 63) * a + 4) >> 3);
  const unsigned bl = (((color & 31) * b + (sky & 31) * a + 4) >> 3);
  return (uint16_t)((r << 11) | (g << 5) | bl);
}
#ifndef LAB_RAY_TEXTURE
#define LAB_RAY_TEXTURE(...) ((void)0)
#endif
template <int WORLD_H_CONST, bool FOG_ENABLED>
static uint16_t ENGINE_IRAM traceRaySpecialized(
    int32_t eyeX, int32_t eyeY, int32_t eyeZ,
    int32_t rdx,  int32_t rdy,  int32_t rdz,
    int32_t stepY, int32_t deltaDistY, int32_t initSideDistY,
    int max_steps,
    RayHit *out_hit = nullptr)
{
  const int32_t stepX = (rdx >= 0) ? 1 : -1;
  const int32_t stepZ = (rdz >= 0) ? 1 : -1;

  const uint32_t absX = (uint32_t)(rdx >= 0 ? rdx : -rdx);
  const uint32_t absZ = (uint32_t)(rdz >= 0 ? rdz : -rdz);
  const bool use_hdda = (renderer_mode == 0);

  const int32_t deltaDistX = (absX < 16 || (use_hdda && absX < 512)) ? 0x07FFFFFFL : (int32_t)((1ULL << 36) / absX);
  const int32_t deltaDistZ = (absZ < 16 || (use_hdda && absZ < 512)) ? 0x07FFFFFFL : (int32_t)((1ULL << 36) / absZ);

  int32_t vx = eyeX >> FP_SHIFT;
  int32_t vy = eyeY >> FP_SHIFT;
  int32_t vz = eyeZ >> FP_SHIFT;

  const int32_t fracX = eyeX & (FP_ONE - 1);
  const int32_t fracZ = eyeZ & (FP_ONE - 1);

  int32_t sideDistX = (int32_t)(((int64_t)(stepX > 0 ? (FP_ONE - fracX) : fracX) * deltaDistX) >> FP_SHIFT);
  int32_t sideDistY = initSideDistY;
  int32_t sideDistZ = (int32_t)(((int64_t)(stepZ > 0 ? (FP_ONE - fracZ) : fracZ) * deltaDistZ) >> FP_SHIFT);

  const uint32_t boundW = (uint32_t)active_world_w;
  const uint32_t boundD = (uint32_t)active_world_d;

  int hit_axis = 0;
  int32_t dist_fp = 0;
  int steps_used = 0;

  const int ylo = (!out_hit && stepY<0) ? render_ylo : 0;
  const int yhi = (!out_hit && stepY>0) ? render_yhi : WORLD_H_CONST-1;
  LAB_RAY_EVENT(0, vx, vy, vz, 0, 0);
  // Outer loop: advance one horizontal Y-layer (vy = const) at a time
  while (steps_used < max_steps &&
         (uint32_t)(vy-ylo) <= (uint32_t)(yhi-ylo) &&
         (uint32_t)vx < boundW &&
         (uint32_t)vz < boundD)
  {
    const int sy = vy >> 3;
    const int ly = vy & 7;
    const int32_t t_slab_end = sideDistY;

    // Inner loop: pure 2D XZ DDA inside fixed Y-slab (no Y comparisons!)
    while (steps_used < max_steps) {
      const int cx = vx >> 3;
      const int cz = vz >> 3;
      const ChunkColumn &col = getRingColumn(cx, cz);

      if (use_hdda) {
        LAB_COUNT(3);
        const int size = ((col.nonempty_mask >> sy) & 1U)
            ? hddaEmptySize(subchunk_pool[col.slot_idx[sy]], vx & 7, ly, vz & 7) : 8;
        PROF(if(!out_hit) {++prof.visits; ++prof.size[size];});
        if (sweep_diagnostics && !out_hit) ++sweep_stats.chunk_tests;
        LAB_RAY_EVENT(1, vx, vy, vz, dist_fp, size);
        if (size) {
          const int before = steps_used;
#ifdef ENGINE_BROWSER_LIMITS
          const int oldX=vx,oldY=vy,oldZ=vz;
#endif
          hddaSkipCube(size, vx, vy, vz, sideDistX, sideDistY, sideDistZ,
                       deltaDistX, deltaDistY, deltaDistZ, stepX, stepY, stepZ,
                       steps_used, max_steps, hit_axis, dist_fp);
          PROF(if(!out_hit) prof.iterativeEvents+=steps_used-before);
          if (sweep_diagnostics && !out_hit) {
            if (size > 1) ++sweep_stats.chunk_rejects;
            sweep_stats.skipped_cells += steps_used - before;
          }
          LAB_COUNT(7);
          LAB_CUBE_EXIT(size,oldX,oldY,oldZ,vx,vy,vz);
          LAB_RAY_EVENT(2, vx, vy, vz, dist_fp, size);
          goto next_hdda_region;
        }
        if (sweep_diagnostics && !out_hit) ++sweep_stats.fine_cells;
      }

      if (((col.nonempty_mask >> sy) & 1U) == 0) {
        // Fast 8x8 2D macro-skip across empty sub-chunk within current Y-slab
        while ((vx >> 3) == cx && (vz >> 3) == cz) {
          if (sideDistX < sideDistZ) {
            if (sideDistX >= t_slab_end) goto advance_y_slab;
            dist_fp = sideDistX; sideDistX += deltaDistX; vx += stepX; hit_axis = 0;
          } else {
            if (sideDistZ >= t_slab_end) goto advance_y_slab;
            dist_fp = sideDistZ; sideDistZ += deltaDistZ; vz += stepZ; hit_axis = 2;
          }
          if ((uint32_t)vx >= boundW || (uint32_t)vz >= boundD) goto ray_miss;
          steps_used++;
        }
        continue;
      }

      const SubChunk *sc = &subchunk_pool[col.slot_idx[sy]];
      LAB_COUNT(5);
      const uint8_t block = subchunkGetVoxel(sc, vx & 7, ly, vz & 7);

      if (block != BLOCK_AIR) {
        LAB_RAY_EVENT(3, vx, vy, vz, dist_fp, block);
        LAB_RAY_RESULT(steps_used, hit_axis);
        PROF(if(!out_hit) ++prof.hits);
        if (out_hit) {
          out_hit->hit      = true;
          out_hit->block_id = block;
          out_hit->vx       = (int16_t)vx;
          out_hit->vy       = (int16_t)vy;
          out_hit->vz       = (int16_t)vz;
          out_hit->nx       = (hit_axis == 0) ? (int8_t)(-stepX) : 0;
          out_hit->ny       = (hit_axis == 1) ? (int8_t)(-stepY) : 0;
          out_hit->nz       = (hit_axis == 2) ? (int8_t)(-stepZ) : 0;
        }

        int32_t u_fp = 0, v_fp = 0;
        if (hit_axis == 0) {
          u_fp = eyeZ + (int32_t)(((int64_t)dist_fp * rdz) >> 16);
          v_fp = eyeY + (int32_t)(((int64_t)dist_fp * rdy) >> 16);
        } else if (hit_axis == 1) {
          u_fp = eyeX + (int32_t)(((int64_t)dist_fp * rdx) >> 16);
          v_fp = eyeZ + (int32_t)(((int64_t)dist_fp * rdz) >> 16);
        } else {
          u_fp = eyeX + (int32_t)(((int64_t)dist_fp * rdx) >> 16);
          v_fp = eyeY + (int32_t)(((int64_t)dist_fp * rdy) >> 16);
        }

        const uint8_t tex_u = (uint8_t)((u_fp >> (FP_SHIFT - 4)) & 15);
        const uint8_t tex_v = (uint8_t)(15 - ((v_fp >> (FP_SHIFT - 4)) & 15));
        uint8_t pal_idx;
        if (hit_axis == 1 && stepY < 0) {
          pal_idx = top_atlas[block][(tex_v << 4) | tex_u];
        } else {
          pal_idx = tex_atlas[block][(tex_v << 4) | tex_u];
        }

        uint8_t shade = (hit_axis == 1) ? (stepY < 0 ? 0 : 3) : (hit_axis == 0 ? 1 : 2);
        LAB_RAY_TEXTURE(pal_idx);
        const uint16_t color = palette_lut[shade][pal_idx];
        return FOG_ENABLED ? blendSkyFog(color, dist_fp, rdy) : color;
      }

      // Advance 1 step in 2D XZ until next crossing hits the Y-slab ceiling/floor
      if (sideDistX < sideDistZ) {
        if (sideDistX >= t_slab_end) break;
        dist_fp = sideDistX; sideDistX += deltaDistX; vx += stepX; hit_axis = 0;
      } else {
        if (sideDistZ >= t_slab_end) break;
        dist_fp = sideDistZ; sideDistZ += deltaDistZ; vz += stepZ; hit_axis = 2;
      }
      if ((uint32_t)vx >= boundW || (uint32_t)vz >= boundD) goto ray_miss;
      steps_used++;
    }

  advance_y_slab:
    dist_fp = sideDistY;
    sideDistY += deltaDistY;
    vy += stepY;
    hit_axis = 1;
    steps_used++;
  next_hdda_region:;
  }

ray_miss:
  LAB_RAY_EVENT(4, vx, vy, vz, dist_fp, 0);
  LAB_RAY_RESULT(steps_used, hit_axis);
  if (out_hit) {
    out_hit->hit = false;
    out_hit->block_id = BLOCK_AIR;
  }

  return (rdy > 7500) ? palette_lut[0][24] : palette_lut[0][25];
}

static uint16_t traceCrosshairRay(
    int32_t eyeX, int32_t eyeY, int32_t eyeZ,
    int32_t rdx,  int32_t rdy,  int32_t rdz,
    RayHit *out_hit)
{
  const int32_t stepY = (rdy >= 0) ? 1 : -1;
  const uint32_t absY = (uint32_t)(rdy >= 0 ? rdy : -rdy);
  const bool use_hdda = (renderer_mode == 0);
  const int32_t deltaDistY = (absY < 16 || (use_hdda && absY < 512)) ? 0x07FFFFFFL : (int32_t)((1ULL << 36) / absY);
  const int32_t fracY = eyeY & (FP_ONE - 1);
  const int32_t initSideDistY = (int32_t)(((int64_t)(stepY > 0 ? (FP_ONE - fracY) : fracY) * deltaDistY) >> FP_SHIFT);

  if (cfg.world_h == 16) {
    return cfg.fog_enabled
      ? traceRaySpecialized<16, true>(eyeX, eyeY, eyeZ, rdx, rdy, rdz, stepY, deltaDistY, initSideDistY, cfg.max_ray_steps, out_hit)
      : traceRaySpecialized<16, false>(eyeX, eyeY, eyeZ, rdx, rdy, rdz, stepY, deltaDistY, initSideDistY, cfg.max_ray_steps, out_hit);
  } else if (cfg.world_h == 24) {
    return cfg.fog_enabled
      ? traceRaySpecialized<24, true>(eyeX, eyeY, eyeZ, rdx, rdy, rdz, stepY, deltaDistY, initSideDistY, cfg.max_ray_steps, out_hit)
      : traceRaySpecialized<24, false>(eyeX, eyeY, eyeZ, rdx, rdy, rdz, stepY, deltaDistY, initSideDistY, cfg.max_ray_steps, out_hit);
  } else {
    return cfg.fog_enabled
      ? traceRaySpecialized<32, true>(eyeX, eyeY, eyeZ, rdx, rdy, rdz, stepY, deltaDistY, initSideDistY, cfg.max_ray_steps, out_hit)
      : traceRaySpecialized<32, false>(eyeX, eyeY, eyeZ, rdx, rdy, rdz, stepY, deltaDistY, initSideDistY, cfg.max_ray_steps, out_hit);
  }
}

template <int WORLD_H_CONST, bool FOG_ENABLED>
static void ENGINE_IRAM renderStripsSpecialized(
    int32_t eyeX, int32_t eyeY, int32_t eyeZ,
    int32_t fwdX, int32_t fwdY, int32_t fwdZ,
    int32_t rightStepX, int32_t rightStepZ,
    int32_t upStepX, int32_t upStepY, int32_t upStepZ,
    int max_steps, bool draw_xhair, bool interlaced, uint8_t field_phase)
{
  const int y_step = interlaced ? 2 : 1;
  const int y_start = interlaced ? (field_phase & 1) : 0;
  const int32_t fracY = eyeY & (FP_ONE - 1);

  platformBeginPixels();
  for (int strip_y = y_start; strip_y < VIEW_H; strip_y += y_step) {
    uint16_t *dst = strip_buf;

    int py = strip_y;
    int32_t ny = (VIEW_H / 2) - py;

    int32_t rdx = fwdX + ny * upStepX - (SCREEN_W / 2) * rightStepX;
    int32_t rdy = fwdY + ny * upStepY;
    int32_t rdz = fwdZ + ny * upStepZ - (SCREEN_W / 2) * rightStepZ;

    // Every ray in this row shares the same Y direction (no camera roll).
    const int eyeCellY=eyeY>>FP_SHIFT;
    const int rowLo=rdy<0?render_ylo:0;
    const int rowHi=rdy>=0?render_yhi:WORLD_H_CONST-1;
    PROF(++prof.rows);
    if((unsigned)(eyeCellY-rowLo)>(unsigned)(rowHi-rowLo)) {
      PROF(++prof.rejectedRows);
      const uint16_t sky=rdy>7500?palette_lut[0][24]:palette_lut[0][25];
      for(int px=0;px<SCREEN_W;++px) *dst++=sky;
    } else {
    // Shared Y-axis DDA setup computed once per scanline (saves 127 64-bit divisions per row)
    const int32_t stepY = (rdy >= 0) ? 1 : -1;
    const uint32_t absY = (uint32_t)(rdy >= 0 ? rdy : -rdy);
    const bool use_hdda = (renderer_mode == 0);
    const int32_t deltaDistY = (absY < 16 || (use_hdda && absY < 512)) ? 0x07FFFFFFL : (int32_t)((1ULL << 36) / absY);
    const int32_t initSideDistY = (int32_t)(((int64_t)(stepY > 0 ? (FP_ONE - fracY) : fracY) * deltaDistY) >> FP_SHIFT);

    PROF(prof.rays+=SCREEN_W);
    for (int px = 0; px < SCREEN_W; px++) {
      *dst++ = traceRaySpecialized<WORLD_H_CONST, FOG_ENABLED>(
          eyeX, eyeY, eyeZ, rdx, rdy, rdz, stepY, deltaDistY, initSideDistY, max_steps, nullptr);
      rdx += rightStepX;
      rdz += rightStepZ;
    }
    }

    if (draw_xhair) {
      if (strip_y == (VIEW_H / 2)) {
        for (int dx = -3; dx <= 3; dx++) {
          strip_buf[(SCREEN_W / 2) + dx] = 0xFFFF;
        }
      } else if (strip_y >= (VIEW_H / 2 - 3) && strip_y <= (VIEW_H / 2 + 3)) {
        strip_buf[SCREEN_W / 2] = 0xFFFF;
      }
    }

    platformPixels(0, strip_y, SCREEN_W, 1, strip_buf);
    if ((strip_y & 7) == 0) platformYield();
  }
  platformEndPixels();
}


// ============================================================================
// Experimental fixed-point vertical sweep. Q12.20 positions/depth,
// Q16.16 directions. One XZ DDA per screen column.
// Intersect each unresolved ray's Y interval with a 32-bit occupancy mask.
// No floating point or division in the inner traversal loop.
// ============================================================================
static int32_t sweep_slope[VIEW_H];
static uint32_t sweep_inv_slope[VIEW_H]; // unsigned Q16.16 reciprocal

static inline uint32_t sweepOccupancy(const ChunkColumn &col, int lx, int lz) {
  uint32_t mask = 0;
  uint32_t resident = col.nonempty_mask;
  while (resident) {
    const int sy = __builtin_ctz(resident);
    resident &= resident - 1;
    const SubChunk *sc = &subchunk_pool[col.slot_idx[sy]];
    mask |= (uint32_t)sc->vertical_mask[(lz << 3) | lx] << (sy * 8);
  }
  return mask;
}

// Inclusive bit interval, clipped to the 32-bit world column.
static inline uint32_t sweepRange(int lo, int hi) {
  if (lo > hi || hi < 0 || lo > 31) return 0;
  if (lo < 0) lo = 0;
  if (hi > 31) hi = 31;
  return (~0U << lo) & (~0U >> (31 - hi));
}

// V48: normalized reciprocal lower bounds, 128 buckets in flash (512 bytes).
// For normalized n in [2^31,2^32), seed = floor(2^62 / bucket_upper).
#if FAST_SWEEP_RECIPROCAL == 2
static const uint32_t reciprocalSeed[128] ENGINE_FLASH = {
  0x7f01fc07U, 0x7e07e07eU, 0x7d119679U, 0x7c1f07c1U, 0x7b301eccU, 0x7a44c6afU, 0x795ceb24U, 0x78787878U,
  0x77975b8fU, 0x76b981daU, 0x75ded952U, 0x75075075U, 0x7432d63dU, 0x73615a24U, 0x7292cc15U, 0x71c71c71U,
  0x70fe3c07U, 0x70381c0eU, 0x6f74ae26U, 0x6eb3e453U, 0x6df5b0f7U, 0x6d3a06d3U, 0x6c80d901U, 0x6bca1af2U,
  0x6b15c06bU, 0x6a63bd81U, 0x69b4069bU, 0x69069069U, 0x685b4fe5U, 0x67b23a54U, 0x670b453bU, 0x66666666U,
  0x65c393e0U, 0x6522c3f3U, 0x6483ed27U, 0x63e7063eU, 0x634c0634U, 0x62b2e43dU, 0x621b97c2U, 0x61861861U,
  0x60f25deaU, 0x60606060U, 0x5fd017f4U, 0x5f417d05U, 0x5eb48823U, 0x5e293205U, 0x5d9f7390U, 0x5d1745d1U,
  0x5c90a1fdU, 0x5c0b8170U, 0x5b87ddadU, 0x5b05b05bU, 0x5a84f345U, 0x5a05a05aU, 0x5987b1a9U, 0x590b2164U,
  0x588fe9dcU, 0x58160581U, 0x579d6ee3U, 0x572620aeU, 0x56b015acU, 0x563b48c2U, 0x55c7b4f1U, 0x55555555U,
  0x54e42523U, 0x54741fabU, 0x54054054U, 0x5397829cU, 0x532ae21cU, 0x52bf5a81U, 0x5254e78eU, 0x51eb851eU,
  0x51832f1fU, 0x511be195U, 0x50b59897U, 0x50505050U, 0x4fec04feU, 0x4f88b2f3U, 0x4f265691U, 0x4ec4ec4eU,
  0x4e6470b0U, 0x4e04e04eU, 0x4da637cfU, 0x4d4873ecU, 0x4ceb916dU, 0x4c8f8d28U, 0x4c346404U, 0x4bda12f6U,
  0x4b809701U, 0x4b27ed36U, 0x4ad012b4U, 0x4a7904a7U, 0x4a22c04aU, 0x49cd42e2U, 0x497889c2U, 0x49249249U,
  0x48d159e2U, 0x487ede04U, 0x482d1c31U, 0x47dc11f7U, 0x478bbcecU, 0x473c1ab6U, 0x46ed2901U, 0x469ee584U,
  0x46514e02U, 0x46046046U, 0x45b81a25U, 0x456c797dU, 0x45217c38U, 0x44d72044U, 0x448d639dU, 0x44444444U,
  0x43fbc043U, 0x43b3d5afU, 0x436c82a2U, 0x4325c53eU, 0x42df9bb0U, 0x429a0429U, 0x4254fce4U, 0x42108421U,
  0x41cc9829U, 0x4189374bU, 0x41465fdfU, 0x41041041U, 0x40c246d4U, 0x40810204U, 0x40404040U, 0x40000000U
};

static inline uint32_t reciprocalRefine(uint32_t n, uint32_t r) {
  // Round the product UP so the Newton update remains a lower bound.
  const uint32_t product = (uint32_t)(((uint64_t)n*r + 0x7fffffffULL) >> 31);
  const uint32_t error = 0x80000000U - product;
  return r + (uint32_t)(((uint64_t)r*error) >> 31);
}

static inline uint32_t reciprocalNoDiv(uint32_t a) {
  // Caller guarantees 65 <= a <= 2^31; shift is 0..25.
  const unsigned shift = __builtin_clz(a);
  const uint32_t n = a << shift;
  uint32_t r = platformReadWord(&reciprocalSeed[(n >> 24) - 128]);
  r = reciprocalRefine(n,r);
  r = reciprocalRefine(n,r);
  uint32_t q = r >> (26-shift);
  // q is a lower bound. Correct the residual exactly, without division.
  uint64_t residual = (1ULL << 36) - (uint64_t)q*a;
  while(residual >= a) { residual -= a; ++q; }
  return q;
}
#endif

// Exact floor(2^36 / a), with saturation.
// The unsigned remainder is always < a <= 2^31, so doubling cannot overflow.
static inline int32_t sweepDelta(int32_t d) {
  const uint32_t a = d < 0 ? 0U - uint32_t(d) : uint32_t(d);
  if (a <= 64U) return 0x3fffffff;
#if FAST_SWEEP_RECIPROCAL == 2
  return (int32_t)reciprocalNoDiv(a);
#elif FAST_SWEEP_RECIPROCAL == 1
  uint32_t q = 0x80000000U / a;
  uint32_t r = 0x80000000U - q*a;
  // Extend the quotient of 2^31 by five bits. Unroll to remove loop overhead.
  #define RECIP_BIT() do { r <<= 1; q <<= 1; if(r >= a) { r -= a; ++q; } } while(0)
  RECIP_BIT(); RECIP_BIT(); RECIP_BIT(); RECIP_BIT(); RECIP_BIT();
  #undef RECIP_BIT
  return (int32_t)q;
#else
  const uint64_t q = (1ULL << 36) / a;
  return (int32_t)q;
#endif
}

static inline uint16_t sweepShade(uint8_t block, int axis, int32_t slope,
                                  int32_t t, int32_t u, int32_t v, bool fog) {
  const int tu = (u >> (FP_SHIFT - 4)) & 15;
  const int tv = 15 - ((v >> (FP_SHIFT - 4)) & 15);
  const bool top = axis == 1 && slope < 0;
  const uint8_t pal = (top ? top_atlas : tex_atlas)[block][(tv << 4) | tu];
  int shade = axis == 1 ? (top ? 0 : 3) : (axis == 0 ? 1 : 2);
  const uint16_t color = palette_lut[shade][pal];
  return fog ? blendSkyFog(color, t, slope) : color;
}

// Saturating advance of a boundary event sequence. No signed overflow.
static inline int32_t sweepAdvance(int32_t t, int32_t delta, int n) {
  const int64_t v = (int64_t)t + (int64_t)delta*n;
  return v >= 0x3fffffff ? 0x3fffffff : (int32_t)v;
}

static inline uint32_t sweepChunkY(const ChunkColumn &col, int size, int lx, int lz) {
  uint32_t mask = 0, bits = col.nonempty_mask;
  while (bits) {
    int sy = __builtin_ctz(bits); bits &= bits-1;
    const SubChunk &sc = subchunk_pool[col.slot_idx[sy]];
    const uint8_t summary = size == 8 ? sc.y_summary : size == 4 ? sc.y4[(lz >> 2)*2 + (lx >> 2)] : sc.y2[(lz >> 1)*4 + (lx >> 1)];
    mask |= (uint32_t)summary << (sy*8);
  }
  return mask;
}

static void sweepColumn(int32_t ox, int32_t oy, int32_t oz,
                        int32_t dx, int32_t dz, int32_t slope_step,
                        uint16_t *dst, int max_steps, bool fog) {
  uint32_t pending[(VIEW_H + 31) / 32] = {};
  int remaining = VIEW_H;
  for (int py = 0; py < VIEW_H; ++py) {
    pending[py >> 5] |= 1U << (py & 31);
    dst[py] = sweep_slope[py] > 7500 ? palette_lut[0][24] : palette_lut[0][25];
  }
  int vx = ox >> FP_SHIFT, vz = oz >> FP_SHIFT;
  const int ey = oy >> FP_SHIFT;
  if ((unsigned)ey >= (unsigned)active_world_h) return;
  const int sx = dx >= 0 ? 1 : -1, sz = dz >= 0 ? 1 : -1;
  const int32_t ddx = sweepDelta(dx), ddz = sweepDelta(dz);
  const int32_t fx = ox & (FP_ONE - 1), fz = oz & (FP_ONE - 1);
  int32_t tx = !dx ? 0x3fffffff : (int32_t)(((int64_t)(sx > 0 ? FP_ONE-fx : fx)*ddx)>>FP_SHIFT);
  int32_t tz = !dz ? 0x3fffffff : (int32_t)(((int64_t)(sz > 0 ? FP_ONE-fz : fz)*ddz)>>FP_SHIFT);
  int32_t enter = 0;
  int axis = 0;
  const int64_t eye36 = (int64_t)oy * 65536;
  const int64_t ceiling36 = (int64_t)active_world_h << 36;
  const int64_t floor36 = 0;
  int first = 0, last = VIEW_H - 1;
  const int32_t depthLimit = max_steps * FP_ONE;
  int cachedX[3] = {-1,-1,-1}, cachedZ[3] = {-1,-1,-1};
  while (enter < depthLimit && remaining &&
       (unsigned)vx < (unsigned)active_world_w &&
       (unsigned)vz < (unsigned)active_world_d) {
    const int32_t next = tx < tz ? tx : tz;
    const int32_t exit = next > depthLimit ? depthLimit : next;
    if (exit > enter) {
      // Slopes decrease monotonically down the screen. Retire only rays
      // already outside the finite world at the ENTRY of this slab, so
      // intersections in the preceding slab cannot be lost.
      // The eye starts inside the world; an escaped ray cannot re-enter.
      if (enter > 0) {
        while (first <= last) {
          const uint32_t bit = 1U << (first & 31);
          uint32_t &word = pending[first >> 5];
          if (word & bit) {
            const int32_t slope = sweep_slope[first];
            if (slope <= 0 || eye36 + (int64_t)slope * enter < ceiling36) break;
            word &= ~bit;
            --remaining;
          }
          ++first;
        }
        while (last >= first) {
          const uint32_t bit = 1U << (last & 31);
          uint32_t &word = pending[last >> 5];
          if (word & bit) {
            const int32_t slope = sweep_slope[last];
            if (slope >= 0 || eye36 + (int64_t)slope * enter > floor36) break;
            word &= ~bit;
            --remaining;
          }
          --last;
        }
        if (!remaining) break;
      }
      const ChunkColumn &col = getRingColumn(vx >> 3, vz >> 3);
      {
        bool jumped = false;
        constexpr int levels = 3;
        for (int level = 0; level < levels; ++level) {
          const int shift = 3-level, size = 1 << shift;
          const int cx = vx >> shift, cz = vz >> shift;
          if (cx == cachedX[level] && cz == cachedZ[level]) continue;
          cachedX[level] = cx; cachedZ[level] = cz;
          LAB_SWEEP_PENDING(pending,3-level,1);
          if(level)LAB_SWEEP_PENDING(pending,4,1);
          const uint32_t chunkY = sweepChunkY(col,size,vx&7,vz&7);
          if (sweep_diagnostics) ++sweep_stats.chunk_tests;
          const int nx = sx > 0 ? size-(vx&(size-1)) : (vx&(size-1))+1;
          const int nz = sz > 0 ? size-(vz&(size-1)) : (vz&(size-1))+1;
          const int32_t bx = sweepAdvance(tx,ddx,nx-1);
          const int32_t bz = sweepAdvance(tz,ddz,nz-1);
          const bool xWins = bx < bz;
          const int32_t boundary = xWins ? bx : bz;
          const int32_t end = boundary < depthLimit ? boundary : depthLimit;
          bool reject = !chunkY;
          if (!reject) {
            const int64_t lowA = eye36 + (int64_t)sweep_slope[last]*enter;
            const int64_t lowB = eye36 + (int64_t)sweep_slope[last]*end;
            const int64_t highA = eye36 + (int64_t)sweep_slope[first]*enter;
            const int64_t highB = eye36 + (int64_t)sweep_slope[first]*end;
            const int lo = (int)(((lowA < lowB ? lowA : lowB)-1)>>36);
            const int hi = (int)((highA > highB ? highA : highB)>>36);
            reject = !(chunkY & sweepRange(lo,hi));
          }
          if (!reject) continue;
          if (sweep_diagnostics) ++sweep_stats.chunk_rejects;
          LAB_SWEEP_PENDING(pending,7,1);
          if (boundary >= depthLimit) return;
          int ax = 0, az = 0;
          if (xWins) {
            ax = nx;
            if (tz <= boundary) az = 1 + (boundary-tz)/ddz;
          } else {
            az = nz;
            if (tx < boundary) ax = 1 + (boundary-1-tx)/ddx;
          }
          LAB_SWEEP_PENDING(pending,6,1);LAB_SWEEP_PENDING(pending,-1,ax+az);
          if (sweep_diagnostics) sweep_stats.skipped_cells += ax + az;
          vx += sx*ax; vz += sz*az;
          tx = sweepAdvance(tx,ddx,ax); tz = sweepAdvance(tz,ddz,az);
          enter = boundary; axis = xWins ? 0 : 2;
          jumped = true;
          break;
        }
        if (jumped) continue;
      }
      if (sweep_diagnostics) ++sweep_stats.fine_cells;
      LAB_SWEEP_PENDING(pending,12,1);
      const uint32_t occ = sweepOccupancy(col, vx & 7, vz & 7);
      if (occ) {
        // Exact Q36 endpoint numerators. Linear across screen rows.
        const int64_t baseA = eye36 + (int64_t)sweep_slope[0]*enter;
        const int64_t baseB = eye36 + (int64_t)sweep_slope[0]*exit;
        const int64_t stepA = (int64_t)slope_step*enter;
        const int64_t stepB = (int64_t)slope_step*exit;
        const int32_t sideU = axis == 0 ? oz + (int32_t)(((int64_t)dz*enter)>>16)
                                       : ox + (int32_t)(((int64_t)dx*enter)>>16);
        for (int word = first >> 5; word <= (last >> 5); ++word) {
          uint32_t candidates = pending[word];
          if (!candidates) continue;
          // All ray endpoints in this word lie between its extreme slopes.
          // Reject the entire packet if its conservative Y envelope is empty.
          const int lo_py = word*32 + __builtin_ctz(candidates);
          const int hi_py = word*32 + 31 - __builtin_clz(candidates);
          int prev = lo_py;
          int64_t ya = baseA - stepA*prev, yb = baseB - stepB*prev;
          const int64_t endA = ya - stepA*(hi_py-lo_py);
          const int64_t endB = yb - stepB*(hi_py-lo_py);
          const int lowY = (int)(((endA < endB ? endA : endB)-1) >> 36);
          const int highY = (int)((ya > yb ? ya : yb) >> 36);
          LAB_SWEEP_WORD(word,candidates,10,1);
          if (sweep_diagnostics) ++sweep_stats.packet_tests;
          if (!(occ & sweepRange(lowY, highY))) {
            LAB_SWEEP_WORD(word,candidates,11,1);
            if (sweep_diagnostics) ++sweep_stats.packet_rejects;
            continue;
          }
          if (sweep_diagnostics) sweep_stats.pixel_tests += __builtin_popcount(candidates);
          while (candidates) {
            const int bit = __builtin_ctz(candidates);
            candidates &= candidates-1;
            const int py = word*32+bit, gap = py-prev;
            ya -= stepA*gap; yb -= stepB*gap; prev = py;
            const int32_t slope = sweep_slope[py];
            // Half-open depth slab [enter,exit). Falling rays at an exact
            // entry boundary enter the lower voxel, except at the eye.
            const int a = (int)((ya - (slope < 0 && enter > 0 ? 1 : 0)) >> 36);
            const int b = (int)((yb - (slope > 0 ? 1 : 0)) >> 36);
            LAB_SWEEP_PIXEL(py,0,1);
            const uint32_t hit = occ & (slope < 0 ? sweepRange(b,a) : sweepRange(a,b));
            if (!hit) continue;
            const int vy = slope < 0 ? 31-__builtin_clz(hit) : __builtin_ctz(hit);
            int hitAxis = axis;
            int32_t t = enter, u = sideU, v = (int32_t)(ya >> 16);
            if (vy != a) {
              if (!slope) continue;
              const int32_t boundary = (vy + (slope < 0 ? 1 : 0))*FP_ONE;
              const uint32_t distance = slope < 0 ? oy-boundary : boundary-oy;
              const uint64_t tt = ((uint64_t)distance*sweep_inv_slope[py]) >> 16;
              if (tt >= (uint32_t)exit) continue;
              t = tt < (uint32_t)enter ? enter : (int32_t)tt;
              hitAxis = 1;
              u = ox + (int32_t)(((int64_t)dx*t)>>16);
              v = oz + (int32_t)(((int64_t)dz*t)>>16);
            }
            const SubChunk *sc = &subchunk_pool[col.slot_idx[vy>>3]];
            const uint8_t block = subchunkGetVoxel(sc,vx&7,vy&7,vz&7);
            LAB_SWEEP_PIXEL(py,5,1);LAB_SWEEP_HIT(py,block,hitAxis,slope,t,u,v,dx,dz);
            dst[py] = sweepShade(block,hitAxis,slope,t,u,v,fog);
            pending[word] &= ~(1U<<bit);
            --remaining;
          }
        }
      }
    }
    if (exit >= depthLimit) break;
    LAB_SWEEP_PENDING(pending,-1,1);
    enter = exit;
    if (tx < tz) { tx = tx > 0x3fffffff-ddx ? 0x3fffffff : tx+ddx; vx += sx; axis=0; }
    else         { tz = tz > 0x3fffffff-ddz ? 0x3fffffff : tz+ddz; vz += sz; axis=2; }
  }
}

static void renderVerticalSweep(int32_t ex, int32_t ey, int32_t ez, float cy, float sy,
                                float pitch, float fov, float aspect) {
  static_assert(VIEW_H <= SCREEN_W * STRIP_LINES, "Column must fit strip buffer");
  const int32_t slope_step = (int32_t)(2.0f*fov/VIEW_H*65536.0f + 0.5f);
  const int32_t slope0 = (int32_t)(tanf(pitch)*65536.0f) + (VIEW_H/2)*slope_step;
  for (int y=0; y<VIEW_H; ++y) {
    const int32_t d = slope0-y*slope_step;
    sweep_slope[y] = d;
    const uint32_t a = d < 0 ? -d : d;
    sweep_inv_slope[y] = a > 1 ? (uint32_t)((1ULL<<32)/a) : (a ? 0xffffffffU : 0);
  }
  const int step = cfg.interlaced_lcd ? 2 : 1;
  const int start = cfg.interlaced_lcd ? (lcd_interlace_phase & 1) : 0;
  const int32_t rightX = (int32_t)(-sy*2.0f*fov*aspect/SCREEN_W*65536.0f);
  const int32_t rightZ = (int32_t)( cy*2.0f*fov*aspect/SCREEN_W*65536.0f);
  int32_t dx = (int32_t)(cy*65536.0f)+(start-SCREEN_W/2)*rightX;
  int32_t dz = (int32_t)(sy*65536.0f)+(start-SCREEN_W/2)*rightZ;
  platformBeginPixels();
  for (int x=start; x<SCREEN_W; x+=step,dx+=rightX*step,dz+=rightZ*step) {
    LAB_SWEEP_COLUMN(x);
    sweepColumn(ex,ey,ez,dx,dz,slope_step,strip_buf,cfg.max_ray_steps,cfg.fog_enabled);
    if (cfg.show_crosshair) {
      if (x == SCREEN_W/2) {
        for (int y=VIEW_H/2-3; y<=VIEW_H/2+3; ++y) strip_buf[y]=0xFFFF;
      } else if (abs(x-SCREEN_W/2)<=3) strip_buf[VIEW_H/2]=0xFFFF;
    }
    platformPixels(x,0,1,VIEW_H,strip_buf);
    if (((x-start)&7)==0) platformYield();
  }
  platformEndPixels();
}


// V42: one resizable workspace shared by both Plane Sweep specializations.
// Only the main loop owns this buffer; WebSocket callbacks never resize it.
struct PlaneLane {
  int32_t tm,tn,ty,dm,dn,t;
  int16_t n,y;
  int8_t sn;
  uint8_t axis,steps,resume;
};
static_assert(sizeof(PlaneLane)==32, "unexpected lane layout");
static_assert(MAX_COLS_XZ*CHUNK_W<32767 && MAX_SUB_Y*8<32767, "lane coordinates exceed range");
static PlaneLane *plane_lanes=nullptr;
static unsigned plane_lane_capacity=0;

static void releasePlaneLanes() {
  if(!plane_lanes) return;
  delete[] plane_lanes;
  plane_lanes=nullptr;
  plane_lane_capacity=0;
}

static bool preparePlaneLanes(unsigned width) {
  if(plane_lanes && plane_lane_capacity==width) return true;
  if(!validPlaneWidth(width)) return false;
  // Release first: resizing must not require two simultaneous allocations.
  releasePlaneLanes();
  plane_lanes=new(std::nothrow) PlaneLane[width];
  if(!plane_lanes) return false;
  plane_lane_capacity=width;
  return true;
}

// V25: packets split into X+/X-/Z+/Z- groups. Each group shares its
// dominant voxel coordinate; minor-axis boundary events retain DDA ordering.
// Event IDs: 0=major, 1=Y, 2=minor, 3=no finite event.
// Ties must remain Y, Z, X in world coordinates.
static inline uint8_t planeSelectAxis(int32_t tm,int32_t tn,int32_t ty,bool xm) {
  const bool minor=xm ? tn<=tm : tn<tm;
  const int32_t h=minor?tn:tm;
  const bool vertical=ty<=h;
  const int32_t nearest=vertical?ty:h;
  return nearest==INT32_MAX?3:(vertical?1:(minor?2:0));
}

template<bool Jump>
static void PLANE_ATTR renderPlaneSweep(int32_t ox,int32_t oy,int32_t oz,
    int32_t fx,int32_t fy,int32_t fz,int32_t rx,int32_t rz,
    int32_t ux,int32_t uy,int32_t uz) {
  const int width=plane_width;
  PlaneLane *lanes=plane_lanes;
  if(!lanes || plane_lane_capacity!=(unsigned)width) {bench_render_failed=true; return;}
  static_assert(MAX_COLS_XZ*CHUNK_W<=255 && MAX_SUB_Y*8<=255, "packed cache coordinates exceed byte range");
  uint32_t cache[8];
#if PLANE_CACHE_STATS
  uint32_t hits=0, misses=0;
#endif
  const int stride=cfg.interlaced_lcd?2:1, start=cfg.interlaced_lcd?(lcd_interlace_phase&1):0;
  const int budget=cfg.max_ray_steps;
  const int32_t inf=INT32_MAX;
  auto first=[&](int32_t o,int32_t d,int32_t delta)->int32_t {
    if(!d) return inf;
    const int32_t frac=o&(FP_ONE-1);
    return (int32_t)(((int64_t)(d>0?FP_ONE-frac:frac)*delta)>>FP_SHIFT);
  };
  auto advance=[&](int32_t t,int32_t delta)->int32_t {
    return t>=inf-delta?inf:t+delta;
  };
  platformBeginPixels();
  for(int py=start;py<VIEW_H;py+=stride) {
    const int ny=VIEW_H/2-py;
    const int32_t dy=fy+ny*uy, bx=fx+ny*ux-SCREEN_W/2*rx,bz=fz+ny*uz-SCREEN_W/2*rz;
    const int sy=dy<0?-1:1;
    const int ylo=dy<0?render_ylo:0;
    const int yhi=dy>0?render_yhi:active_world_h-1;
    PROF(++prof.rows);
    if((unsigned)((oy>>FP_SHIFT)-ylo)>(unsigned)(yhi-ylo)) {
      PROF(++prof.rejectedRows);
      const uint16_t sky=dy>7500?palette_lut[0][24]:palette_lut[0][25];
      for(int px=0;px<SCREEN_W;++px) strip_buf[px]=sky;
    } else {
    const int32_t ddy=sweepDelta(dy), firstY=first(oy,dy,ddy);
    for(int base=0;base<SCREEN_W;base+=width) {
      const int count=SCREEN_W-base<width?SCREEN_W-base:width;
#if TRAVERSAL_PROFILE
      const uint32_t initStart=platformMicros();
#endif
      PROF(prof.rays+=count);
      uint32_t groups[4]={};
      for(int i=0;i<count;++i) {
        PlaneLane &a=lanes[i];
        const int32_t dx=bx+(base+i)*rx, dz=bz+(base+i)*rz;
        const bool xmajor=abs(dx)>=abs(dz);
        const int32_t major=xmajor?dx:dz, minor=xmajor?dz:dx;
        const unsigned group=(xmajor?0:2)+(major<0?1:0);
        groups[group]|=1U<<i;
        a.dm=sweepDelta(major); a.dn=sweepDelta(minor);
        a.tm=first(xmajor?ox:oz,major,a.dm); a.tn=first(xmajor?oz:ox,minor,a.dn);
        a.ty=firstY;
        a.n=(xmajor?oz:ox)>>FP_SHIFT; a.y=oy>>FP_SHIFT;
        a.sn=minor<0?-1:1; a.t=0; a.axis=0; a.steps=0;
        a.resume=(uint8_t)((xmajor?ox:oz)>>FP_SHIFT);
        strip_buf[base+i]=dy>7500?palette_lut[0][24]:palette_lut[0][25];
      }
#if TRAVERSAL_PROFILE
      const uint32_t traversalStart=platformMicros();
      PROF(prof.initUs+=traversalStart-initStart);
#endif
      for(unsigned g=0;g<4;++g) {
        uint32_t pending=groups[g]; if(!pending) continue;
        const bool xm=g<2; const int sm=(g&1)?-1:1;
        int m=(xm?ox:oz)>>FP_SHIFT;
        const unsigned boundM=xm?active_world_w:active_world_d;
        const unsigned boundN=xm?active_world_d:active_world_w;
        // Cache the last visited aligned XZ chunk across lanes and planes.
        int cachedX=-1,cachedZ=-1; const ChunkColumn *col=nullptr;
        // A cached proven-empty 3D region can be reused across lanes.
        int emptyX=-1,emptyY=-1,emptyZ=-1,emptySize=0;
        // Major/minor orientation is group-local; reset before any group reuse.
        memset(cache,0xff,sizeof(cache));
        while(pending && (unsigned)m<boundM) {
          PROF(++prof.planeIterations);
          int nextM=sm>0?(int)boundM:-1;
          uint32_t todo=pending;
          while(todo) {
            const int i=__builtin_ctz(todo); todo&=todo-1;
            PlaneLane &a=lanes[i];
            if(Jump && a.resume!=m) {
              if(sm>0 ? a.resume<nextM : a.resume>nextM) nextM=a.resume;
              continue;
            }
            LAB_NATIVE_SELECT(base+i,py);
            int laneM=m;
            while(a.steps<budget && (unsigned)a.n<boundN && (unsigned)(a.y-ylo)<=(unsigned)(yhi-ylo)) {
              const int x=xm?m:a.n,z=xm?a.n:m,y=a.y;
              const int lx=x&7,ly=y&7,lz=z&7;
              uint8_t block=0;
              const uint32_t key=(uint32_t(m)<<24)|(uint32_t(a.n)<<16)|(uint32_t(y)<<8);
              const unsigned index=(unsigned(a.n)*5U+unsigned(y))&7U;
              const uint32_t entry=cache[index];
              const bool hit=(entry&0xffffff00U)==key;
              PROF(++prof.visits; if(hit) ++prof.cacheHits; else ++prof.cacheMisses);
              if(hit) {LAB_COUNT(8);block=uint8_t(entry);}
#if PLANE_CACHE_STATS
              if(sweep_diagnostics) { if(hit) ++hits; else ++misses; }
#endif
              if(!hit) {
                bool empty=(emptySize && (x&~(emptySize-1))==emptyX && (y&~(emptySize-1))==emptyY && (z&~(emptySize-1))==emptyZ);
                PROF(if(empty) ++prof.emptyReuse);
                if(empty)LAB_COUNT(9);
                const SubChunk *sc=nullptr;
                if(!empty) {
                  if(cachedX!=(x>>3)||cachedZ!=(z>>3)) {cachedX=x>>3;cachedZ=z>>3;col=&getRingColumn(cachedX,cachedZ);}
                  if(col->nonempty_mask&(1U<<(y>>3))) sc=&subchunk_pool[col->slot_idx[y>>3]];
                  LAB_COUNT(3);
                  const int size=sc?hddaEmptySize(*sc,lx,ly,lz):8;
                  PROF(++prof.size[size]);
                  if(size) {emptySize=size;emptyX=x&~(size-1);emptyY=y&~(size-1);emptyZ=z&~(size-1);empty=true;}
                  if(sweep_diagnostics) {++sweep_stats.chunk_tests;if(size>1)++sweep_stats.chunk_rejects;}
                }
                // hddaEmptySize()==0 already proves this voxel occupied.
                if(!empty && sc) {
                  LAB_COUNT(5);block=subchunkGetVoxel(sc,lx,ly,lz);
                }
                if(sweep_diagnostics && !empty && !block) ++sweep_stats.fine_cells;
                cache[index]=key|block;
              }
              if(block) {
                PROF(++prof.hits);
                const int32_t dx=bx+(base+i)*rx, dz=bz+(base+i)*rz;
                const int32_t px=ox+(int32_t)(((int64_t)a.t*dx)>>16);
                const int32_t pz=oz+(int32_t)(((int64_t)a.t*dz)>>16);
                const int32_t yy=oy+(int32_t)(((int64_t)a.t*dy)>>16);
                LAB_NATIVE_HIT(base+i,py,block,a.axis,dy,a.t,a.axis==0?pz:px,a.axis==1?pz:yy,dx,dz);
                strip_buf[base+i]=sweepShade(block,a.axis,dy,a.t,a.axis==0?pz:px,a.axis==1?pz:yy,cfg.fog_enabled);
                pending&=~(1U<<i); break;
              }
              // A proven-empty aligned cube permits a per-lane jump.
              // Preserve the exact event order, saturation and step budget;
              // no occupancy/cache accesses inside this bounded event loop.
              if(Jump && emptySize>1 && (x&~(emptySize-1))==emptyX &&
                 (y&~(emptySize-1))==emptyY && (z&~(emptySize-1))==emptyZ) {
                LAB_COUNT(7);
                const int em=xm?emptyX:emptyZ, en=xm?emptyZ:emptyX;
                bool batched=false;
                if(emptySize==8) {
                  const int p[3]={x,y,z}, sign[3]={xm?sm:a.sn,sy,xm?a.sn:sm};
                  const int32_t t[3]={xm?a.tm:a.tn,a.ty,xm?a.tn:a.tm};
                  const int32_t d[3]={xm?a.dm:a.dn,ddy,xm?a.dn:a.dm}; CubeExit e;
                  if(cubeExit8(p,sign,t,d,budget-a.steps,e)) {
                    const int cm=e.count[xm?0:2],cn=e.count[xm?2:0],cy=e.count[1];
                    laneM+=sm*cm; a.n+=a.sn*cn; a.y+=sy*cy;
                    a.tm=cubeAdvance(a.tm,a.dm,cm); a.tn=cubeAdvance(a.tn,a.dn,cn); a.ty=cubeAdvance(a.ty,ddy,cy);
                    PROF(++prof.fast8; prof.batchedEvents+=cm+cn+cy);
                    a.steps+=cm+cn+cy; a.axis=e.axis; a.t=e.dist;batched=true;
                  }
                }
                PROF(if(emptySize==8 && !batched) ++prof.fallback8);
                if(!batched) {
#if TRAVERSAL_PROFILE
                const unsigned histStart=a.steps;
#endif
                do {
#if PLANE_FAST_AXIS
                  const uint8_t event=planeSelectAxis(a.tm,a.tn,a.ty,xm);
                  if(event==1) {
#else
                  if(a.ty<=a.tm && a.ty<=a.tn && a.ty!=inf) {
#endif
                    a.t=a.ty; a.ty=advance(a.ty,ddy); a.y+=sy; a.axis=1;
#if PLANE_FAST_AXIS
                  } else if(event==2) {
#else
                  } else if(a.tn!=inf && (a.tn<a.tm || (xm && a.tn==a.tm))) {
#endif
                    a.t=a.tn; a.tn=advance(a.tn,a.dn); a.n+=a.sn; a.axis=xm?2:0;
#if PLANE_FAST_AXIS
                  } else if(event==0) {
#else
                  } else if(a.tm!=inf) {
#endif
                    a.t=a.tm; a.tm=advance(a.tm,a.dm); laneM+=sm; a.axis=xm?0:2;
                  } else {pending&=~(1U<<i); break;}
                  ++a.steps; PROF(++prof.iterativeEvents);
                } while(a.steps<budget && (unsigned)laneM<boundM &&
                        (unsigned)a.n<boundN && (unsigned)(a.y-ylo)<=(unsigned)(yhi-ylo) &&
                        (laneM&~(emptySize-1))==em && (a.n&~(emptySize-1))==en &&
                        (a.y&~(emptySize-1))==emptyY);
#if TRAVERSAL_PROFILE
                PROF(++cubeHistogram[emptySize][a.steps-histStart]);
#endif
                }
                LAB_CUBE_EXIT(emptySize,x,y,z,xm?laneM:a.n,a.y,xm?a.n:laneM);
                if(!(pending&(1U<<i)) || a.steps>=budget || (unsigned)laneM>=boundM ||
                   (unsigned)a.n>=boundN || (unsigned)(a.y-ylo)>(unsigned)(yhi-ylo)) {
                  pending&=~(1U<<i); break;
                }
                if(laneM!=m) break; // sleep until the cube's exit plane
                continue; // minor-axis exit within this same plane
              }
              // Tie order: Y, Z, X, matching original traversal.
              PROF(if(a.ty!=inf || a.tn!=inf || a.tm!=inf) ++prof.iterativeEvents);
#if PLANE_FAST_AXIS
              const uint8_t event=planeSelectAxis(a.tm,a.tn,a.ty,xm);
              if(event==1) {
#else
              if(a.ty<=a.tm && a.ty<=a.tn && a.ty!=inf) {
#endif
                a.t=a.ty; a.ty=advance(a.ty,ddy); a.y+=sy; a.axis=1; ++a.steps;
#if PLANE_FAST_AXIS
              } else if(event==2) {
#else
              } else if(a.tn!=inf && (a.tn<a.tm || (xm && a.tn==a.tm))) {
#endif
                a.t=a.tn; a.tn=advance(a.tn,a.dn); a.n+=a.sn; a.axis=xm?2:0; ++a.steps;
#if PLANE_FAST_AXIS
              } else if(event==0) {
#else
              } else if(a.tm!=inf) {
#endif
                a.t=a.tm; a.tm=advance(a.tm,a.dm); a.axis=xm?0:2; ++a.steps; if(Jump) laneM+=sm; break;
              } else {pending&=~(1U<<i);break;}
            }
            LAB_NATIVE_STEPS(a.steps);
            if(a.steps>=budget || (unsigned)a.n>=boundN || (unsigned)(a.y-ylo)>(unsigned)(yhi-ylo)) pending&=~(1U<<i);
            if(Jump && (pending&(1U<<i))) {
              if((unsigned)laneM>=boundM) pending&=~(1U<<i);
              else {
                a.resume=(uint8_t)laneM;
                if(sm>0 ? laneM<nextM : laneM>nextM) nextM=laneM;
              }
            }
          }
          PROF(if(pending && (unsigned)nextM<boundM && abs(nextM-m)>1) prof.planesSkipped+=abs(nextM-m)-1);
          if(Jump) m=nextM; else m+=sm;
        }
      }
#if TRAVERSAL_PROFILE
      PROF(prof.traverseUs+=platformMicros()-traversalStart);
#endif
    }
    }
    if(cfg.show_crosshair) {
      if(py==VIEW_H/2) for(int x=-3;x<=3;++x) strip_buf[SCREEN_W/2+x]=0xffff;
      else if(abs(py-VIEW_H/2)<=3) strip_buf[SCREEN_W/2]=0xffff;
    }
#if TRAVERSAL_PROFILE
    const uint32_t lcdStart=platformMicros();
#endif
    platformPixels(0,py,SCREEN_W,1,strip_buf);
    PROF(prof.lcdUs+=platformMicros()-lcdStart);
    if(((py-start)&7)==0) platformYield();
  }
  platformEndPixels();
#if PLANE_CACHE_STATS
  if(sweep_diagnostics) platformLog("[Plane cache] hits=%lu misses=%lu\n", (unsigned long)hits, (unsigned long)misses);
#endif
}

static const char* getBlockName(uint8_t id) {
  switch (id) {
    case BLOCK_BEDROCK:     return "BEDROCK";
    case BLOCK_STONE:       return "STONE";
    case BLOCK_DIRT:        return "DIRT";
    case BLOCK_GRASS:       return "GRASS";
    case BLOCK_SAND:        return "SAND";
    case BLOCK_WATER:       return "WATER";
    case BLOCK_WOOD:        return "WOOD";
    case BLOCK_LEAVES:      return "LEAVES";
    case BLOCK_COBBLESTONE: return "COBBLE";
    case BLOCK_PLANKS:      return "PLANKS";
    case BLOCK_CLOUD:       return "CLOUD";
    case BLOCK_SNOW: return "SNOW";
    case BLOCK_ICE: return "ICE";
    default:                return "SKY";
  }
}

static void applyWorldPreset(uint8_t preset_id) {
  cfg.world_preset=preset_id%PRESET_COUNT;cfg.world_h=32;
  const uint8_t ground[]={8,12,15,5,13,9,12,5,11},water[]={5,7,7,0,7,0,7,12,8};
  cfg.base_ground=ground[cfg.world_preset];cfg.water_level=water[cfg.world_preset];
  if(cfg.cols_xz<4||cfg.cols_xz>MAX_COLS_XZ)cfg.cols_xz=5;
}

static void setDefaultConfig() {
  worldSeed=0;generatorVersion=CURRENT_GENERATOR;
  cfg.magic          = CFG_MAGIC;
#if defined(ESP8266) || defined(ESP32)
  cfg.max_pool_slots = 0;
#else
  cfg.max_pool_slots = 40; // keep reference lab stable
#endif
  cfg.play_mode      = 1;
  cfg.world_slot     = 0;
  cfg.cols_xz = 5;
  applyWorldPreset(0);
#if defined(ESP32)
  cfg.cols_xz = 12; // larger default for new configurations
#endif
  cfg.fov_pct        = 72;
  cfg.max_ray_steps  = 44;
  cfg.fog_enabled    = true;
  cfg.show_crosshair = true;
  cfg.interlaced_lcd = true;
  cfg.wifi_mode      = 0;
  strncpy(cfg.sta_ssid, "", sizeof(cfg.sta_ssid) - 1);
  strncpy(cfg.sta_pass, "", sizeof(cfg.sta_pass) - 1);
}

static void engineStepPhysics(float dt, uint32_t now, float move_fwd, float move_strafe, bool sprint_req, bool jump_req, bool mine_req, bool place_req) {
  if (player.pitch > 1.25f)  player.pitch = 1.25f;
  if (player.pitch < -1.25f) player.pitch = -1.25f;

  float wish_len = hypotf(move_fwd, move_strafe);
  if (wish_len > 1.0f) {
    move_fwd /= wish_len;
    move_strafe /= wish_len;
  }

  float cos_y = cosf(player.yaw);
  float sin_y = sinf(player.yaw);
  float speed = sprint_req ? 7.8f : 5.5f;
  float dx = (cos_y * move_fwd - sin_y * move_strafe) * speed * dt;
  float dz = (sin_y * move_fwd + cos_y * move_strafe) * speed * dt;

  auto collides = [](float px, float py, float pz) -> bool {
    const float r = 0.26f;
    for (int y = (int)floorf(py + 0.01f); y <= (int)floorf(py + 1.65f); y++) {
      uint8_t b0 = worldGetVoxel((int)floorf(px - r), y, (int)floorf(pz - r));
      uint8_t b1 = worldGetVoxel((int)floorf(px + r), y, (int)floorf(pz - r));
      uint8_t b2 = worldGetVoxel((int)floorf(px - r), y, (int)floorf(pz + r));
      uint8_t b3 = worldGetVoxel((int)floorf(px + r), y, (int)floorf(pz + r));
      if ((b0 != BLOCK_AIR && b0 != BLOCK_WATER) ||
          (b1 != BLOCK_AIR && b1 != BLOCK_WATER) ||
          (b2 != BLOCK_AIR && b2 != BLOCK_WATER) ||
          (b3 != BLOCK_AIR && b3 != BLOCK_WATER)) {
        return true;
      }
    }
    return false;
  };

  if (!collides(player.x + dx, player.y, player.z)) {
    player.x += dx;
  } else if (player.on_ground && !collides(player.x + dx, floorf(player.y + 0.01f) + 1.0f, player.z)) {
    player.x += dx;
    player.y = floorf(player.y + 0.01f) + 1.0f;
  }

  if (!collides(player.x, player.y, player.z + dz)) {
    player.z += dz;
  } else if (player.on_ground && !collides(player.x, floorf(player.y + 0.01f) + 1.0f, player.z + dz)) {
    player.z += dz;
    player.y = floorf(player.y + 0.01f) + 1.0f;
  }

  uint8_t feet_block = worldGetVoxel((int)floorf(player.x), (int)floorf(player.y + 0.3f), (int)floorf(player.z));
  if (feet_block == BLOCK_WATER) {
    player.vy = (jump_req || player.auto_demo) ? 3.5f : -1.2f;
    player.on_ground = false;
  } else {
    player.vy -= 20.0f * dt;
    if ((jump_req || (player.auto_demo && sinf(now * 0.003f) > 0.96f)) && player.on_ground) {
      player.vy = 7.2f;
      player.on_ground = false;
    }
  }

  float next_y = player.y + player.vy * dt;
  if (next_y < 1.0f) {
    player.y = 1.0f;
    player.vy = 0.0f;
    player.on_ground = true;
  } else if (!collides(player.x, next_y, player.z)) {
    player.y = next_y;
    player.on_ground = false;
  } else {
    if (player.vy < 0.0f) {
      player.y = floorf(next_y + 0.01f) + 1.0f;
      player.on_ground = true;
    }
    player.vy = 0.0f;
  }

  if (player.x < 8.0f) {
    if(shiftWorldRing(-1, 0)) player.x += CHUNK_W;
  } else if (player.x >= active_world_w - 8.0f) {
    if(shiftWorldRing(+1, 0)) player.x -= CHUNK_W;
  }
  if (player.z < 8.0f) {
    if(shiftWorldRing(0, -1)) player.z += CHUNK_W;
  } else if (player.z >= active_world_d - 8.0f) {
    if(shiftWorldRing(0, +1)) player.z -= CHUNK_W;
  }

  // Incrementally load all sub-chunks within full render distance (distSq <= 49), closest first
  update3DChunkStreaming(4);

  int32_t eyeX = (int32_t)(player.x * FP_ONE);
  int32_t eyeY = (int32_t)((player.y + 1.62f) * FP_ONE);
  int32_t eyeZ = (int32_t)(player.z * FP_ONE);
  int32_t fwdX = (int32_t)(cosf(player.pitch) * cosf(player.yaw) * 65536.0f);
  int32_t fwdY = (int32_t)(sinf(player.pitch) * 65536.0f);
  int32_t fwdZ = (int32_t)(cosf(player.pitch) * sinf(player.yaw) * 65536.0f);
  if (vertical_sweep) {
    fwdX = (int32_t)(cosf(player.yaw) * 65536.0f);
    fwdY = (int32_t)(tanf(player.pitch) * 65536.0f);
    fwdZ = (int32_t)(sinf(player.yaw) * 65536.0f);
  }
  traceCrosshairRay(eyeX, eyeY, eyeZ, fwdX, fwdY, fwdZ, &player.target);

  if (mine_req && player.target.hit && player.target.block_id != BLOCK_BEDROCK) {
    worldSetVoxel(player.target.vx, player.target.vy, player.target.vz, BLOCK_AIR, false);
  }
  if (place_req && player.target.hit) {
    int px = player.target.vx + player.target.nx;
    int py = player.target.vy + player.target.ny;
    int pz = player.target.vz + player.target.nz;
    if (worldGetVoxel(px, py, pz) == BLOCK_AIR) {
      worldSetVoxel(px, py, pz, player.selected_block, false);
    }
  }
}
static void engineRenderViewport() {
  rebuildRenderYBounds();
  const float cp = cosf(player.pitch);
  const float sp = sinf(player.pitch);
  const float cy = cosf(player.yaw);
  const float sy = sinf(player.yaw);

  const float fov_scale = cfg.fov_pct * 0.01f;
  const float aspect = (float)SCREEN_W / (float)VIEW_H;

  const float fx = cp * cy;
  const float fy = sp;
  const float fz = cp * sy;

  const float rx = -sy * fov_scale * aspect;
  const float rz =  cy * fov_scale * aspect;

  const float ux = -sp * cy * fov_scale;
  const float uy =  cp * fov_scale;
  const float uz = -sp * sy * fov_scale;

  const int32_t eyeX = (int32_t)(player.x * FP_ONE);
  const int32_t eyeY = (int32_t)((player.y + 1.62f) * FP_ONE);
  const int32_t eyeZ = (int32_t)(player.z * FP_ONE);

  const int32_t fwdX = (int32_t)(fx * 65536.0f);
  const int32_t fwdY = (int32_t)(fy * 65536.0f);
  const int32_t fwdZ = (int32_t)(fz * 65536.0f);

  const int32_t rightStepX = (int32_t)((rx * 2.0f / SCREEN_W) * 65536.0f);
  const int32_t rightStepZ = (int32_t)((rz * 2.0f / SCREEN_W) * 65536.0f);

  const int32_t upStepX = (int32_t)((ux * 2.0f / VIEW_H) * 65536.0f);
  const int32_t upStepY = (int32_t)((uy * 2.0f / VIEW_H) * 65536.0f);
  const int32_t upStepZ = (int32_t)((uz * 2.0f / VIEW_H) * 65536.0f);

  if (renderer_mode == 2) {
    renderPlaneSweep<true>(eyeX,eyeY,eyeZ,fwdX,fwdY,fwdZ,rightStepX,rightStepZ,upStepX,upStepY,upStepZ);
  } else if (vertical_sweep) {
    renderVerticalSweep(eyeX, eyeY, eyeZ, cy, sy, player.pitch, fov_scale, aspect);
  } else if (cfg.world_h == 16) {
    if (cfg.fog_enabled) {
      renderStripsSpecialized<16, true>(eyeX, eyeY, eyeZ, fwdX, fwdY, fwdZ,
          rightStepX, rightStepZ, upStepX, upStepY, upStepZ, cfg.max_ray_steps,
          cfg.show_crosshair, cfg.interlaced_lcd, lcd_interlace_phase);
    } else {
      renderStripsSpecialized<16, false>(eyeX, eyeY, eyeZ, fwdX, fwdY, fwdZ,
          rightStepX, rightStepZ, upStepX, upStepY, upStepZ, cfg.max_ray_steps,
          cfg.show_crosshair, cfg.interlaced_lcd, lcd_interlace_phase);
    }
  } else if (cfg.world_h == 24) {
    if (cfg.fog_enabled) {
      renderStripsSpecialized<24, true>(eyeX, eyeY, eyeZ, fwdX, fwdY, fwdZ,
          rightStepX, rightStepZ, upStepX, upStepY, upStepZ, cfg.max_ray_steps,
          cfg.show_crosshair, cfg.interlaced_lcd, lcd_interlace_phase);
    } else {
      renderStripsSpecialized<24, false>(eyeX, eyeY, eyeZ, fwdX, fwdY, fwdZ,
          rightStepX, rightStepZ, upStepX, upStepY, upStepZ, cfg.max_ray_steps,
          cfg.show_crosshair, cfg.interlaced_lcd, lcd_interlace_phase);
    }
  } else {
    if (cfg.fog_enabled) {
      renderStripsSpecialized<32, true>(eyeX, eyeY, eyeZ, fwdX, fwdY, fwdZ,
          rightStepX, rightStepZ, upStepX, upStepY, upStepZ, cfg.max_ray_steps,
          cfg.show_crosshair, cfg.interlaced_lcd, lcd_interlace_phase);
    } else {
      renderStripsSpecialized<32, false>(eyeX, eyeY, eyeZ, fwdX, fwdY, fwdZ,
          rightStepX, rightStepZ, upStepX, upStepY, upStepZ, cfg.max_ray_steps,
          cfg.show_crosshair, cfg.interlaced_lcd, lcd_interlace_phase);
    }
  }
  lcd_interlace_phase ^= 1;
}
