// Host comparison. Build against each revision with -I<revision-root>.
// Run in an isolated directory. The benchmark creates and replaces ./saves.
#define MINESPCLONE_TEST_HOOKS 1
#include "desktop/native_platform.h"
#include "firmware/minespclone/src/core/engine.h"
#include <algorithm>
#include <chrono>
#include <cstdio>
#include <filesystem>
#include <vector>

static uint32_t tick = 1000000;
static uint32_t benchNow() { return tick; }
static uint64_t frameHash() {
  uint64_t h = 1469598103934665603ULL;
  for (uint16_t px : native_framebuffer) h = (h ^ px) * 1099511628211ULL;
  return h;
}
static bool runCase(int cols, int steps, bool view) {
  std::filesystem::remove_all("saves");
  std::filesystem::create_directories("saves");
  regionstore::invalidateCache();
  setDefaultConfig();
  cfg.cols_xz = (uint8_t)cols; cfg.max_ray_steps = (RayStepCount)steps;
  cfg.max_pool_slots = 96; cfg.fog_enabled = true; cfg.interlaced_lcd = false;
#if defined(ENGINE_BROWSER_LIMITS)
  browserPoolSlots = 96;
#endif
  applyWorldPreset(0); worldSeed = 1; renderer_mode = 0; vertical_sweep = false;
  stream_order_view = view; res_features = RES_F_ALL;
  initTexturesAndPalette(); fs_ready = true;
  if (!initNewWorld()) return false;
  g_test_now_hook = benchNow;
  player.yaw = 0; player.pitch = -0.12f; player.freefly = true; player.noclip = true;
  std::vector<double> times;
  unsigned holes = 0, peak_holes = 0, unknown_peak = 0;
  const uint32_t loads0 = g_pool_diag.loads, evict0 = g_pool_diag.evictions;
  unsigned shifts = 0;
  uint64_t hash = 0;
  for (int frame = 0; frame < 240; ++frame) {
    if (frame == 24) {
      // A fixed ridge across the forward view.
      const int x = (int)player.x, y = (int)player.y, z = (int)player.z;
      for (int dx = 7; dx <= 9; ++dx) for (int dz = -6; dz <= 6; ++dz)
        for (int dy = -2; dy <= 2 - (dx == 9 ? 1 : 0); ++dy)
          worldSetVoxel(x + dx, y + dy, z + dz, BLOCK_STONE, false);
    }
    if (frame == 192) {
      // Carve an enclosed passage in the currently resident terrain.
      const int x = (int)player.x, y = (int)player.y, z = (int)player.z;
      for (int dx = -3; dx <= 3; ++dx) for (int dz = -3; dz <= 3; ++dz)
        for (int dy = -1; dy <= 3; ++dy) {
          const bool wall = dx == -3 || dx == 3 || dz == -3 || dz == 3 || dy == -1 || dy == 3;
          worldSetVoxel(x + dx, y + dy, z + dz, wall ? BLOCK_STONE : BLOCK_AIR, false);
        }
    }
    if (frame == 176) player.yaw += 3.14159265f;
    tick += 80;
    const int32_t old_x = stream_offset_x, old_z = stream_offset_z;
    const auto start = std::chrono::steady_clock::now();
    engineStepPhysics(0.08f, tick, frame >= 24 && frame < 176 ? 1.0f : 0.0f, 0, false, false, false, false);
    engineRenderViewport();
    const auto end = std::chrono::steady_clock::now();
    if (frame < 24) continue;
    shifts += (unsigned)(std::abs(stream_offset_x - old_x) + std::abs(stream_offset_z - old_z)) / CHUNK_W;
    times.push_back(std::chrono::duration<double, std::micro>(end - start).count());
    holes += res_metrics.last_holes;
    if (res_metrics.last_holes > peak_holes) peak_holes = res_metrics.last_holes;
    unsigned unknown = 0;
    for (int z = 0; z < active_cols_xz; ++z) for (int x = 0; x < active_cols_xz; ++x)
      for (int y = 0; y < active_sub_y; ++y) unknown += resFirstUnknownAt(x, z, y) ? 1 : 0;
    if (unknown > unknown_peak) unknown_peak = unknown;
    hash ^= frameHash() + (uint64_t)frame;
  }
  std::sort(times.begin(), times.end());
  std::fprintf(stderr, "[VIEW-BENCH] cols=%d steps=%d order=%s slots=%d/%d grid=%u pool=%u "
      "holes=%u peak=%u first_unknown_peak=%u loads=%u evictions=%u shifts=%u turn_ms=%lu "
      "median_us=%.1f p95_us=%.1f max_us=%.1f hash=%llu\n",
      cols, steps, view ? "view" : "nearby", active_pool_slots, allocated_pool_capacity,
#if defined(MINESPCLONE_VIEW_PROFILES)
      (unsigned)worldWindowBytes(cols),
#else
      (unsigned)(sizeof(world_cols) + sizeof(world_fail) + sizeof(res_col_sum) + sizeof(res_first_unknown) + sizeof(res_evicted)),
#endif
      (unsigned)(allocated_pool_capacity * sizeof(SubChunk)), holes, peak_holes, unknown_peak,
      (unsigned)(g_pool_diag.loads - loads0), (unsigned)(g_pool_diag.evictions - evict0),
      shifts, (unsigned long)res_metrics.turn_fill_last_ms,
      times[times.size()/2], times[(times.size()-1)*95/100], times.back(), (unsigned long long)hash);
  g_test_now_hook = nullptr;
  return true;
}
int main(int argc, char** argv) {
#if defined(ENGINE_BROWSER_LIMITS)
  if (argc > 1 && !std::strcmp(argv[1], "--quick")) {
    return !(runCase(17, 128, true) && runCase(33, 256, true) && runCase(63, 512, true));
  }
  for (int cols : {17, 33, 63}) for (int steps : {128, 256, 512}) for (bool view : {false, true})
    if (!runCase(cols, steps, view)) return 1;
#else
  (void)argc; (void)argv;
  for (int cols : {5, 9, 12, 16}) for (int steps : {32, 64, 128}) for (bool view : {false, true})
    if (!runCase(cols, steps, view)) return 1;
#endif
}
