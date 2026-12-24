#pragma once
// V60a: shared value types and compile-time limits. No mutable engine state.
#include <stdint.h>
#include <stddef.h>

// Runtime traversal budgets are wide on every target. Device EEPROM uses
// DeviceConfigV1 below to retain its historical byte layout.
using RayStepCount = uint16_t;
static constexpr int MAX_DEVICE_RAY_STEPS = 512;
#if defined(ENGINE_BROWSER_LIMITS)
static constexpr int MAX_RAY_STEPS = 1024;
#else
static constexpr int MAX_RAY_STEPS = MAX_DEVICE_RAY_STEPS;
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
  RayStepCount max_ray_steps;
  bool     fog_enabled;
  bool     show_crosshair;
  bool     interlaced_lcd;
  uint8_t  wifi_mode;
  char     sta_ssid[32];
  char     sta_pass[32];
};

// Wire layout used by device EEPROM through V64. Keep field order and types.
struct DeviceConfigV1 {
  uint32_t magic;
  uint8_t max_pool_slots, play_mode, world_slot, world_h, cols_xz;
  uint8_t base_ground, water_level, world_preset, fov_pct, max_ray_steps;
  bool fog_enabled, show_crosshair, interlaced_lcd;
  uint8_t wifi_mode;
  char sta_ssid[32], sta_pass[32];
};
static_assert(sizeof(DeviceConfigV1) == 84, "device EEPROM layout changed");
static inline void decodeDeviceConfig(const DeviceConfigV1 &src, EngineConfig &dst) {
  dst.magic=src.magic; dst.max_pool_slots=src.max_pool_slots; dst.play_mode=src.play_mode;
  dst.world_slot=src.world_slot; dst.world_h=src.world_h; dst.cols_xz=src.cols_xz;
  dst.base_ground=src.base_ground; dst.water_level=src.water_level; dst.world_preset=src.world_preset;
  dst.fov_pct=src.fov_pct; dst.max_ray_steps=src.max_ray_steps;
  dst.fog_enabled=src.fog_enabled; dst.show_crosshair=src.show_crosshair;
  dst.interlaced_lcd=src.interlaced_lcd; dst.wifi_mode=src.wifi_mode;
  for (unsigned i=0;i<32;++i) { dst.sta_ssid[i]=src.sta_ssid[i]; dst.sta_pass[i]=src.sta_pass[i]; }
}
static inline DeviceConfigV1 encodeDeviceConfig(const EngineConfig &src) {
  DeviceConfigV1 dst={};
  dst.magic=src.magic; dst.max_pool_slots=src.max_pool_slots; dst.play_mode=src.play_mode;
  dst.world_slot=src.world_slot; dst.world_h=src.world_h; dst.cols_xz=src.cols_xz;
  dst.base_ground=src.base_ground; dst.water_level=src.water_level; dst.world_preset=src.world_preset;
  dst.fov_pct=src.fov_pct; dst.max_ray_steps=src.max_ray_steps>255?255:(uint8_t)src.max_ray_steps;
  dst.fog_enabled=src.fog_enabled; dst.show_crosshair=src.show_crosshair;
  dst.interlaced_lcd=src.interlaced_lcd; dst.wifi_mode=src.wifi_mode;
  for (unsigned i=0;i<32;++i) { dst.sta_ssid[i]=src.sta_ssid[i]; dst.sta_pass[i]=src.sta_pass[i]; }
  return dst;
}

static constexpr uint8_t CURRENT_GENERATOR=10;
static constexpr unsigned PRESET_COUNT=9;

struct BenchRequest { unsigned id, mode, width, ms; };

struct SweepStats {
  uint32_t chunk_tests, chunk_rejects, skipped_cells, fine_cells;
  uint32_t packet_tests, packet_rejects, pixel_tests;
};

static constexpr uint32_t CFG_MAGIC = 0x4D433840UL;

static constexpr int SCREEN_W     = 128;
static constexpr int SCREEN_H     = 128;
static constexpr int HUD_H        = 16;
static constexpr int VIEW_H       = SCREEN_H - HUD_H;
static constexpr int STRIP_LINES  = 1;
#if defined(ENGINE_BROWSER_LIMITS)
static constexpr int MAX_COLS_XZ = 255;
static constexpr int MAX_POOL_SLOTS = 3844;
using PoolSlot = uint16_t;
#elif defined(SIM_UNLOCKED_RAM)
static constexpr int MAX_COLS_XZ = 63;
static constexpr int MAX_POOL_SLOTS = 1024;
using PoolSlot = uint16_t;
#elif defined(ESP8266) || defined(ENGINE_SMALL_POOL)
static constexpr int MAX_COLS_XZ = 63;
static constexpr int MAX_POOL_SLOTS = 252;
using PoolSlot = uint8_t;
#else
static constexpr int MAX_COLS_XZ = 63;
static constexpr int MAX_POOL_SLOTS = 1024;
using PoolSlot = uint16_t;
#endif
#if defined(SIM_UNLOCKED_RAM)
static int sim_active_max_cols_xz = 12;
static int sim_active_max_pool_slots = 252;
static inline int activeMaxColsXZ() { return sim_active_max_cols_xz; }
static inline int activeMaxPoolSlots() { return sim_active_max_pool_slots; }
#else
static inline int activeMaxColsXZ() { return MAX_COLS_XZ; }
static inline int activeMaxPoolSlots() { return MAX_POOL_SLOTS; }
#endif
static constexpr PoolSlot INVALID_SLOT = (PoolSlot)~PoolSlot(0);
static constexpr int MAX_MANUAL_POOL = MAX_POOL_SLOTS < 252 ? MAX_POOL_SLOTS : 252;
static constexpr int CHUNK_W      = 8;
static constexpr int MAX_SUB_Y    = 4; // subchunk layers in one metadata/R55 bank
static constexpr int MAX_WORLD_SUB_Y = 16;
static inline bool validWorldHeight(unsigned h) { return h==32 || h==64 || h==128; }
static inline unsigned worldHeightBanks(unsigned h) { return validWorldHeight(h)?h/32:1; }

static constexpr int RESERVED_EDIT_SLOTS = 4;

// Greedy 3D Sub-Chunk Streaming & Emergency-Only Eviction Thresholds
// Always loads sub-chunks across the entire active world window until the slab pool or
// free DRAM approaches capacity; only evicts farthest sub-chunks during an emergency.
#if defined(ESP32)
static constexpr uint32_t EMERGENCY_FREE_HEAP_BYTES = 32768;
// Preserve the existing ESP32 allocation margin; ESP32 is not the current tuning target.
static constexpr uint32_t POOL_ALLOCATION_FREE_HEAP_FLOOR_BYTES =
    EMERGENCY_FREE_HEAP_BYTES + 4096U;
#elif defined(ESP8266)
// Use the restored 8 KiB ESP8266 free-heap floor for both pool allocation
// and emergency streaming pressure. Keeping them aligned prevents accepting a
// pool that immediately forces the streamer below its own emergency threshold.
static constexpr uint32_t EMERGENCY_FREE_HEAP_BYTES = 8192;
// Pool sizing keeps 1.5 KiB above the streaming floor: runtime allocations (~0.3 KiB steady,
// ~1 KiB transient during chunk saves) would otherwise sit permanently below it.
static constexpr uint32_t POOL_ALLOCATION_FREE_HEAP_FLOOR_BYTES =
    EMERGENCY_FREE_HEAP_BYTES + 1536U;
#else
static constexpr uint32_t EMERGENCY_FREE_HEAP_BYTES = 10240;
// Preserve the prior non-ESP32/non-ESP8266 allocation margin.
static constexpr uint32_t POOL_ALLOCATION_FREE_HEAP_FLOOR_BYTES =
    EMERGENCY_FREE_HEAP_BYTES + 4096U;
#endif
// Below EMERGENCY_FREE_HEAP_BYTES streaming enters swap mode (1 load per tick, nearest chunk first,
// farthest evicted: the pool is already allocated, so swaps need no new heap). Below the hard
// floor streaming pauses completely.
static constexpr uint32_t STREAM_HARD_FREE_HEAP_BYTES = EMERGENCY_FREE_HEAP_BYTES - EMERGENCY_FREE_HEAP_BYTES / 4U;
// User-adjustable streaming budgets (Engine Settings). Defaults match the old fixed values.
static constexpr uint8_t STREAM_STEPS_DEFAULT = 4, STREAM_STEPS_MIN = 1, STREAM_STEPS_MAX = 8;
static constexpr uint8_t STREAM_RETRY_DEFAULT = 2, STREAM_RETRY_MIN = 0, STREAM_RETRY_MAX = 4;
static constexpr int      EMERGENCY_MIN_FREE_SLOTS  = RESERVED_EDIT_SLOTS;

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
  BLOCK_LAVA        = 11,
  BLOCK_SNOW        = 12,
  BLOCK_ICE         = 13,
  BLOCK_GLASS       = 14,   // V63hk: the last two 4-bit ids; a 17th block type needs a wider voxel format
  BLOCK_CACTUS      = 15,
  BLOCK_COUNT       = 16
};

// V64at: a pool slot holds an 8x8x8 subchunk packed. Voxel i = (y << 6) | (z << 3) | x has 2 bits in plane[i >> 2]
// (bits (i & 3) * 2). With at most 4 block kinds (83 % of generated subchunks, air counted) those 2 bits index pal[],
// and hi is 0. With more kinds the 2 bits are the id's low bits and the high bits sit in a second plane: layers
// y 0..6 (112 B) in an overflow half slot (POOL_HALF_BYTES, pool unit hi - 1), layer 7 in hi7. A packed subchunk
// takes one 240 B slot, a full one a slot and a half (360 B; 344 B before). Staging (generation, storage, edits)
// uses RawSubChunk, the plain 4-bit layout.
struct __attribute__((aligned(4))) SubChunk {
  uint8_t plane[128];
  uint8_t vertical_mask[64]; // [z * 8 + x], bit y = occupied
  uint8_t y4[4]; // 4x4 XZ summaries
  uint8_t y2[16]; // 2x2 XZ summaries
  uint8_t l3;
  uint8_t y_summary; // OR of every vertical mask
  uint8_t pal[4];    // block kinds of a packed subchunk (hi == 0)
  uint16_t hi;       // 0: packed; else 1 + the pool unit holding the high plane's layers 0..6
  uint8_t hi7[16];   // the high plane's layer 7
  uint8_t _pad[4];
};
static constexpr unsigned POOL_HALF_BYTES = 120;   // half a slot: the high plane's 112 B overflow
struct __attribute__((aligned(4))) RawSubChunk {
  uint8_t voxels[256];   // 4 bits per voxel, voxel i in byte i >> 1 (low nibble for even i)
  uint8_t l3;            // any block set (subchunkRebuildPyramid)
  uint8_t _pad[3];
};

// Two-bit per-subchunk residency state, packed into one byte per XZ column.
// UNLOADED means the contents are not currently known in RAM; it is distinct
// from RESIDENT_EMPTY, which means the subchunk was evaluated and is known air.
enum SubChunkResidency : uint8_t {
  SUBCHUNK_UNLOADED      = 0,
  SUBCHUNK_LOADING       = 1,
  SUBCHUNK_RESIDENT_EMPTY= 2,
  SUBCHUNK_RESIDENT_DATA = 3
};

#ifdef MINESPCLONE_YSWEEP_REGION_PROOF
// Only the experimental renderer tracks a frame-local air-proof revision.
static uint32_t ysweep_region_revision=0;
#endif
struct ChunkColumn {
  uint8_t nonempty_mask : 4;
  uint8_t dirty         : 4; // Independent persistence state; one bit per vertical subchunk.
  uint8_t residency;         // Four 2-bit residency states, one per vertical subchunk.
  PoolSlot slot_idx[MAX_SUB_Y]; // physical pair or inline slab payload
  uint8_t binary_tags; // two bits/layer: 0 whole pair, 1 low half, 2 high half, 3 inline slab
};
static_assert(sizeof(ChunkColumn) == (sizeof(PoolSlot)==1 ? 7U : 12U),
              "account for binary tags and alignment in window metadata");
// Bank zero is the column's base. Higher banks are contiguous; the old
// 32-block layout is exactly one bank. All public layer indexes are absolute.
template<class Column> static inline Column& chunkBank(Column& col,int sy) { return (&col)[unsigned(sy)>>2]; }
static inline unsigned chunkLocal(int sy) { return unsigned(sy)&3U; }
template<class Column> static inline auto chunkSlot(Column& col,int sy) -> decltype((col.slot_idx[0])) { return chunkBank(col,sy).slot_idx[chunkLocal(sy)]; }
static inline bool chunkNonempty(const ChunkColumn& col,int sy) { return (chunkBank(col,sy).nonempty_mask >> chunkLocal(sy))&1U; }
static inline void chunkSetNonempty(ChunkColumn& col,int sy,bool value) {
  auto& b=chunkBank(col,sy); const unsigned bit=1U<<chunkLocal(sy);
#ifdef MINESPCLONE_YSWEEP_REGION_PROOF
  if(bool(b.nonempty_mask&bit)!=value)++ysweep_region_revision;
#endif
  b.nonempty_mask=value?(b.nonempty_mask|bit):(b.nonempty_mask&~bit);
}
static inline bool chunkDirty(const ChunkColumn& col,int sy) { return (chunkBank(col,sy).dirty >> chunkLocal(sy))&1U; }
static inline void chunkSetDirty(ChunkColumn& col,int sy,bool value) {
  auto& b=chunkBank(col,sy);const unsigned bit=1U<<chunkLocal(sy);
  b.dirty=value?(b.dirty|bit):(b.dirty&~bit);
}
static inline uint8_t chunkBinaryTag(const ChunkColumn& col,int sy) {
  return (chunkBank(col,sy).binary_tags >> (2*chunkLocal(sy))) & 3U;
}
static inline bool chunkInline(const ChunkColumn& col,int sy) { return chunkBinaryTag(col,sy)==3; }
static inline void chunkSetBinaryTag(ChunkColumn& col,int sy,uint8_t tag) {
  auto& b=chunkBank(col,sy);unsigned shift=2*chunkLocal(sy);
  b.binary_tags=(uint8_t)((b.binary_tags & ~(3U<<shift)) | ((tag&3U)<<shift));
}
static inline SubChunkResidency chunkSubChunkResidency(const ChunkColumn& col,int sy) {
  if ((unsigned)sy>=MAX_WORLD_SUB_Y) return SUBCHUNK_UNLOADED;
  return (SubChunkResidency)((chunkBank(col,sy).residency>>(chunkLocal(sy)*2))&3U);
}
static inline void chunkSetSubChunkResidency(ChunkColumn& col,int sy,SubChunkResidency state) {
  if ((unsigned)sy>=MAX_WORLD_SUB_Y) return;
  auto& b=chunkBank(col,sy);unsigned shift=chunkLocal(sy)*2;
#ifdef MINESPCLONE_YSWEEP_REGION_PROOF
  if(((b.residency>>shift)&3U)!=unsigned(state))++ysweep_region_revision;
#endif
  b.residency=(uint8_t)((b.residency&~(3U<<shift))|((unsigned(state)&3U)<<shift));
}
static inline bool chunkSubChunkIsResident(const ChunkColumn& col,int sy) {
  return chunkSubChunkResidency(col,sy)>=SUBCHUNK_RESIDENT_EMPTY;
}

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
  bool  noclip;
  bool  freefly;
  uint32_t last_input_ms;
  uint8_t selected_block;
  RayHit target;
};

static constexpr uint32_t WORLD_MAGIC = 0x4D435345UL;
static constexpr uint32_t WORLD_MAGIC_TALL = 0x54435345UL;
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

static_assert(sizeof(SubChunk)==2*POOL_HALF_BYTES,"a pool slot is two half slots (V64at packed subchunks)");
