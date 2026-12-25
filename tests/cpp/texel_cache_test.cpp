// V63ht: texel cache test. Build from the repo root:
//   g++ -std=gnu++17 -O2 -DTEXEL_CACHE_STATS=1 tests/cpp/texel_cache_test.cpp -o /tmp/texel_cache_test && /tmp/texel_cache_test
// 1. texelRead() returns the flash atlas byte for every block, face and texel, in order and in random order, for Off
//    and every cache size.
// 2. For Off and every cache size (1..4 ways), renders a few views in every renderer (HDDA, V-Sweep, Plane SoA,
//    Plane AoS): the warm frame must equal the cold one and both must equal the Off (flash-only) frame. Prints the
//    hit rate per size (on 5 and 72 views) and a framebuffer hash per view for the default size.
#include "../../desktop/native_platform.h"
#include "../../firmware/minespclone/src/core/engine.h"
#include <cstdio>
#include <cstring>
#include <cstdlib>

static int failures = 0;
#define CHECK(c) do { if (!(c)) { std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #c); ++failures; } } while (0)

static uint8_t atlasByte(unsigned block, bool top, unsigned texel) {
  return (top ? top_atlas : tex_atlas).ptr(block, texel)[0];
}

static void testExact() {
  for (unsigned ways = 0; ways <= TEXEL_CACHE_MAX_WAYS; ++ways) {
    texel_cache_ways = (uint8_t)ways;
    texelCacheApply();
    CHECK(texel_cache_ways == ways);
    CHECK((texel_cache_tag != nullptr) == (ways != 0));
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
    // No real entry may look empty, and every way of a set holds a different face.
    for (unsigned i = 0; i < ways * TEXEL_CACHE_SETS; ++i) CHECK(texel_cache_tag[i] < 32U);
    for (unsigned set = 0; set < TEXEL_CACHE_SETS; ++set)
      for (unsigned a = 0; a < ways; ++a)
        for (unsigned c = a + 1; c < ways; ++c)
          CHECK(texel_cache_tag[a * TEXEL_CACHE_SETS + set] != texel_cache_tag[c * TEXEL_CACHE_SETS + set]);
  }
  texel_cache_ways = TEXEL_CACHE_DEFAULT_WAYS;
  texelCacheApply();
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
  g_output.render_style = RS_TEXTURE;
  if (!initNewWorld()) { std::printf("initNewWorld() failed\n"); return 1; }
  static uint16_t first[SCREEN_W * VIEW_H];
  const char *names[4] = { "HDDA", "V-Sweep", "Plane SoA", "Plane AoS" };
  const float views[][2] = { {0.65f, 0.30f}, {0.65f, -0.35f}, {2.10f, 0.05f}, {4.00f, -0.80f}, {5.30f, 0.15f} };
  // Off first: its frames are the flash-only reference every cache size must match.
  static uint32_t ref[5][4];
  for (int ways = 0; ways <= TEXEL_CACHE_MAX_WAYS; ++ways) {
    texel_cache_ways = (uint8_t)ways;
    texelCacheApply();
    std::printf("texel cache: %u way(s) x %u sets (%u B)\n", (unsigned)ways, TEXEL_CACHE_SETS, texelCacheBytes(ways));
    uint64_t allHits = 0, allMiss = 0, allLater = 0;
    for (int vi = 0; vi < 5; ++vi) {
      player.yaw = views[vi][0]; player.pitch = views[vi][1];
      for (int mode = 0; mode < 4; ++mode) {
        texelCacheReset();
        renderFrame(mode);                       // cold frame
        std::memcpy(first, native_framebuffer, sizeof(first));
#if TEXEL_CACHE_STATS
        texel_cache_hits = texel_cache_hits_later = texel_cache_misses = 0;
#endif
        renderFrame(mode);                       // warm frame, as in gameplay
        CHECK(std::memcmp(first, native_framebuffer, sizeof(first)) == 0);
        const uint32_t hash = frameHash();
        if (ways == 0) ref[vi][mode] = hash;
        CHECK(hash == ref[vi][mode]);
#if TEXEL_CACHE_STATS
        const uint32_t h = texel_cache_hits + texel_cache_hits_later, m = texel_cache_misses;
        allHits += h; allMiss += m; allLater += texel_cache_hits_later;
        if (ways == TEXEL_CACHE_DEFAULT_WAYS)
          std::printf("  yaw %.2f pitch %+.2f %-9s hash %08x  reads %6u  hit %5.1f%%  misses %5u\n", views[vi][0],
                      views[vi][1], names[mode], (unsigned)hash, (unsigned)(h + m), h + m ? 100.0 * h / (h + m) : 0.0,
                      (unsigned)m);
#else
        if (ways == TEXEL_CACHE_DEFAULT_WAYS)
          std::printf("  yaw %.2f pitch %+.2f %-9s hash %08x\n", views[vi][0], views[vi][1], names[mode], (unsigned)hash);
#endif
      }
    }
#if TEXEL_CACHE_STATS
    if (ways) {
      std::printf("  5 views: %.1f%% hits (%llu reads, %.1f%% of hits past way 0)\n",
                  100.0 * allHits / (allHits + allMiss), (unsigned long long)(allHits + allMiss),
                  allHits ? 100.0 * allLater / allHits : 0.0);
      // Wider check: 12 yaws x 3 pitches at the spawn and 5 blocks higher, warm frames, all renderers.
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
              texel_cache_hits = texel_cache_hits_later = texel_cache_misses = 0;
              renderFrame(mode);
              hits += texel_cache_hits + texel_cache_hits_later; miss += texel_cache_misses;
              if (texel_cache_misses > worst) worst = texel_cache_misses;
            }
          }
      player.y = y0;
      std::printf("  72 views x 4 renderers: %.1f%% hits, %llu misses, worst frame %u misses\n",
                  100.0 * hits / (hits + miss), (unsigned long long)miss, (unsigned)worst);
    }
#endif
  }
  texel_cache_ways = TEXEL_CACHE_DEFAULT_WAYS;
  texelCacheApply();
  releasePlaneLanes();
  if (subchunk_pool) { std::free(subchunk_pool); subchunk_pool = nullptr; }
  std::printf(failures ? "texel_cache_test: %d FAILED\n" : "texel_cache_test: ok\n", failures);
  return failures ? 1 : 0;
}
