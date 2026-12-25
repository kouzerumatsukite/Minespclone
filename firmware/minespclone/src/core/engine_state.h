#pragma once
// Shared engine configuration, renderer controls and player state. Internal include order retained.
static EngineConfig cfg;
#if defined(ENGINE_BROWSER_LIMITS)
static int browserPoolSlots = 40;
#endif
static uint32_t worldSeed=0;
static uint8_t generatorVersion=CURRENT_GENERATOR;
#include "../world/generator.h"
// Stored separately in existing EEPROM spare bytes, preserving old config layout.
static uint8_t renderer_mode = 0; // 0 HDDA, 1 Vertical Sweep, 2 Plane SoA, 3 Plane AoS, 4 H-Sweep
static volatile int8_t requested_renderer = -1;
static volatile bool requested_stats_toggle = false;
static bool sweep_diagnostics = false;
static uint8_t plane_width = 32;
static int render_ylo=0, render_yhi=31;
static bool validPlaneWidth(unsigned w) { return w==4 || w==8 || w==16 || w==32 || w==64 || w==128; }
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
// Benchmark run state. Owner: the bench commands (server.h / device_app.h); the renderers only read active, warmup and
// set render_failed. The request flags set from the web server stay volatile.
struct BenchState {
  BenchRequest request;
  volatile bool requested=false, cancel=false;
  bool active=false, hold=false, render_failed=false;
  uint32_t hold_since=0;
  uint32_t begin=0, frames=0, render_us=0;
  unsigned id=0, duration=3000;
  bool warmup=false;
};
static BenchState g_bench;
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
#define PROF(x) do { if(g_bench.active && !g_bench.warmup) { x; } } while(0)
#else
#define PROF(x) do {} while(0)
#endif

static SweepStats sweep_stats = {};
static const char *rendererName() {
  switch (renderer_mode) {
    case 1: return "V-Sweep";
    case 2: return "Plane SoA";
    case 3: return "Plane AoS";
    case 4: return "H-Sweep";
    default: return "HDDA";
  }
}
static bool vertical_sweep = false;
static bool     fs_ready = false;
static bool     saved_world_exists = false;
static uint8_t  lcd_interlace_phase = 0;

static void saveConfig();
static bool initNewWorld();
static bool continueSavedWorld(bool restore_scene_window = false);
static void releasePlaneLanes();
static void releaseWorldMemoryAfterSave();
static bool saveFullWorldStateToFlash(bool release_world_memory_after_flush=false);
static void refreshSavedWorldFlag();
// ============================================================================
// 3. Q12.20 FIXED-POINT MATH & PLAYER STATE
// ============================================================================
static PlayerState player = {
  20.5f, 13.0f, 20.5f,
  0.0f, 0.0f, 0.0f,
  -0.65f, -0.12f,
  true,
  true,
  false,
  false,
  0,
  BLOCK_COBBLESTONE,
  { false, BLOCK_AIR, 0, 0, 0, 0, 1, 0 }
};

