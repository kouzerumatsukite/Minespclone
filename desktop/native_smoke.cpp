#include "native_platform.h"
#include "../firmware/minespclone/engine.h"

int main() {
  std::puts("[D0] Minespclone native smoke test");
  std::filesystem::create_directories("saves");
  setDefaultConfig();
  initTexturesAndPalette();
  fs_ready = true;
  if (!initNewWorld()) {
    std::fprintf(stderr, "[D0] initNewWorld() failed\n");
    return 1;
  }
  std::memset(native_framebuffer, 0, sizeof(native_framebuffer));
  engineRenderViewport();
  uint32_t hash = 2166136261u;
  for (uint16_t px : native_framebuffer) {
    hash = (hash ^ (uint8_t)px) * 16777619u;
    hash = (hash ^ (uint8_t)(px >> 8)) * 16777619u;
  }
  std::printf("[D0] world initialized; framebuffer hash=%08lx\n", (unsigned long)hash);
  if (!hash) return 2;

  // Persistence round-trip: place a distinctive block in a resident spawn
  // subchunk, flush it through the engine's verified R55 save path, discard
  // the in-memory world, then restore from committed metadata/region files.
  const int tx = (int)player.x;
  const int tz = (int)player.z;
  const int ty = (int)player.y + 2;
  constexpr uint8_t TEST_BLOCK = 7;
  if (!worldSetVoxel(tx, ty, tz, TEST_BLOCK, false)) {
    std::fprintf(stderr, "[D0] persistence edit failed at %d,%d,%d\n", tx, ty, tz);
    return 3;
  }
  if (!saveFullWorldStateToFlash(false)) {
    std::fprintf(stderr, "[D0] persistence save failed\n");
    return 4;
  }
  std::printf("[D0] saved test voxel at %d,%d,%d\n", tx, ty, tz);

  releasePlaneLanes();
  if (!resetPoolAndGrid()) {
    std::fprintf(stderr, "[D0] pool reset before reload failed\n");
    return 5;
  }
  if (!continueSavedWorld()) {
    std::fprintf(stderr, "[D0] saved-world reload failed\n");
    return 6;
  }
  const uint8_t restored = worldGetVoxel(tx, ty, tz);
  if (restored != TEST_BLOCK) {
    std::fprintf(stderr, "[D0] persistence mismatch: expected %u got %u\n",
      (unsigned)TEST_BLOCK, (unsigned)restored);
    return 7;
  }
  std::printf("[D0] persistence round-trip PASS block=%u\n", (unsigned)restored);
  releasePlaneLanes();
  if (subchunk_pool) { std::free(subchunk_pool); subchunk_pool = nullptr; }
  std::puts("[D0] PASS");
  return 0;
}
