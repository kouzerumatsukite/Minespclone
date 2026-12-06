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
  releasePlaneLanes();
  if (subchunk_pool) { std::free(subchunk_pool); subchunk_pool = nullptr; }
  std::puts("[D0] PASS");
  return 0;
}
