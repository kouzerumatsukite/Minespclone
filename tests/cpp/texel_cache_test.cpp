// V63ht: texel cache test. Build from the repo root:
//   g++ -std=gnu++17 -O2 -DTEXEL_CACHE_STATS=1 tests/cpp/texel_cache_test.cpp -o /tmp/texel_cache_test && /tmp/texel_cache_test
// 1. texelRead() returns the flash atlas byte for every block, face and texel, in order and in random order.
// 2. Renders a few views in every renderer (HDDA, V-Sweep, Plane SoA, Plane AoS), checks each frame against a
//    second render after the cache was emptied, and prints the hit rate and a framebuffer hash per view.
#include "../../desktop/native_platform.h"
#include "../../firmware/minespclone/engine.h"
#include <cstdio>
#include <cstring>
#include <cstdlib>

static int failures = 0;
#define CHECK(c) do { if (!(c)) { std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #c); ++failures; } } while (0)

static uint8_t atlasByte(unsigned block, bool top, unsigned texel) {
  return (top ? top_atlas : tex_atlas).ptr(block, texel)[0];
}

static void testExact() {
  texelCacheReset();
  for (int pass = 0; pass < 2; ++pass)
    for (unsigned b = 0; b < BLOCK_COUNT; ++b)
      for (unsigned t = 0; t < 2; ++t)
        for (unsigned i = 0; i < 256; ++i) CHECK(texelRead(b, t != 0, i) == atlasByte(b, t != 0, i));
  uint32_t s = 12345;
  for (int n = 0; n < 200000; ++n) {
    s = s * 1664525U + 1013904223U;
    const unsigned b = (s >> 8) % BLOCK_COUNT, t = (s >> 13) & 1U, i = (s >> 16) & 255U;
    CHECK(texelRead(b, t != 0, i) == atlasByte(b, t != 0, i));
  }
  // No real entry may look empty.
  for (unsigned w = 0; w < 2; ++w)
    for (unsigned i = 0; i < TEXEL_CACHE_SETS; ++i) CHECK(texel_cache_tag[w][i] < 128U);
}

static void renderFrame(int mode) {
  renderer_mode = (uint8_t)mode;
  vertical_sweep = (mode == 1);
  if (mode >= 2) preparePlaneLanes(plane_width);
  engineRenderViewport();
}

static uint32_t frameHash() {
  uint32_t h = 2166136261U;
  for (int i = 0; i < SCREEN_W * VIEW_H; ++i) { h ^= native_framebuffer[i]; h *= 16777619U; }
  return h;
}

int main() {
  std::filesystem::create_directories("saves");
  setDefaultConfig();
  initTexturesAndPalette();
  testExact();
  fs_ready = true;
  cfg.interlaced_lcd = false;
  cfg.fog_enabled = true;
  render_style = RS_TEXTURE;
  if (!initNewWorld()) { std::printf("initNewWorld() failed\n"); return 1; }
  static uint16_t first[SCREEN_W * VIEW_H];
  const char *names[4] = { "HDDA", "V-Sweep", "Plane SoA", "Plane AoS" };
  const float views[][2] = { {0.65f, 0.30f}, {0.65f, -0.35f}, {2.10f, 0.05f}, {4.00f, -0.80f}, {5.30f, 0.15f} };
  std::printf("texel cache: %u sets x 2 ways of 4 texels (%u B)\n", TEXEL_CACHE_SETS,
              (unsigned)(sizeof(texel_cache_word) + sizeof(texel_cache_tag)));
  uint64_t allHits = 0, allMiss = 0, allWay1 = 0;
  for (const auto &v : views) {
    player.yaw = v[0]; player.pitch = v[1];
    for (int mode = 0; mode < 4; ++mode) {
      texelCacheReset();
      renderFrame(mode);                       // cold frame
      std::memcpy(first, native_framebuffer, sizeof(first));
#if TEXEL_CACHE_STATS
      texel_cache_hits = texel_cache_hits_way1 = texel_cache_misses = 0;
#endif
      renderFrame(mode);                       // warm frame, as in gameplay
      CHECK(std::memcmp(first, native_framebuffer, sizeof(first)) == 0);
#if TEXEL_CACHE_STATS
      const uint32_t h = texel_cache_hits + texel_cache_hits_way1, m = texel_cache_misses;
      allWay1 += texel_cache_hits_way1;
      allHits += h; allMiss += m;
      std::printf("  yaw %.2f pitch %+.2f %-9s hash %08x  reads %6u  hit %5.1f%%  misses %5u\n", v[0], v[1], names[mode],
                  (unsigned)frameHash(), (unsigned)(h + m), h + m ? 100.0 * h / (h + m) : 0.0, (unsigned)m);
#else
      std::printf("  yaw %.2f pitch %+.2f %-9s hash %08x\n", v[0], v[1], names[mode], (unsigned)frameHash());
#endif
    }
  }
#if TEXEL_CACHE_STATS
  std::printf("all views: %.1f%% hits (%llu reads, %.1f%% of hits in way 1)\n",
              allHits + allMiss ? 100.0 * allHits / (allHits + allMiss) : 0.0, (unsigned long long)(allHits + allMiss),
              allHits ? 100.0 * allWay1 / allHits : 0.0);
  // Wider check: 12 yaws x 3 pitches at the spawn and 5 blocks higher, warm frames, all renderers.
  {
    const float y0 = player.y;
    uint64_t hits = 0, miss = 0;
    uint32_t worst = 0;
    for (int up = 0; up < 2; ++up)
      for (int yi = 0; yi < 12; ++yi)
        for (int pi = 0; pi < 3; ++pi) {
          player.y = y0 + up * 5; player.yaw = yi * 0.5236f + 0.1f; player.pitch = (pi - 1) * 0.45f;
          for (int mode = 0; mode < 4; ++mode) {
            texelCacheReset();
            renderFrame(mode);
            texel_cache_hits = texel_cache_hits_way1 = texel_cache_misses = 0;
            renderFrame(mode);
            hits += texel_cache_hits + texel_cache_hits_way1; miss += texel_cache_misses;
            if (texel_cache_misses > worst) worst = texel_cache_misses;
          }
        }
    player.y = y0;
    std::printf("72 views x 4 renderers: %.1f%% hits, %llu misses, worst frame %u misses\n",
                100.0 * hits / (hits + miss), (unsigned long long)miss, (unsigned)worst);
  }
#endif
  releasePlaneLanes();
  if (subchunk_pool) { std::free(subchunk_pool); subchunk_pool = nullptr; }
  std::printf(failures ? "texel_cache_test: %d FAILED\n" : "texel_cache_test: ok\n", failures);
  return failures ? 1 : 0;
}
