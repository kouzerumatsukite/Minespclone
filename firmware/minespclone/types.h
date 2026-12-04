#pragma once
// V60a: shared value types and compile-time limits. No mutable engine state.
#include <stdint.h>
#include <stddef.h>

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

static constexpr uint8_t CURRENT_GENERATOR=7;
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
static constexpr int MAX_COLS_XZ = 31;
static constexpr int MAX_POOL_SLOTS = 3844;
using PoolSlot = uint16_t;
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
// Preserve the existing ESP32 allocation margin; ESP32 is not the current tuning target.
static constexpr uint32_t POOL_ALLOCATION_FREE_HEAP_FLOOR_BYTES =
    EMERGENCY_FREE_HEAP_BYTES + 4096U;
#elif defined(ESP8266)
// Experimental aggressive ESP8266 budget: retain a 4 KiB free-heap floor.
// Keep the pool-allocation floor aligned with the streaming emergency threshold;
// otherwise a pool could be accepted below the level that the streamer immediately
// treats as emergency pressure.
static constexpr uint32_t EMERGENCY_FREE_HEAP_BYTES = 4096;
static constexpr uint32_t POOL_ALLOCATION_FREE_HEAP_FLOOR_BYTES =
    EMERGENCY_FREE_HEAP_BYTES;
#else
static constexpr uint32_t EMERGENCY_FREE_HEAP_BYTES = 10240;
// Preserve the prior non-ESP32/non-ESP8266 allocation margin.
static constexpr uint32_t POOL_ALLOCATION_FREE_HEAP_FLOOR_BYTES =
    EMERGENCY_FREE_HEAP_BYTES + 4096U;
#endif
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

static_assert(sizeof(SubChunk)==344,"SubChunk layout must remain stable");
