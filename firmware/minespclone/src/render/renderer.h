#pragma once
#include "../core/iram_tiers.h"
// Texture atlas, traversal algorithms and viewport dispatch; requires world.h.
// Device builds profile V-Sweep with the CPU cycle counter (a few cycles per call, ~1 ms per frame in total; reported
// with OLED gameplay): shade = texture/fog colour of hit pixels, sky = sky fill, yield = platformYield() in the renderer.
// V63bs: compiled into every device build, counted only while the game is on the OLED (output_on_oled).
#if MINESPCLONE_SSD1306_MENU_ONLY || defined(ESP8266) || defined(ESP32)
struct RenderProf { uint32_t shade_cyc, sky_cyc, yield_cyc, dither_cyc, hits; };
static RenderProf render_prof = {};
#define RPROF_T0(v) const uint32_t v = output_on_oled ? ESP.getCycleCount() : 0u
#define RPROF_ADD(v, field) do { if (output_on_oled) render_prof.field += ESP.getCycleCount() - (v); } while (0)
#else
#define RPROF_T0(v) ((void)0)
#define RPROF_ADD(v, field) ((void)0)
#endif
// Compile-time 16x16 procedural texture atlases. ENGINE_FLASH keeps these
// immutable tables in program flash on ESP targets instead of consuming DRAM.
template<size_t N>
struct AtlasByteRow {
  uint8_t values[N];
  constexpr uint8_t operator[](size_t i) const { return values[i]; }
};

template<size_t N>
struct AtlasTable {
  AtlasByteRow<256> rows[N];
  constexpr const AtlasByteRow<256>& operator[](size_t i) const { return rows[i]; }
  constexpr const uint8_t* ptr(size_t block, size_t pixel) const { return &rows[block].values[pixel]; }
};

template<size_t... I> struct AtlasIndexSequence {};
template<size_t N, size_t... I>
struct AtlasMakeIndexSequence : AtlasMakeIndexSequence<N - 1, N - 1, I...> {};
template<size_t... I>
struct AtlasMakeIndexSequence<0, I...> { typedef AtlasIndexSequence<I...> type; };

static constexpr uint8_t atlasGrassGreen(unsigned x, unsigned y) {
  return (hash2d(x, y, 42) & 3U) == 0 ? 8 : ((hash2d(x, y, 42) & 1U) ? 7 : 6);
}
static constexpr uint8_t atlasDirtBase(unsigned x, unsigned y) {
  return (hash2d(x, y, 42) & 3U) == 0 ? 4 : 5;
}
static constexpr unsigned atlasIntegerSqrt(unsigned n, unsigned root = 0) {
  return (root + 1U) * (root + 1U) > n ? root : atlasIntegerSqrt(n, root + 1U);
}
static constexpr unsigned atlasAbsFromSeven(unsigned v) { return v > 7U ? v - 7U : 7U - v; }
static constexpr unsigned atlasWoodRing(unsigned x, unsigned y) {
  return atlasIntegerSqrt(atlasAbsFromSeven(x) * atlasAbsFromSeven(x) +
                          atlasAbsFromSeven(y) * atlasAbsFromSeven(y));
}
static constexpr uint8_t atlasWoodTopPixel(unsigned x, unsigned y) {
  return atlasWoodRing(x, y) % 3U == 0 ? 13 : ((atlasWoodRing(x, y) & 1U) ? 20 : 21);
}
// V63hk / V64aj: glass = light frame (22), pale blue pane (25), two white glints (26).
// Cutout transparency in RS_TEXTURE: frame (22) and glints (26) stay opaque; pane (25) and shared
// faces between adjacent glass blocks let rays pass through in all four renderers.
static constexpr uint8_t GLASS_PANE_PAL = 25;
static constexpr bool atlasEdge(unsigned x, unsigned y) { return x == 0 || x == 15 || y == 0 || y == 15; }
static constexpr uint8_t atlasGlassPixel(unsigned x, unsigned y) {
  return atlasEdge(x, y) ? 22 :
         (((x + y) == 6 || (x + y) == 7) && x >= 2 && x <= 6) || ((x + y) == 13 && x >= 7 && x <= 10) ? 26 : GLASS_PANE_PAL;
}
// V63hk: cactus side = vertical ribs (groove 27, body 28, ridge 29) with sparse pale spines (10) on the ridges;
// top = dark rim (27), body (28), lighter core (29) with a few pale flecks (10).
static constexpr uint8_t atlasCactusSidePixel(unsigned x, unsigned y) {
  return (x & 3U) == 0 ? 27 : (x & 3U) == 2 ? ((hash2d(x, y, 91) & 7U) == 0 ? 10 : 29) : 28;
}
static constexpr uint8_t atlasCactusTopPixel(unsigned x, unsigned y) {
  return atlasEdge(x, y) ? 27 :
         (x < 3 || x > 12 || y < 3 || y > 12) ? 28 : ((hash2d(x, y, 91) & 7U) == 0 ? 10 : 29);
}
// ID 11 replaces the old placeable cloud block; sky clouds retain their own palette.
static constexpr uint8_t atlasLavaPixel(unsigned x, unsigned y) {
  return ((x + 2U*y + (hash2d(x/2U,y/2U,117) & 3U)) & 7U) < 3U ? 31 : 30;
}
static constexpr uint8_t atlasSidePixel(unsigned block, unsigned x, unsigned y) {
  return block == BLOCK_AIR ? 24 :
         block == BLOCK_BEDROCK ? ((hash2d(x, y, 42) & 3U) == 0 ? 0 : ((hash2d(x, y, 42) & 1U) ? 1 : 2)) :
         block == BLOCK_STONE ? (((x + (hash2d(x, y, 42) & 3U)) & 3U) == 0 ? 2 : 3) :
         block == BLOCK_DIRT ? atlasDirtBase(x, y) :
         block == BLOCK_GRASS ? ((y < 4 || (y == 4 && ((hash2d(x, 4, 77) & 3U) != 0))) ? atlasGrassGreen(x, y) : atlasDirtBase(x, y)) :
         block == BLOCK_SAND ? ((hash2d(x, y, 42) & 3U) == 0 ? 9 : 10) :
         block == BLOCK_WATER ? (((x + y * 2U + (hash2d(x, y, 42) & 1U)) & 3U) == 0 ? 12 : 11) :
         block == BLOCK_WOOD ? (((x + (hash2d(x, y, 42) & 1U)) & 3U) == 0 ? 13 : 14) :
         block == BLOCK_LEAVES ? ((hash2d(x, y, 42) & 3U) == 0 ? 15 : ((hash2d(x, y, 42) & 1U) ? 16 : 17)) :
         block == BLOCK_COBBLESTONE ? (((y % 4U) == 0 || ((x + (y / 4U) * 3U) % 5U) == 0) ? 2 : ((hash2d(x, y, 42) & 1U) ? 18 : 19)) :
         block == BLOCK_PLANKS ? (((y % 4U) == 0 || x == ((y / 4U) * 7U) % 16U) ? 13 : ((hash2d(x, y, 42) & 1U) ? 20 : 21)) :
         block == BLOCK_LAVA ? atlasLavaPixel(x, y) :
         block == BLOCK_SNOW ? ((hash2d(x, y, 42) & 7U) == 0 ? 22 : 26) :
         block == BLOCK_ICE ? ((hash2d(x, y, 42) & 3U) == 0 ? 25 : 24) :
         block == BLOCK_GLASS ? atlasGlassPixel(x, y) :
         block == BLOCK_CACTUS ? atlasCactusSidePixel(x, y) : 0;
}
static constexpr uint8_t atlasTopPixel(unsigned block, unsigned x, unsigned y) {
  return block == BLOCK_GRASS ? atlasGrassGreen(x, y) :
         block == BLOCK_DIRT ? atlasDirtBase(x, y) :
         block == BLOCK_WOOD ? atlasWoodTopPixel(x, y) :
         block == BLOCK_LAVA ? atlasLavaPixel(x, y) :
         block == BLOCK_CACTUS ? atlasCactusTopPixel(x, y) :
         block == BLOCK_BEDROCK || block == BLOCK_STONE || block == BLOCK_SAND ||
         block == BLOCK_WATER || block == BLOCK_LEAVES || block == BLOCK_COBBLESTONE ||
         block == BLOCK_PLANKS || block == BLOCK_SNOW || block == BLOCK_ICE || block == BLOCK_GLASS ?
         atlasSidePixel(block, x, y) : 0;
}

template<size_t Block, size_t... I>
static constexpr AtlasByteRow<sizeof...(I)> makeAtlasSideRow(AtlasIndexSequence<I...>) {
  return {{ atlasSidePixel(Block, unsigned(I & 15U), unsigned(I >> 4))... }};
}
template<size_t Block, size_t... I>
static constexpr AtlasByteRow<sizeof...(I)> makeAtlasTopRow(AtlasIndexSequence<I...>) {
  return {{ atlasTopPixel(Block, unsigned(I & 15U), unsigned(I >> 4))... }};
}
template<size_t... B>
static constexpr AtlasTable<sizeof...(B)> makeAtlasSide(AtlasIndexSequence<B...>) {
  return {{ makeAtlasSideRow<B>(typename AtlasMakeIndexSequence<256>::type())... }};
}
template<size_t... B>
static constexpr AtlasTable<sizeof...(B)> makeAtlasTop(AtlasIndexSequence<B...>) {
  return {{ makeAtlasTopRow<B>(typename AtlasMakeIndexSequence<256>::type())... }};
}

static constexpr AtlasTable<BLOCK_COUNT> tex_atlas ENGINE_FLASH =
    makeAtlasSide(typename AtlasMakeIndexSequence<BLOCK_COUNT>::type());
static constexpr AtlasTable<BLOCK_COUNT> top_atlas ENGINE_FLASH =
    makeAtlasTop(typename AtlasMakeIndexSequence<BLOCK_COUNT>::type());
static uint16_t palette_lut[4][32];
// V63ht: texel cache. Every textured pixel used to read its palette index straight from the 8 KB atlases in flash
// (tex_atlas / top_atlas): on the ESP8266 each read goes through the 32 KB flash cache that the code shares, and a
// miss refills a whole line over SPI. Like the plane sweep's voxel cache, a small table in RAM now keeps the texels
// on screen. An entry holds one 4-texel word of a face (4 neighbouring u in one row) and a tag, the face (top * 16 +
// block). A hit returns exactly the flash byte.
// 64 sets: set = word index (0..63) of the face. Textures tile, so every grass block on screen shares the same sets.
// Each set has 1..4 ways, way 0 the most recently used (exact LRU): a view usually shows 2-4 faces (grass top + dirt
// side + stone ...), and with one way those faces evicted each other's words every frame. Hits on 72 host views:
// 1 way 91.5 %, 2 ways 98.2 %, 3 ways 99.5 %, 4 ways 99.9 %. (Hashed sets, 2x2 / column words and 8-texel entries
// were tried and were no better for the same RAM.)
// Render > Texture Cache picks Off / 1..4 ways (EEPROM +24, default 2 ways = 640 B). The table is on the heap, so Off
// and smaller sizes give the RAM back (the world pool is sized from free heap when a world starts). The tracers
// inline only the way-0 test; the other ways and the flash refill sit in texelCacheSlow().
#ifndef TEXEL_CACHE_STATS
#define TEXEL_CACHE_STATS 0
#endif
#define TEXEL_CACHE_SETS 64U
enum : uint8_t { TEXEL_CACHE_MAX_WAYS = 4, TEXEL_CACHE_DEFAULT_WAYS = 2 };
static uint8_t texel_cache_ways = TEXEL_CACHE_DEFAULT_WAYS;   // wanted (menu / EEPROM); 0 = Off
static uint8_t texel_cache_live_ways = 0;                     // allocated
static uint32_t* texel_cache_word = nullptr;   // [way * 64 + set]
static uint8_t* texel_cache_tag = nullptr;     // [way * 64 + set], 0xFF = empty (real tags are below 32); null = Off
#if TEXEL_CACHE_STATS
static uint32_t texel_cache_hits = 0, texel_cache_hits_later = 0, texel_cache_misses = 0;
#define TEXEL_CACHE_COUNT(v) (++(v))
#else
#define TEXEL_CACHE_COUNT(v) ((void)0)
#endif
static inline unsigned texelCacheBytes(unsigned ways) { return ways * TEXEL_CACHE_SETS * 5U; }
static inline void texelCacheReset() {
  if (texel_cache_tag) memset(texel_cache_tag, 0xff, texel_cache_live_ways * TEXEL_CACHE_SETS);
}
// (Re)allocate for texel_cache_ways. If the heap can't give that much, fewer ways (down to Off) are used and
// texel_cache_ways says so.
static void texelCacheApply() {
  if (texel_cache_ways > TEXEL_CACHE_MAX_WAYS) texel_cache_ways = TEXEL_CACHE_DEFAULT_WAYS;
  if (texel_cache_tag && texel_cache_live_ways == texel_cache_ways) return;
  free(texel_cache_word);
  texel_cache_word = nullptr; texel_cache_tag = nullptr; texel_cache_live_ways = 0;
  for (unsigned ways = texel_cache_ways; ways > 0; --ways) {
    uint32_t* mem = (uint32_t*)malloc(texelCacheBytes(ways));
    if (!mem) continue;
    texel_cache_word = mem;
    texel_cache_tag = (uint8_t*)(mem + ways * TEXEL_CACHE_SETS);
    texel_cache_live_ways = (uint8_t)ways;
    break;
  }
  if (texel_cache_live_ways != texel_cache_ways)
    platformLog("[RENDER] texture cache: %u ways wanted, %u fit in the heap\n", (unsigned)texel_cache_ways,
                (unsigned)texel_cache_live_ways);
  texel_cache_ways = texel_cache_live_ways;
  texelCacheReset();
}
// Way 0 missed. A hit in way k moves it to way 0 (ways 0..k-1 shift down one); a miss drops the last way, shifts the
// rest down and reads the 4-texel word from flash into way 0 (4 byte reads: the atlas rows are not 4-byte aligned).
static uint32_t __attribute__((noinline)) IRAM_TIER2 texelCacheSlow(const uint8_t *src, unsigned set, unsigned tag) {
  unsigned k = 1;
  const unsigned n = texel_cache_live_ways;
  while (k < n && texel_cache_tag[k * TEXEL_CACHE_SETS + set] != tag) ++k;
  uint32_t w;
  if (k < n) {
    TEXEL_CACHE_COUNT(texel_cache_hits_later);
    w = texel_cache_word[k * TEXEL_CACHE_SETS + set];
  } else {
    TEXEL_CACHE_COUNT(texel_cache_misses);
    k = n - 1;
    w = (uint32_t)platformReadByte(src) | ((uint32_t)platformReadByte(src + 1) << 8) |
        ((uint32_t)platformReadByte(src + 2) << 16) | ((uint32_t)platformReadByte(src + 3) << 24);
  }
  for (; k > 0; --k) {
    texel_cache_word[k * TEXEL_CACHE_SETS + set] = texel_cache_word[(k - 1) * TEXEL_CACHE_SETS + set];
    texel_cache_tag[k * TEXEL_CACHE_SETS + set] = texel_cache_tag[(k - 1) * TEXEL_CACHE_SETS + set];
  }
  texel_cache_word[set] = w;
  texel_cache_tag[set] = (uint8_t)tag;
  return w;
}
// texel = (v << 4) | u inside the 16x16 face.
static inline __attribute__((always_inline)) uint8_t texelRead(unsigned block, bool top, unsigned texel) {
  const uint8_t* tags = texel_cache_tag;
  if (!tags) return platformReadByte((top ? top_atlas : tex_atlas).ptr(block, texel));   // Off
  const unsigned tag = (top ? 16U : 0U) | block;
  const unsigned set = texel >> 2;
  uint32_t w;
  if (tags[set] == tag) {
    TEXEL_CACHE_COUNT(texel_cache_hits);
    w = texel_cache_word[set];
  } else {
    w = texelCacheSlow((top ? top_atlas : tex_atlas).ptr(block, texel & ~3U), set, tag);
  }
  return (uint8_t)(w >> ((texel & 3U) << 3));
}
#include "render_output.h"
// Global visual mode; no voxel or chunk lighting storage.
static bool sky_night_mode = false;
static inline uint16_t nightSkyColor(int32_t slope) {
  return slope > 7500 ? uint16_t(0x08C6) : uint16_t(0x21CB);
}
static inline uint16_t skyColor(int32_t slope) {
  return sky_night_mode ? nightSkyColor(slope) : palette_lut[0][slope > 7500 ? 24 : 25];
}
// Sky colour for a ray that leaves the world; non-texture output modes use black.
static inline uint16_t renderSky(int32_t slope) {
  return render_style == RS_TEXTURE ? skyColor(slope) : (uint16_t)0;
}

// V63hr: sky clouds. A layer CLOUD_GAP blocks above the world top, seen from below by rays that leave the world going
// up. The ray parameter to the layer depends only on the ray's Y direction, which every renderer already has per
// screen row with its reciprocal (no camera roll), so the layer needs no division: one multiply gives the parameter,
// two more give where the ray meets the layer, then one bit test in a 32x32 map (128 B of flash, 4x4-block cells,
// repeats every 128 blocks). Clouds fade into the sky between CLOUD_NEAR and CLOUD_FAR (ray parameter in blocks)
// through an 8-step colour table in flash, which also hides shimmer near the horizon.
// Modes: Off (plain sky), Fast (flat layer) and Fancy (a slab CLOUD_THICK blocks deep: the ray is followed from the
// bottom face to the top face across the 4x4 cells, so a cloud shows its underside or an X / Z side in its own
// shade). Everything stays 32-bit: the ESP8266 has no high-word multiply, so a 64-bit product is a library call.
// The map is anchored to world coordinates (stream offset), so clouds don't jump when the world recentres.
// Texture output only.
enum : uint8_t { CLOUD_OFF = 0, CLOUD_FAST = 1, CLOUD_FANCY = 2, CLOUD_MODE_COUNT = 3 };
static uint8_t sky_cloud_mode = CLOUD_FAST;
static constexpr int CLOUD_GAP = 6;
static constexpr int CLOUD_THICK = 4;           // Fancy slab depth in blocks (one cell)
static constexpr int CLOUD_CELL_SHIFT = 2;
static constexpr int32_t CLOUD_NEAR = 48, CLOUD_FAR = 112;   // CLOUD_FAR - CLOUD_NEAR = 8 fade steps of 8 blocks
static_assert(CLOUD_FAR - CLOUD_NEAR == 64, "cloud fade uses 8 steps of 8 blocks");
static_assert((CLOUD_FAR << 8) < 65536, "V-Sweep keeps the per-row cloud parameter in uint16");
static constexpr int cloudLattice(int x, int y, int n) { return int(hash2d(x & (n - 1), y & (n - 1), 77) & 255); }
static constexpr int cloudLerp(int a, int b, int t, int n) { return a * (n - t) + b * t; }
// Two octaves of value noise on the 32x32 map: an 8x8 lattice (weight 2) and a 16x16 lattice (weight 1).
static constexpr int cloudCoarse(int x, int y) {
  return cloudLerp(cloudLerp(cloudLattice(x >> 2, y >> 2, 8), cloudLattice((x >> 2) + 1, y >> 2, 8), x & 3, 4),
                   cloudLerp(cloudLattice(x >> 2, (y >> 2) + 1, 8), cloudLattice((x >> 2) + 1, (y >> 2) + 1, 8), x & 3, 4),
                   y & 3, 4);   // 0..255 x 16
}
static constexpr int cloudFine(int x, int y) {
  return cloudLerp(cloudLerp(cloudLattice(x >> 1, y >> 1, 16), cloudLattice((x >> 1) + 1, y >> 1, 16), x & 1, 2),
                   cloudLerp(cloudLattice(x >> 1, (y >> 1) + 1, 16), cloudLattice((x >> 1) + 1, (y >> 1) + 1, 16), x & 1, 2),
                   y & 1, 2);   // 0..255 x 4
}
static constexpr int CLOUD_THRESHOLD = 13 * 255;   // of 0..24*255; about a third of the sky is cloud
static constexpr uint32_t cloudMapRow(int y, int x = 0) {
  return x == 32 ? 0u
       : ((cloudCoarse(x, y) + cloudFine(x, y) * 2 > CLOUD_THRESHOLD ? 1u : 0u) << x) | cloudMapRow(y, x + 1);
}
struct CloudMap { uint32_t rows[32]; };
template<size_t... I>
static constexpr CloudMap makeCloudMap(AtlasIndexSequence<I...>) { return CloudMap{{cloudMapRow(int(I))...}}; }
static constexpr CloudMap cloud_map ENGINE_FLASH = makeCloudMap(typename AtlasMakeIndexSequence<32>::type());
// Faded colours in flash: [face][sky colour 24 / 25][fade step], one per 32-bit word (flash reads are 32-bit).
// Faces: flat layer, Fancy underside, Fancy X side, Fancy Z side (shades of cloud colour 23).
enum : uint8_t { CLOUD_FACE_FLAT = 0, CLOUD_FACE_UNDER = 1, CLOUD_FACE_X = 2, CLOUD_FACE_Z = 3 };
static constexpr int cloud_face_shade[4] = { 256, 206, 238, 224 };
static constexpr uint8_t base_rgb_cloud[3][3] = { { 242, 245, 249 }, { 135, 206, 250 }, { 186, 230, 253 } };   // base_rgb 23, 24, 25
static constexpr uint8_t night_rgb_cloud[3][3] = { { 89, 112, 147 }, { 8, 24, 48 }, { 32, 56, 88 } };
static constexpr uint32_t cloudRgb565(int r, int g, int b) {
  return ((uint32_t)(r & 0xF8) << 8) | ((uint32_t)(g & 0xFC) << 3) | ((uint32_t)b >> 3);
}
static constexpr int cloudChannel(int face, int sky, int step, int ch, bool night=false) {
  return ((((int)(night ? night_rgb_cloud[0][ch] : base_rgb_cloud[0][ch]) * cloud_face_shade[face]) >> 8) * (8 - step) + (int)(night ? night_rgb_cloud[1 + sky][ch] : base_rgb_cloud[1 + sky][ch]) * step) >> 3;
}
static constexpr uint32_t cloudFadeEntry(int i, bool night=false) {   // i = face * 16 + sky * 8 + step
  return cloudRgb565(cloudChannel(i >> 4, (i >> 3) & 1, i & 7, 0, night), cloudChannel(i >> 4, (i >> 3) & 1, i & 7, 1, night),
                     cloudChannel(i >> 4, (i >> 3) & 1, i & 7, 2, night));
}
struct CloudFade { uint32_t c[64]; };
template<size_t... I>
static constexpr CloudFade makeCloudFade(AtlasIndexSequence<I...>, bool night=false) { return CloudFade{{cloudFadeEntry(int(I),night)...}}; }
static constexpr CloudFade cloud_fade ENGINE_FLASH = makeCloudFade(typename AtlasMakeIndexSequence<64>::type());
static constexpr CloudFade night_cloud_fade ENGINE_FLASH = makeCloudFade(typename AtlasMakeIndexSequence<64>::type(), true);
static int32_t cloud_row_t = 0;     // HDDA: ray parameter to the layer for the row being traced, 0 = none
static int32_t cloud_thick_t = 0;   // Fancy: ray parameter across the slab for the latest cloudRayT (Q8)
static int32_t cloud_origin_x = 0, cloud_origin_z = 0;   // world anchor (stream offset mod 128 blocks), Q20
// Drift: the clouds move east (+X) by CLOUD_DRIFT_Q20_PER_S, stepped with game time by cloudDriftStep() in the
// physics step, so a frame and the single rays traced for it always agree. Q20 blocks, wrapped at the map period.
static constexpr int32_t CLOUD_DRIFT_Q20_PER_S = 671089;                  // 0.64 blocks per second
static constexpr int32_t CLOUD_PERIOD_MASK = (128 << FP_SHIFT) - 1;      // 32 cells x 4 blocks
static int32_t cloud_drift_x = 0;
static inline void cloudDriftStep(float dt) {
  if (!(dt > 0.0f)) return;
  if (dt > 0.25f) dt = 0.25f;                                           // a long pause doesn't jump the sky
  cloud_drift_x = (cloud_drift_x + (int32_t)(dt * (float)CLOUD_DRIFT_Q20_PER_S)) & CLOUD_PERIOD_MASK;
}

static inline bool cloudsActive() { return sky_cloud_mode != CLOUD_OFF && render_style == RS_TEXTURE; }
static inline void cloudFrameSetup() {
  cloud_origin_x = (((stream_offset_x & 127) << FP_SHIFT) - cloud_drift_x) & CLOUD_PERIOD_MASK;
  cloud_origin_z = (stream_offset_z & 127) << FP_SHIFT;
}
// Ray parameter to the cloud layer for a ray going up, in Q8 blocks (same scale as the renderer's t), or 0 when the
// ray doesn't reach the layer before CLOUD_FAR. inv is the renderer's reciprocal of the Y slope with invFrac
// fraction bits: HDDA / plane sweeps 2^36/|dy| (20), V-Sweep 2^32/|slope| (16). Height is kept to 1/16 block,
// which moves a far cloud edge by well under a block. Also sets cloud_thick_t, the parameter across the slab.
static inline __attribute__((always_inline)) void cloudSetThick(uint32_t inv12) { cloud_thick_t = (int32_t)((CLOUD_THICK * inv12) >> 4); }   // Q12 >> 4 = Q8
// In flash (V63hr): runs once per screen row, not per pixel, so IRAM is kept for the pixel loops.
static __attribute__((noinline)) int32_t cloudRayT(int32_t eyeY, int32_t dy, uint32_t inv, int invFrac) {
  if (dy <= 0) return 0;
  const uint32_t inv12 = inv >> (invFrac - 12);                       // Q12
  if (inv12 >= ((uint32_t)CLOUD_FAR << 12)) return 0;                 // flatter than 1/112: past CLOUD_FAR
  const int32_t h = ((active_world_h + CLOUD_GAP) << 4) - (eyeY >> (FP_SHIFT - 4));   // Q4 blocks
  if (h <= 0 || h > 1023) return 0;
  const uint32_t t = ((uint32_t)h * inv12) >> 8;                       // Q4 * Q12 >> 8 = Q8
  cloudSetThick(inv12);
  return t < ((uint32_t)CLOUD_FAR << 8) ? (int32_t)t : 0;
}
static inline __attribute__((always_inline)) bool cloudCell(int32_t cx, int32_t cz) {
  return (platformReadWord(&cloud_map.rows[cz & 31]) >> (cx & 31)) & 1u;
}
// Arduino ESP8266 has almost no IRAM headroom. Keep a single flash copy of
// this day/night fade lookup rather than inlining it in every tier-1 cloud
// path. NoSDK/nonos retain the inlined implementation.
#if defined(ESP8266) && MINESPCLONE_IRAM_TIER == 1
static __attribute__((noinline)) uint16_t cloudShade(int face, int32_t t, int32_t slope) {
#else
static inline __attribute__((always_inline)) uint16_t cloudShade(int face, int32_t t, int32_t slope) {
#endif
  const int32_t near = CLOUD_NEAR << 8;
  return (uint16_t)platformReadWord(&(sky_night_mode ? night_cloud_fade : cloud_fade).c[face * 16 + (slope > 7500 ? 0 : 8) + (t <= near ? 0 : (t - near) >> 11)]);
}
// Fancy: (x, z) is where the ray enters the slab's bottom face (Q20). Walk the 4x4-block cells the ray crosses on
// its way to the top face; the first cloud cell gives its underside (entry cell) or the side the ray came through.
// The walk runs in Q8 blocks so every product fits 32 bits; picking which side comes first needs no more.
// In flash (V63hr): Fancy is an option and its cell walk is the largest cloud function, so it stays out of IRAM.
static __attribute__((noinline)) uint16_t cloudSkyFancy(uint16_t sky, int32_t t, int32_t slope,
    int32_t x, int32_t z, int32_t dx12, int32_t dz12) {
  const int sh = FP_SHIFT + CLOUD_CELL_SHIFT;
  int32_t cx = x >> sh, cz = z >> sh;
  if (cloudCell(cx, cz)) return cloudShade(CLOUD_FACE_UNDER, t, slope);
  int32_t seg = cloud_thick_t;                                          // Q8 across the slab
  const int32_t tmax = (CLOUD_FAR + 16) << 8;
  if (t + seg > tmax) seg = tmax - t;                                   // keeps the products below in 32 bits
  const int32_t ex = (x + dx12 * seg) >> sh, ez = (z + dz12 * seg) >> sh;
  int32_t rx = ex > cx ? ex - cx : cx - ex, rz = ez > cz ? ez - cz : cz - ez;   // X / Z cell edges crossed
  if (!(rx | rz)) return sky;
  const int32_t sx = dx12 >= 0 ? 1 : -1, sz = dz12 >= 0 ? 1 : -1;
  const int32_t ax = ((dx12 >= 0 ? dx12 : -dx12) * (seg >> 4)) >> 8;   // Q12 * Q4 >> 8 = Q8 blocks across the slab
  const int32_t az = ((dz12 >= 0 ? dz12 : -dz12) * (seg >> 4)) >> 8;
  const int32_t cell = 1 << (8 + CLOUD_CELL_SHIFT);                   // 4 blocks in Q8
  const int32_t fx = (x >> (FP_SHIFT - 8)) & (cell - 1), fz = (z >> (FP_SHIFT - 8)) & (cell - 1);
  // Distance to the next X / Z cell edge, cross-multiplied so the two compare without dividing.
  int32_t nx = (sx > 0 ? cell - fx : fx) * az, nz = (sz > 0 ? cell - fz : fz) * ax;
  for (int i = 0; i < 8 && (rx | rz); ++i) {
    if (rx && (!rz || nx <= nz)) {
      cx += sx; --rx; nx += cell * az;
      if (cloudCell(cx, cz)) return cloudShade(CLOUD_FACE_X, t, slope);
    } else {
      cz += sz; --rz; nz += cell * ax;
      if (cloudCell(cx, cz)) return cloudShade(CLOUD_FACE_Z, t, slope);
    }
  }
  return sky;
}
// Sky pixel with clouds: (dx, dz) is the ray's X/Z direction in Q16 with the same scale as t (Q8 from cloudRayT).
static __attribute__((noinline)) uint16_t ENGINE_IRAM cloudSky(uint16_t sky, int32_t t, int32_t slope, int32_t ox, int32_t oz, int32_t dx, int32_t dz) {
  const int32_t x = ox + cloud_origin_x + (dx >> 4) * t;               // Q12 * Q8 = Q20
  const int32_t z = oz + cloud_origin_z + (dz >> 4) * t;
  if (sky_cloud_mode == CLOUD_FANCY) return cloudSkyFancy(sky, t, slope, x, z, dx >> 4, dz >> 4);
  if (!cloudCell(x >> (FP_SHIFT + CLOUD_CELL_SHIFT), z >> (FP_SHIFT + CLOUD_CELL_SHIFT))) return sky;
  return cloudShade(CLOUD_FACE_FLAT, t, slope);
}
// Fancy row, in flash with the cell walk: the walk dominates, so two 32-bit multiplies per pixel are fine here.
static __attribute__((noinline)) void cloudSkyRowFancy(uint16_t *dst, int n, uint16_t sky, int32_t t, int32_t slope,
    int32_t ox, int32_t oz, int32_t dx, int32_t dz, int32_t stepX, int32_t stepZ) {
  const int32_t bx = ox + cloud_origin_x, bz = oz + cloud_origin_z;
  for (int i = 0; i < n; ++i, dx += stepX, dz += stepZ)
    dst[i] = cloudSkyFancy(sky, t, slope, bx + (dx >> 4) * t, bz + (dz >> 4) * t, dx >> 4, dz >> 4);
}
// A whole sky row (no terrain on it) with clouds; one shared copy for every row renderer.
static __attribute__((noinline)) void ENGINE_IRAM cloudSkyRow(uint16_t *dst, int n, uint16_t sky, int32_t t, int32_t slope,
    int32_t ox, int32_t oz, int32_t dx, int32_t dz, int32_t stepX, int32_t stepZ) {
  // Along a row t is the same, so the layer position x = ox + (dx >> 4) * t moves by adds only. stepX = 16*(stepX>>4)
  // + (stepX&15) also holds for negative steps, so each pixel adds (stepX>>4)*t, plus t once more when the low four
  // bits carry. That is exactly cloudSky's per-pixel value (a single traced ray matches its pixel), with no multiply.
  const int32_t ax = (stepX >> 4) * t, az = (stepZ >> 4) * t, lx = stepX & 15, lz = stepZ & 15;
  int32_t x = ox + cloud_origin_x + (dx >> 4) * t, z = oz + cloud_origin_z + (dz >> 4) * t;   // Q20
  int32_t rx = dx & 15, rz = dz & 15;
  const int sh = FP_SHIFT + CLOUD_CELL_SHIFT;
  if (sky_cloud_mode == CLOUD_FANCY) { cloudSkyRowFancy(dst, n, sky, t, slope, ox, oz, dx, dz, stepX, stepZ); return; }
  const uint16_t c = cloudShade(CLOUD_FACE_FLAT, t, slope);
  int32_t mz = z >> sh;
  uint32_t bits = platformReadWord(&cloud_map.rows[mz & 31]);
  for (int i = 0; i < n; ++i) {
    if ((z >> sh) != mz) { mz = z >> sh; bits = platformReadWord(&cloud_map.rows[mz & 31]); }
    dst[i] = ((bits >> ((x >> sh) & 31)) & 1u) ? c : sky;
    x += ax; rx += lx; if (rx >= 16) { rx -= 16; x += t; }
    z += az; rz += lz; if (rz >= 16) { rz -= 16; z += t; }
  }
}
static uint16_t strip_buf[SCREEN_W * STRIP_LINES];
// V64ap: the renderers push a line or column at a time; holding one display transaction for up to 8 of them (closed
// before each platformYield) saves the per-push begin/end. On the Arduino build every startWrite() re-runs
// SPIClass::setFrequency/setDataMode, which espemu's iCache profiler showed among the top flash-miss sources.
static bool render_pixels_open = false;
static inline void renderPixels(int x, int y, int w, int h, uint16_t* px) {
  if (!render_pixels_open) { platformBeginPixels(); render_pixels_open = true; }
  platformPixels(x, y, w, h, px);
}
static inline void renderPixelsClose() {
  if (render_pixels_open) { platformEndPixels(); render_pixels_open = false; }
}

// ============================================================================
// 4. PROCEDURAL 16x16 TEXTURE ATLASES & SHADED RGB565 PALETTE GENERATOR
// ============================================================================
static inline uint16_t rgb565(uint8_t r, uint8_t g, uint8_t b) {
  return ((uint16_t)(r & 0xF8) << 8) | ((uint16_t)(g & 0xFC) << 3) | (b >> 3);
}

// V63hj: natural, less saturated texture colours (owner: the old ones looked weird). Index roles: 0-2 bedrock,
// 2-3 stone, 4-5 dirt, 6-8 grass, 9-10 sand, 11-12 water, 13-14 bark (13 also wood rings / plank seams), 15-17 leaves,
// 18-19 cobblestone, 20-21 wood top / planks, 22-23 cloud, 24-25 sky (and ice), 26 snow, 27-29 cactus (V63hk: groove,
// body, ridge; a cooler green than leaves), 30-31 lava. Glass reuses 22 (frame), 25 (pane), 26 (glints).
static constexpr uint8_t base_rgb[32][3] = {
    {  40,  40,  44 }, {  62,  62,  66 }, {  96,  96,  98 }, { 126, 126, 126 },
    { 106,  76,  50 }, { 132,  95,  63 }, {  74, 118,  44 }, {  94, 144,  54 },
    { 116, 164,  68 }, { 204, 188, 140 }, { 222, 207, 158 }, {  50,  96, 168 },
    {  70, 120, 194 }, {  80,  58,  35 }, { 108,  82,  52 }, {  42,  88,  34 },
    {  58, 110,  44 }, {  78, 130,  54 }, { 116, 116, 114 }, { 140, 140, 136 },
    { 172, 138,  88 }, { 190, 156, 104 }, { 222, 228, 234 }, { 242, 245, 249 },
    { 135, 206, 250 }, { 186, 230, 253 }, { 248, 250, 252 }, {  36,  84,  56 },
    {  52, 110,  70 }, {  74, 136,  88 }, { 220,  54,  12 }, { 255, 174,  28 },
  };

static_assert(base_rgb[23][0] == base_rgb_cloud[0][0] && base_rgb[23][1] == base_rgb_cloud[0][1] && base_rgb[23][2] == base_rgb_cloud[0][2] &&
              base_rgb[24][0] == base_rgb_cloud[1][0] && base_rgb[24][2] == base_rgb_cloud[1][2] &&
              base_rgb[25][0] == base_rgb_cloud[2][0] && base_rgb[25][2] == base_rgb_cloud[2][2], "cloud colours follow base_rgb");

// Apply day/night once when the mode changes, rather than in every ray's
// hot shading path. Palette IDs/cache entries and lava brightness are unchanged.
static void rebuildRenderPalette() {
  const uint8_t shade_mul[4] = { 255, 210, 174, 134 };
  for (int s = 0; s < 4; s++) {
    for (int c = 0; c < 32; c++) {
      uint8_t r = (uint16_t(base_rgb[c][0]) * shade_mul[s]) >> 8;
      uint8_t g = (uint16_t(base_rgb[c][1]) * shade_mul[s]) >> 8;
      uint8_t b = (uint16_t(base_rgb[c][2]) * shade_mul[s]) >> 8;
      const uint16_t color = rgb565(r, g, b);
      palette_lut[s][c] = sky_night_mode && c < 30 ? uint16_t((color & 0xF7DEu) >> 1) : color;
    }
  }
}
static void setSkyNight(bool night) {
  if (sky_night_mode == night) return;
  sky_night_mode = night;
  rebuildRenderPalette();
}
static void initTexturesAndPalette() {
  texelCacheApply();   // V63ht: allocate the texture cache (Render > Texture Cache)
  texelCacheReset();
  rebuildRenderPalette();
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

static inline int IRAM_TIER2 hddaEmptySize(const SubChunk &sc, int x, int y, int z) {
  if (!sc.y_summary) return 8;
  LAB_COUNT(2); LAB_COUNT(4);
  if (!(sc.y4[((z >> 2) << 1) | (x >> 2)] & (0x0FU << (y & 4)))) return 4;
  LAB_COUNT(1); LAB_COUNT(4);
  if (!(sc.y2[((z >> 1) << 2) | (x >> 1)] & (0x03U << (y & 6)))) return 2;
  LAB_COUNT(0); LAB_COUNT(4);
  if (!(sc.vertical_mask[(z << 3) | x] & (1U << y))) return 1;
  return 0;
}

static inline int hddaChunkEmptySize(const ChunkColumn &col,int sy,int x,int y,int z) {
  if(chunkInline(col,sy)) {
    const uint8_t mask=inlineSlabMask((uint8_t)chunkSlot(col,sy));
    LAB_COUNT(2);LAB_COUNT(4);if(!(mask&(0x0FU<<(y&4))))return 4;
    LAB_COUNT(1);LAB_COUNT(4);if(!(mask&(0x03U<<(y&6))))return 2;
    LAB_COUNT(0);LAB_COUNT(4);return (mask&(1U<<y))?0:1;
  }
  if(!chunkBinaryTag(col,sy))return hddaEmptySize(chunkFull(col,sy),x,y,z);
  const auto &sc=chunkBinary(col,sy);
  if(!sc.y_summary)return 8;
  LAB_COUNT(2); LAB_COUNT(4);
  if(!(sc.y4[((z>>2)<<1)|(x>>2)]&(0x0FU<<(y&4))))return 4;
  LAB_COUNT(1); LAB_COUNT(4);
  if(!(sc.y2[((z>>1)<<2)|(x>>1)]&(0x03U<<(y&6))))return 2;
  LAB_COUNT(0); LAB_COUNT(4);
  return (binaryVertical(sc,x,z)&(1U<<y))?0:1;
}

// V41: merged 8-cube fast path. All arithmetic is bounded 32-bit.
struct CubeExit { int count[3]; int axis; int32_t dist; };
static inline int IRAM_TIER2 cubeCount8(int32_t t,int32_t d,int32_t limit) {
  if(t>limit) return 0;
  int n=0;
  if(t+(d<<2)<=limit) { t+=d<<2; n+=4; }
  if(t+(d<<1)<=limit) { t+=d<<1; n+=2; }
  if(t+d<=limit) ++n;
  return n+1;
}
static inline bool IRAM_TIER2 cubeExit8(const int p[3],const int step[3],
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
static void IRAM_TIER2 hddaSkipCube(int size, int32_t &vx, int32_t &vy, int32_t &vz,
    int32_t &tx, int32_t &ty, int32_t &tz,
    int32_t dx, int32_t dy, int32_t dz, int32_t sx, int32_t sy, int32_t sz,
    int &steps, int max_steps, int &axis, int32_t &dist) {
  if (size == 1) {
    if (ty <= tx && ty <= tz) {
      dist = ty; ty = (ty > INT32_MAX - dy) ? INT32_MAX : ty + dy; vy += sy; axis = 1;
    } else if (tx < tz) {
      dist = tx; tx = (tx > INT32_MAX - dx) ? INT32_MAX : tx + dx; vx += sx; axis = 0;
    } else {
      dist = tz; tz = (tz > INT32_MAX - dz) ? INT32_MAX : tz + dz; vz += sz; axis = 2;
    }
    ++steps;
    return;
  }
  if (size == 8) {
    if (uint32_t(tx) <= 0x3fffffffU && dx > 0 && dx <= 0x07ffffff &&
        uint32_t(ty) <= 0x3fffffffU && dy > 0 && dy <= 0x07ffffff &&
        uint32_t(tz) <= 0x3fffffffU && dz > 0 && dz <= 0x07ffffff) {
      const int cx = sx > 0 ? 8 - (vx & 7) : (vx & 7) + 1;
      const int cy = sy > 0 ? 8 - (vy & 7) : (vy & 7) + 1;
      const int cz = sz > 0 ? 8 - (vz & 7) : (vz & 7) + 1;
      const int32_t ex = tx + dx * (cx - 1), ey = ty + dy * (cy - 1), ez = tz + dz * (cz - 1);
      const int ax = (ey <= ex && ey <= ez) ? 1 : (ex < ez ? 0 : 2);
      const int32_t end = ax == 1 ? ey : (ax == 0 ? ex : ez);
      const int c0 = ax == 0 ? cx : cubeCount8(tx, dx, end - 1);
      const int c1 = ax == 1 ? cy : cubeCount8(ty, dy, end);
      const int c2 = ax == 2 ? cz : cubeCount8(tz, dz, end - (ax == 1));
      const int total = c0 + c1 + c2;
      if (total <= max_steps - steps) {
        vx += sx * c0; vy += sy * c1; vz += sz * c2;
        tx += dx * c0; ty += dy * c1; tz += dz * c2;
        steps += total; axis = ax; dist = end;
        return;
      }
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
static inline uint16_t IRAM_TIER2 blendSkyFog(uint16_t color, int32_t t, int32_t slope) {
  const int32_t end = cfg.max_ray_steps ? cfg.max_ray_steps : 1;
  const int32_t start = end >> 2;
  const int32_t d = t >> FP_SHIFT;
  if (d <= start) return color;
  const uint16_t sky = skyColor(slope);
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
// V64aj: skip interior faces between adjacent glass blocks and the eye's own voxel (noclip).
static __attribute__((noinline)) bool glassFaceHidden(int vx, int vy, int vz, int axis, int dir_sign, bool at_eye) {
  if (at_eye) return true;
  const int nx = axis == 0 ? vx - dir_sign : vx;
  const int ny = axis == 1 ? vy - dir_sign : vy;
  const int nz = axis == 2 ? vz - dir_sign : vz;
  return worldGetVoxel(nx, ny, nz) == BLOCK_GLASS;
}

// Long browser rays use real near-parallel boundary distances instead of the
// legacy 128-block sentinel. Firmware and shorter budgets keep their math.
static inline __attribute__((always_inline)) bool labLongRays() {
return cfg.max_ray_steps > 255;
}
static inline __attribute__((always_inline)) int32_t rayAxisDelta(uint32_t a,bool hdda) {
  if(labLongRays()) {
    if(!a) return INT32_MAX;
    const uint64_t d=(1ULL<<36)/a;
    return d >= INT32_MAX ? INT32_MAX : (int32_t)d;
  }
  return (a<16 || (hdda && a<512)) ? 0x07FFFFFFL : (int32_t)((1ULL<<36)/a);
}
static inline __attribute__((always_inline)) int32_t rayAxisStart(int32_t frac,int32_t delta,uint32_t a) {
  if(labLongRays()) {
    if(!a) return INT32_MAX;
    const uint64_t d=((uint64_t)frac<<16)/a;
    return d >= INT32_MAX ? INT32_MAX : (int32_t)d;
  }
  return (int32_t)(((int64_t)frac*delta)>>FP_SHIFT);
}
static inline __attribute__((always_inline)) int32_t rayAxisNext(int32_t t,int32_t delta) {
  return labLongRays() && t>INT32_MAX-delta ? INT32_MAX : t+delta;
}

template <bool FOG_ENABLED>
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

  const int32_t deltaDistX = rayAxisDelta(absX, use_hdda);
  const int32_t deltaDistZ = rayAxisDelta(absZ, use_hdda);

  int32_t vx = eyeX >> FP_SHIFT;
  int32_t vy = eyeY >> FP_SHIFT;
  int32_t vz = eyeZ >> FP_SHIFT;

  const int32_t fracX = eyeX & (FP_ONE - 1);
  const int32_t fracZ = eyeZ & (FP_ONE - 1);

  int32_t sideDistX = rayAxisStart(stepX > 0 ? FP_ONE - fracX : fracX, deltaDistX, absX);
  int32_t sideDistY = initSideDistY;
  int32_t sideDistZ = rayAxisStart(stepZ > 0 ? FP_ONE - fracZ : fracZ, deltaDistZ, absZ);

  const uint32_t boundW = (uint32_t)active_world_w;
  const uint32_t boundD = (uint32_t)active_world_d;

  int hit_axis = 0;
  int32_t dist_fp = 0;
  int steps_used = 0;

  const int worldH = active_world_h;
  const int ylo = (!out_hit && stepY<0) ? render_ylo : 0;
  const int yhi = (!out_hit && stepY>0) ? render_yhi : (vy > worldH-1 ? vy : worldH-1);
  // V64a (R0) residency metrics: one hole per ray, not for the crosshair ray (its slots count as touched).
  bool res_hole = out_hit != nullptr;
  PoolSlot res_last = INVALID_SLOT;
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
        int size = 8;
        if(sy<active_sub_y && chunkNonempty(col,sy)) {
          const PoolSlot slot = chunkSlot(col,sy);
          if (!chunkInline(col,sy) && slot != res_last) { res_last = slot; resTouchSlot(slot); }
          size = hddaChunkEmptySize(col,sy,vx&7,ly,vz&7);
        } else if (resColumnUnknown(col, sy)) {   // V64b (R1): unloaded space
          if (!res_hole) { res_hole = true; resNoteHole(); resNoteFirstUnknown(cx, cz, sy); }
          if (unknown_fog && !out_hit) goto ray_miss;   // Fog: stop here, sky / fog colour
        }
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

      if (sy>=active_sub_y || !chunkNonempty(col,sy)) {
        // Fast 8x8 2D macro-skip across empty sub-chunk within current Y-slab
        while ((vx >> 3) == cx && (vz >> 3) == cz) {
          if (labLongRays() && steps_used >= max_steps) goto ray_miss;
          if (sideDistX < sideDistZ) {
            if (sideDistX >= t_slab_end) goto advance_y_slab;
            dist_fp = sideDistX; sideDistX = rayAxisNext(sideDistX, deltaDistX); vx += stepX; hit_axis = 0;
          } else {
            if (sideDistZ >= t_slab_end) goto advance_y_slab;
            dist_fp = sideDistZ; sideDistZ = rayAxisNext(sideDistZ, deltaDistZ); vz += stepZ; hit_axis = 2;
          }
          if ((uint32_t)vx >= boundW || (uint32_t)vz >= boundD) goto ray_miss;
          steps_used++;
        }
        continue;
      }

      LAB_COUNT(5);
      const uint8_t block = chunkVoxel(col,sy,vx&7,ly,vz&7);

      if (block != BLOCK_AIR) {
        const bool glass_cutout = (!out_hit && block == BLOCK_GLASS && render_style == RS_TEXTURE);
        if (glass_cutout) {
          const int dir_sign = hit_axis == 0 ? stepX : (hit_axis == 1 ? stepY : stepZ);
          if (glassFaceHidden(vx, vy, vz, hit_axis, dir_sign, steps_used == 0)) goto advance_ray_step;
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
        const uint8_t pal_idx = texelRead(block, hit_axis == 1 && stepY < 0, (unsigned)((tex_v << 4) | tex_u));
        if (glass_cutout && pal_idx == GLASS_PANE_PAL) goto advance_ray_step;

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

        uint8_t shade = (hit_axis == 1) ? (stepY < 0 ? 0 : 3) : (hit_axis == 0 ? 1 : 2);
        LAB_RAY_TEXTURE(pal_idx);
        if (render_style != RS_TEXTURE) {
          if (render_style >= RS_VBOUND)
            return styleEdgeHit(block, shade, hit_axis, hit_axis == 0 ? stepX : hit_axis == 1 ? stepY : stepZ, vx, vy, vz, dist_fp);
          return renderStyleHit(block, shade, hit_axis, dist_fp, tex_u, tex_v, steps_used, max_steps);
        }
        const uint16_t color = palette_lut[shade][pal_idx];
        return FOG_ENABLED ? blendSkyFog(color, dist_fp, rdy) : color;
      }

    advance_ray_step:
      // Advance 1 step in 2D XZ until next crossing hits the Y-slab ceiling/floor
      if (sideDistX < sideDistZ) {
        if (sideDistX >= t_slab_end) break;
        dist_fp = sideDistX; sideDistX = rayAxisNext(sideDistX, deltaDistX); vx += stepX; hit_axis = 0;
      } else {
        if (sideDistZ >= t_slab_end) break;
        dist_fp = sideDistZ; sideDistZ = rayAxisNext(sideDistZ, deltaDistZ); vz += stepZ; hit_axis = 2;
      }
      if ((uint32_t)vx >= boundW || (uint32_t)vz >= boundD) goto ray_miss;
      steps_used++;
    }

  advance_y_slab:
    if (labLongRays() && steps_used >= max_steps) goto ray_miss;
    dist_fp = sideDistY;
    sideDistY = rayAxisNext(sideDistY, deltaDistY);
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

  const uint16_t sky = renderSky(rdy);
  return cloud_row_t ? cloudSky(sky, cloud_row_t, rdy, eyeX, eyeZ, rdx, rdz) : sky;
}

static uint16_t traceCrosshairRay(
    int32_t eyeX, int32_t eyeY, int32_t eyeZ,
    int32_t rdx,  int32_t rdy,  int32_t rdz,
    RayHit *out_hit)
{
  const int32_t stepY = (rdy >= 0) ? 1 : -1;
  const uint32_t absY = (uint32_t)(rdy >= 0 ? rdy : -rdy);
  const bool use_hdda = (renderer_mode == 0);
  const int32_t deltaDistY = rayAxisDelta(absY, use_hdda);
  const int32_t fracY = eyeY & (FP_ONE - 1);
  const int32_t initSideDistY = rayAxisStart(stepY > 0 ? FP_ONE - fracY : fracY, deltaDistY, absY);
  // V63hr: a single ray sees the same clouds as the frame's row for that direction.
  cloudFrameSetup();
  cloud_row_t = cloudsActive() && deltaDistY != 0x07FFFFFFL && (!labLongRays() || deltaDistY != INT32_MAX) ? cloudRayT(eyeY, rdy, (uint32_t)deltaDistY, 20) : 0;
  uint16_t color = cfg.fog_enabled
    ? traceRaySpecialized<true>(eyeX, eyeY, eyeZ, rdx, rdy, rdz, stepY, deltaDistY, initSideDistY, cfg.max_ray_steps, out_hit)
    : traceRaySpecialized<false>(eyeX, eyeY, eyeZ, rdx, rdy, rdz, stepY, deltaDistY, initSideDistY, cfg.max_ray_steps, out_hit);
  cloud_row_t = 0;
  return color;
}

// Rows [render_row_lo, render_row_hi) of the VIEW_H frame that reach the screen. The projection is
// unchanged (still VIEW_H rows); rows outside the window are simply not traced. Row-based renderers only
// (HDDA, V-Sweep and both plane sweeps).
static int render_row_lo = 0;
static int render_row_hi = VIEW_H;
static inline int renderRowStart(int stride_start, int stride) {
  int y = render_row_lo;
  if (stride > 1) { y = (y & ~(stride - 1)) + (stride_start & (stride - 1)); if (y < render_row_lo) y += stride; }
  return y > stride_start ? y : stride_start;
}

// V64ap: noinline so each instance keeps its own section (iram_tier3.ld places them on nosdk8266); inlined, they
// sat in engineRenderViewport(). ENGINE_IRAM is ignored by GCC on templates.
template <bool FOG_ENABLED>
static void __attribute__((noinline)) ENGINE_IRAM renderStripsSpecialized(
    int32_t eyeX, int32_t eyeY, int32_t eyeZ,
    int32_t fwdX, int32_t fwdY, int32_t fwdZ,
    int32_t rightStepX, int32_t rightStepZ,
    int32_t upStepX, int32_t upStepY, int32_t upStepZ,
    int max_steps, bool draw_xhair, bool interlaced, uint8_t field_phase)
{
  const int y_step = interlaced ? 2 : 1;
  const int y_start = interlaced ? (field_phase & 1) : 0;
  const int32_t fracY = eyeY & (FP_ONE - 1);
  const bool edgeStyle = render_style >= RS_VBOUND && edgeBegin() && render_style >= RS_VBOUND;
  const bool clouds = cloudsActive();
  const int worldH = active_world_h;

  // Edge styles compare each row with the one above; trace one row above the window so the first visible row keeps its edge.
  int first_row = renderRowStart(y_start, y_step);
  if (edgeStyle && y_step == 1 && first_row > 0) --first_row;
  for (int strip_y = first_row; strip_y < render_row_hi; strip_y += y_step) {
    uint16_t *dst = strip_buf;

    int py = strip_y;
    int32_t ny = (VIEW_H / 2) - py;

    int32_t rdx = fwdX + ny * upStepX - (SCREEN_W / 2) * rightStepX;
    int32_t rdy = fwdY + ny * upStepY;
    int32_t rdz = fwdZ + ny * upStepZ - (SCREEN_W / 2) * rightStepZ;

    // Every ray in this row shares the same Y direction (no camera roll).
    const int eyeCellY=eyeY>>FP_SHIFT;
    const int rowLo=rdy<0?render_ylo:0;
    const int rowHi=rdy>=0?render_yhi:(eyeCellY>=worldH?eyeCellY:worldH-1);
    PROF(++prof.rows);
    // Shared Y-axis DDA setup computed once per scanline (saves 127 64-bit divisions per row)
    const int32_t stepY = (rdy >= 0) ? 1 : -1;
    const uint32_t absY = (uint32_t)(rdy >= 0 ? rdy : -rdy);
    const bool use_hdda = (renderer_mode == 0);
    const int32_t deltaDistY = rayAxisDelta(absY, use_hdda);
    cloud_row_t = clouds && deltaDistY != 0x07FFFFFFL && (!labLongRays() || deltaDistY != INT32_MAX) ? cloudRayT(eyeY, rdy, (uint32_t)deltaDistY, 20) : 0;
    if((unsigned)(eyeCellY-rowLo)>(unsigned)(rowHi-rowLo)) {
      PROF(++prof.rejectedRows);
      const uint16_t sky=renderSky(rdy);
      if (cloud_row_t) { cloudSkyRow(dst,SCREEN_W,sky,cloud_row_t,rdy,eyeX,eyeZ,rdx,rdz,rightStepX,rightStepZ); dst+=SCREEN_W; }
      else for(int px=0;px<SCREEN_W;++px) *dst++=sky;
      if (edgeStyle) edgeSkyRow();
    } else {
    const int32_t initSideDistY = rayAxisStart(stepY > 0 ? FP_ONE - fracY : fracY, deltaDistY, absY);

    PROF(prof.rays+=SCREEN_W);
    EdgeLeft edgeLeft = {0, 0xFFFF, 0};
    for (int px = 0; px < SCREEN_W; px++) {
      if (edgeStyle) { style_hit_key = 0; style_hit_dist = 0xFFFF; }
      const uint16_t traced = traceRaySpecialized<FOG_ENABLED>(
          eyeX, eyeY, eyeZ, rdx, rdy, rdz, stepY, deltaDistY, initSideDistY, max_steps, nullptr);
      if (edgeStyle) edgePixel(edgeLeft, strip_buf, px, traced);
      else *dst = traced;
      ++dst;
      rdx += rightStepX;
      rdz += rightStepZ;
    }
    if (edgeStyle) edge_have_prev = true;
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

    renderPixels(0, strip_y, SCREEN_W, 1, strip_buf);
    if ((strip_y & 7) == 0) { renderPixelsClose(); platformYield(); }
  }
  renderPixelsClose();
  cloud_row_t = 0;
}


// ============================================================================
// Experimental fixed-point vertical sweep. Q12.20 positions/depth,
// Q16.16 directions. One XZ DDA per screen column.
// Intersect each unresolved ray's Y interval with a 32-bit occupancy mask.
// No floating point or division in the inner traversal loop.
// ============================================================================
static int32_t sweep_slope[VIEW_H];
static uint32_t sweep_inv_slope[VIEW_H]; // unsigned Q16.16 reciprocal

// Inclusive bit interval, clipped to the 32-bit world column.
static inline __attribute__((always_inline)) uint32_t sweepRange(int lo, int hi) {
  if (lo > hi || hi < 0 || lo > 31) return 0;
  if (lo < 0) lo = 0;
  if (hi > 31) hi = 31;
  return (~0U << lo) & (~0U >> (31 - hi));
}

// A bank is 32 Y rows. Keep one-word specialization for legacy worlds;
// taller worlds use the same sweep with two/four words and absolute Y hits.
template<unsigned N> struct SweepRows {
  uint32_t w[N]={};
  explicit operator bool() const {for(unsigned i=0;i<N;++i)if(w[i])return true;return false;}
  SweepRows operator&(const SweepRows& other) const {SweepRows r;for(unsigned i=0;i<N;++i)r.w[i]=w[i]&other.w[i];return r;}
  SweepRows operator|(const SweepRows& other) const {SweepRows r;for(unsigned i=0;i<N;++i)r.w[i]=w[i]|other.w[i];return r;}
  bool has(unsigned y) const {return y<N*32 && ((w[y>>5]>>(y&31))&1U);}
  void clear(unsigned y) {w[y>>5]&=~(1U<<(y&31));}
  int nearest(bool down) const {
    if(down){for(int i=N-1;i>=0;--i)if(w[i])return 32*i+31-__builtin_clz(w[i]);}
    else{for(unsigned i=0;i<N;++i)if(w[i])return 32*i+__builtin_ctz(w[i]);}
    return -1;
  }
  // Legacy inspector carries one 32-bit field. Fold upper banks for the
  // diagnostic visualization only; the traversal uses all words.
  uint32_t diagnostic() const {uint32_t m=0;for(unsigned i=0;i<N;++i)m|=w[i];return m;}
};
template<unsigned N> static inline SweepRows<N> sweepBankRange(int lo,int hi) {
  SweepRows<N> r;for(unsigned i=0;i<N;++i)r.w[i]=sweepRange(lo-int(i*32),hi-int(i*32));return r;
}
template<unsigned N> static inline SweepRows<N> sweepOccupancy(const ChunkColumn &col,int lx,int lz) {
  SweepRows<N> r;for(unsigned i=0;i<N;++i){unsigned bits=(&col)[i].nonempty_mask;while(bits){int sy=__builtin_ctz(bits);bits&=bits-1;
    r.w[i]|=uint32_t(chunkVertical(col,4*i+sy,lx,lz))<<(sy*8);}}return r;
}
template<unsigned N> static inline SweepRows<N> sweepUnknown(const ChunkColumn& col) {
  SweepRows<N> r;for(unsigned i=0;i<N*4;++i)if(resColumnUnknown(col,i))r.w[i/4]|=0xffU<<((i&3)*8);return r;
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
static inline int32_t IRAM_TIER2 sweepDelta(int32_t d) {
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

static inline uint16_t IRAM_TIER2 sweepShadePal(uint8_t block, uint8_t pal, int axis, int32_t slope,
                                     int32_t t, int tu, int tv, bool fog) {
  const bool top = axis == 1 && slope < 0;
  const int shade = axis == 1 ? (top ? 0 : 3) : (axis == 0 ? 1 : 2);
  if (render_style != RS_TEXTURE)
    return renderStyleHit(block, (uint8_t)shade, axis, t, (unsigned)tu, (unsigned)tv, 0, cfg.max_ray_steps);
  const uint16_t color = palette_lut[shade][pal];
  return fog ? blendSkyFog(color, t, slope) : color;
}

static inline uint16_t IRAM_TIER2 sweepShade(uint8_t block, int axis, int32_t slope,
                                  int32_t t, int32_t u, int32_t v, bool fog) {
  const int tu = (u >> (FP_SHIFT - 4)) & 15;
  const int tv = 15 - ((v >> (FP_SHIFT - 4)) & 15);
  const bool top = axis == 1 && slope < 0;
  const uint8_t pal = texelRead(block, top, (unsigned)((tv << 4) | tu));
  return sweepShadePal(block, pal, axis, slope, t, tu, tv, fog);
}

// Saturating advance of a boundary event sequence. No signed overflow.
static inline int32_t sweepAdvance(int32_t t, int32_t delta, int n) {
  const int64_t v = (int64_t)t + (int64_t)delta*n;
  return v >= 0x3fffffff ? 0x3fffffff : (int32_t)v;
}

#ifdef MINESPCLONE_YSWEEP_REGION_PROOF
#include "renderer_ysweep_region.h"
#endif

template<unsigned N> static inline SweepRows<N> sweepChunkY(const ChunkColumn &col,int size,int lx,int lz) {
  SweepRows<N> r;for(unsigned i=0;i<N;++i){unsigned bits=(&col)[i].nonempty_mask;while(bits){int sy=__builtin_ctz(bits);bits&=bits-1;
    r.w[i]|=uint32_t(chunkCoarse(col,4*i+sy,size,lx,lz))<<(sy*8);}}return r;
}

// Browser trace hooks compile away on firmware.
#ifndef LAB_SWEEP_TRACE_BEGIN
#define LAB_SWEEP_TRACE_BEGIN(...) ((void)0)
#define LAB_SWEEP_TRACE_EVENT(...) ((void)0)
#define LAB_SWEEP_TRACE_END(...) ((void)0)
#define LAB_SWEEP_TRACE_COLUMN_ENABLED(x) true
#define LAB_SWEEP_TRACE_WORD(...) ((void)0)
#define LAB_SWEEP_TRACE_END_WORD(...) ((void)0)
#endif

template<unsigned N> static __attribute__((noinline)) void sweepColumn(int32_t ox, int32_t oy, int32_t oz,
                        int32_t dx, int32_t dz, int32_t slope_step,
                        uint16_t *dst, int max_steps, bool fog, const uint16_t *cloud_t) {
  uint32_t pending[(VIEW_H + 31) / 32] = {};
  // Only rows inside the row window are resolved; rows outside never become pending, so the march
  // ends as soon as the visible rows are done (OLED gameplay shows a 48-row crop of the view).
  const int row_lo = render_row_lo, row_hi = render_row_hi;
  int remaining = row_hi - row_lo;
  RPROF_T0(rp_sky);
  // V63hr: per-row ray parameter, built once per frame. A column has one direction, so Fast is done here in
  // line: one 32-bit multiply-add per axis and a bit test; Fancy goes through cloudSky.
  const bool fancy = sky_cloud_mode == CLOUD_FANCY;
  const int32_t cx0 = ox + cloud_origin_x, cz0 = oz + cloud_origin_z, dx12 = dx >> 4, dz12 = dz >> 4;
  const int csh = FP_SHIFT + CLOUD_CELL_SHIFT;
  for (int py = row_lo; py < row_hi; ++py) {
    pending[py >> 5] |= 1U << (py & 31);
    const uint16_t sky = renderSky(sweep_slope[py]);
    const int32_t ct = cloud_t ? cloud_t[py] : 0;
    if (!ct) dst[py] = sky;
    else if (fancy) { cloudSetThick(sweep_inv_slope[py] >> 4); dst[py] = cloudSky(sky, ct, sweep_slope[py], ox, oz, dx, dz); }
    else dst[py] = cloudCell((cx0 + dx12 * ct) >> csh, (cz0 + dz12 * ct) >> csh) ? cloudShade(CLOUD_FACE_FLAT, ct, sweep_slope[py]) : sky;
  }
  RPROF_ADD(rp_sky, sky_cyc);
  LAB_SWEEP_TRACE_BEGIN(ox,oy,oz,dx,dz,sweep_slope);
  int vx = ox >> FP_SHIFT, vz = oz >> FP_SHIFT;
  const int ey = oy >> FP_SHIFT;
  if (ey < 0) return;//if ((unsigned)ey >= (unsigned)active_world_h) return;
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
  int first = row_lo, last = row_hi - 1;
  const int32_t depthLimit = max_steps * FP_ONE;
  int cachedX[3] = {-1,-1,-1}, cachedZ[3] = {-1,-1,-1};
#ifdef MINESPCLONE_YSWEEP_REGION_PROOF
  int cachedRegionX=-2,cachedRegionZ=-2;
#endif
  uint8_t yieldCounter = 0;
  bool res_hole = false;   // V64a (R0): this screen column already counted as a hole
  while (enter < depthLimit && remaining &&
       (unsigned)vx < (unsigned)active_world_w &&
       (unsigned)vz < (unsigned)active_world_d) {
    if (++yieldCounter == 0U) {
      platformYield();
#ifdef MINESPCLONE_YSWEEP_REGION_PROOF
      if(ysweep_regions.afterYield())cachedRegionX=cachedRegionZ=-2;
#endif
    }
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
            if (slope <= 0 || (eye36 < ceiling36 && eye36 + (int64_t)slope * enter < ceiling36)) break;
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
#ifdef MINESPCLONE_YSWEEP_REGION_PROOF
      if(ysweep_regions.cells){
        const int rx=(vx-ysweep_regions.firstX)>>5,rz=(vz-ysweep_regions.firstZ)>>5;
        if(rx!=cachedRegionX||rz!=cachedRegionZ){
          cachedRegionX=rx;cachedRegionZ=rz;
          const uint8_t proof=ysweep_regions.get(rx,rz);
          if(proof&15U){
            const int lx=vx-ysweep_regions.firstX-32*rx,lz=vz-ysweep_regions.firstZ-32*rz;
            const int nx=sx>0?32-lx:lx+1,nz=sz>0?32-lz:lz+1;
            const int32_t bx=sweepAdvance(tx,ddx,nx-1),bz=sweepAdvance(tz,ddz,nz-1);
            const bool xWins=bx<bz;const int32_t boundary=xWins?bx:bz;
            const int32_t end=boundary<depthLimit?boundary:depthLimit;
            const int64_t lowA=eye36+(int64_t)sweep_slope[last]*enter,lowB=eye36+(int64_t)sweep_slope[last]*end;
            const int64_t highA=eye36+(int64_t)sweep_slope[first]*enter,highB=eye36+(int64_t)sweep_slope[first]*end;
            const int lo=(int)(((lowA<lowB?lowA:lowB)-1)>>36),hi=(int)((highA>highB?highA:highB)>>36);
            unsigned needed=0;
            for(unsigned b=0;b<N;b++)if(lo<int((b+1)*32)&&hi>=int(b*32))needed|=1U<<b;
            // The entire interval for all unresolved rays is in proven
            // empty banks. No other-bank data/unknown can intersect it.
            if(!(needed&~proof)){
              ++ysweep_region_stats.jumps;
              if(proof&YSweepRegionTable::hasData)ysweepRegionTouch(vx,vz,sx,sz,tx,tz,ddx,ddz,enter,end);
              if(boundary>=depthLimit)return;
              int ax=0,az=0;
              if(xWins){ax=nx;if(tz<=boundary)az=1+(boundary-tz)/ddz;}
              else {az=nz;if(tx<boundary)ax=1+(boundary-1-tx)/ddx;}
              ysweep_region_stats.cells+=ax+az;
              if(sweep_diagnostics)sweep_stats.skipped_cells+=ax+az;
              vx+=sx*ax;vz+=sz*az;tx=sweepAdvance(tx,ddx,ax);tz=sweepAdvance(tz,ddz,az);
              enter=boundary;axis=xWins?0:2;
              continue;
            }
          }
        }
      }
#endif
      const ChunkColumn &col = getRingColumn(vx >> 3, vz >> 3);
      // V64b (R1): rows of unloaded subchunks; with Unknown Chunks = Fog they behave as solid and draw the sky colour.
      const auto unknownRows = sweepUnknown<N>(col);
      const auto fogRows = unknown_fog ? unknownRows : SweepRows<N>{};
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
          const auto chunkY = sweepChunkY<N>(col,size,vx&7,vz&7) | fogRows;   // V64b: Fog stops rays in unknown space
          if (sweep_diagnostics) ++sweep_stats.chunk_tests;
          const int nx = sx > 0 ? size-(vx&(size-1)) : (vx&(size-1))+1;
          const int nz = sz > 0 ? size-(vz&(size-1)) : (vz&(size-1))+1;
          const int32_t bx = sweepAdvance(tx,ddx,nx-1);
          const int32_t bz = sweepAdvance(tz,ddz,nz-1);
          const bool xWins = bx < bz;
          const int32_t boundary = xWins ? bx : bz;
          const int32_t end = boundary < depthLimit ? boundary : depthLimit;
          if (level == 0) {   // V64a (R0): a new 8x8 column; count a hole when a pending ray crosses unknown space
            resTouchColumn(col);
            const auto bits = res_hole ? SweepRows<N>{} : unknownRows;
            if (bits) {
              const int64_t lowA = eye36 + (int64_t)sweep_slope[last]*enter, lowB = eye36 + (int64_t)sweep_slope[last]*end;
              const int64_t highA = eye36 + (int64_t)sweep_slope[first]*enter, highB = eye36 + (int64_t)sweep_slope[first]*end;
              const int lo = (int)(((lowA < lowB ? lowA : lowB)-1)>>36);
              const int hi = (int)((highA > highB ? highA : highB)>>36);
              const auto met = bits & sweepBankRange<N>(lo,hi);
              if (met) {   // V64b (R1): the column's first unknown subchunks for R3
                res_hole = true; resNoteHole();
                for (unsigned u = 0; u < N*4; ++u) if (met.w[u/4] & (0xFFUL << ((u&3)*8))) resNoteFirstUnknown(vx >> 3, vz >> 3, u);
              }
            }
          }
          bool reject = !chunkY;
          if (!reject) {
            const int64_t lowA = eye36 + (int64_t)sweep_slope[last]*enter;
            const int64_t lowB = eye36 + (int64_t)sweep_slope[last]*end;
            const int64_t highA = eye36 + (int64_t)sweep_slope[first]*enter;
            const int64_t highB = eye36 + (int64_t)sweep_slope[first]*end;
            const int lo = (int)(((lowA < lowB ? lowA : lowB)-1)>>36);
            const int hi = (int)((highA > highB ? highA : highB)>>36);
            reject = !(chunkY & sweepBankRange<N>(lo,hi));
          }
          LAB_SWEEP_TRACE_EVENT(pending,4+(int)reject,vx,0,vz,enter,size,end,chunkY.diagnostic());
          if (!reject) continue;
          LAB_SWEEP_TRACE_END(pending,end);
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
          LAB_SWEEP_TRACE_EVENT(pending,2,vx,0,vz,boundary,size,boundary,0);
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
      const auto occ = sweepOccupancy<N>(col, vx & 7, vz & 7) | fogRows;
      LAB_SWEEP_TRACE_EVENT(pending,10,vx,0,vz,enter,1,exit,occ.diagnostic());
      if (occ) {
        // Exact Q36 endpoint numerators. Linear across screen rows.
        const int64_t baseA = eye36 + (int64_t)sweep_slope[0]*enter;
        const int64_t baseB = eye36 + (int64_t)sweep_slope[0]*exit;
        const int64_t stepA = (int64_t)slope_step*enter;
        const int64_t stepB = (int64_t)slope_step*exit;
        const int32_t sideU = axis == 0 ? oz + (int32_t)(((int64_t)dz*enter)>>16)
                                       : ox + (int32_t)(((int64_t)dx*enter)>>16);
        for (int base = (first/plane_width)*plane_width; base <= last; base += plane_width) {
          const int endPy = base+plane_width < VIEW_H ? base+plane_width : VIEW_H;
          uint32_t packet[4]={}; int lo_py=VIEW_H,hi_py=-1;
          for(int word=base>>5;word<=((endPy-1)>>5);++word){
            const int lo=base>word*32?base-word*32:0, hi=endPy<word*32+32?endPy-word*32:32;
            uint32_t mask=(0xffffffffu<<lo)&(hi==32?0xffffffffu:((1u<<hi)-1));
            uint32_t bits=packet[word]=pending[word]&mask;
            if(bits){int l=word*32+__builtin_ctz(bits),h=word*32+31-__builtin_clz(bits);if(l<lo_py)lo_py=l;if(h>hi_py)hi_py=h;}
          }
          if(hi_py<0)continue;
          int prev=lo_py;
          int64_t ya=baseA-stepA*prev,yb=baseB-stepB*prev;
          const int64_t endA=ya-stepA*(hi_py-lo_py),endB=yb-stepB*(hi_py-lo_py);
          const int lowY=(int)(((endA<endB?endA:endB)-1)>>36),highY=(int)((ya>yb?ya:yb)>>36);
          const bool reject=!(occ&sweepBankRange<N>(lowY,highY));
          if(sweep_diagnostics){++sweep_stats.packet_tests;if(reject)++sweep_stats.packet_rejects;}
          for(int word=base>>5;word<=((endPy-1)>>5);++word){
            uint32_t candidates=packet[word];if(!candidates)continue;
            LAB_SWEEP_TRACE_WORD(word,candidates,6,vx,lowY,vz,enter,highY,exit,occ.diagnostic());
            LAB_SWEEP_WORD(word,candidates,10,1);
            if(reject){LAB_SWEEP_TRACE_WORD(word,candidates,7,vx,lowY,vz,enter,highY,exit,occ.diagnostic());LAB_SWEEP_WORD(word,candidates,11,1);continue;}
          if (sweep_diagnostics) sweep_stats.pixel_tests += __builtin_popcount(candidates);
          while (candidates) {
            const int bit = __builtin_ctz(candidates);
            candidates &= candidates-1;
            const int py = word*32+bit, gap = py-prev;
            if (gap == 1) { ya -= stepA; yb -= stepB; }
            else if (gap) { ya -= stepA*gap; yb -= stepB*gap; }
            prev = py;
            const int32_t slope = sweep_slope[py];
            // Half-open depth slab [enter,exit). Falling rays at an exact
            // entry boundary enter the lower voxel, except at the eye.
            const int a = (int)((ya - (slope < 0 && enter > 0 ? 1 : 0)) >> 36);
            const int b = (int)((yb - (slope > 0 ? 1 : 0)) >> 36);
            LAB_SWEEP_PIXEL(py,0,1);
            auto hit = occ & (slope < 0 ? sweepBankRange<N>(b,a) : sweepBankRange<N>(a,b));
            LAB_SWEEP_TRACE_WORD(word,1U<<bit,8,vx,a,vz,enter,b,exit,hit.diagnostic());
            while (hit) {
              const int vy=hit.nearest(slope<0);
              hit.clear(vy);
              int hitAxis = axis;
              int32_t t = enter, u = sideU, v = (int32_t)(ya >> 16);
              if (vy != a) {
                if (!slope) break;
                const int32_t boundary = (vy + (slope < 0 ? 1 : 0))*FP_ONE;
                const uint32_t distance = slope < 0 ? oy-boundary : boundary-oy;
                const uint64_t tt = ((uint64_t)distance*sweep_inv_slope[py]) >> 16;
                if (tt >= (uint32_t)exit) break;
                t = tt < (uint32_t)enter ? enter : (int32_t)tt;
                hitAxis = 1;
                u = ox + (int32_t)(((int64_t)dx*t)>>16);
                v = oz + (int32_t)(((int64_t)dz*t)>>16);
              }
              if (fogRows.has(vy)) {   // V64b (R1): reached unloaded space with Fog on
                dst[py] = renderSky(slope);
                pending[word] &= ~(1U<<bit);
                --remaining;
                break;
              }
              const uint8_t block = chunkVoxel(col,vy>>3,vx&7,vy&7,vz&7);
              const bool glass_cutout = (block == BLOCK_GLASS && render_style == RS_TEXTURE);
              if (glass_cutout) {
                const int dir_sign = hitAxis == 0 ? sx : (hitAxis == 1 ? (slope < 0 ? -1 : 1) : sz);
                if (glassFaceHidden(vx, vy, vz, hitAxis, dir_sign, enter == 0 && vy == a)) continue;
              }
              const int tu = (u >> (FP_SHIFT - 4)) & 15;
              const int tv = 15 - ((v >> (FP_SHIFT - 4)) & 15);
              const uint8_t pal = texelRead(block, hitAxis == 1 && slope < 0, (unsigned)((tv << 4) | tu));
              if (glass_cutout && pal == GLASS_PANE_PAL) continue;
              LAB_SWEEP_TRACE_WORD(word,1U<<bit,3,vx,vy,vz,t,block,t,0);
              LAB_SWEEP_TRACE_END_WORD(word,1U<<bit,t);
              LAB_SWEEP_PIXEL(py,5,1);LAB_SWEEP_HIT(py,block,hitAxis,slope,t,u,v,dx,dz);
              { RPROF_T0(rp_sh); dst[py] = sweepShadePal(block,pal,hitAxis,slope,t,tu,tv,fog); RPROF_ADD(rp_sh, shade_cyc); }
              pending[word] &= ~(1U<<bit);
              --remaining;
              break;
            }
          }
          }
        }
      }
    }
    LAB_SWEEP_TRACE_END(pending,exit);
    if (exit >= depthLimit) break;
    LAB_SWEEP_TRACE_EVENT(pending,2,vx,0,vz,exit,1,exit,0);
    LAB_SWEEP_PENDING(pending,-1,1);
    enter = exit;
    if (tx < tz) { tx = tx > 0x3fffffff-ddx ? 0x3fffffff : tx+ddx; vx += sx; axis=0; }
    else         { tz = tz > 0x3fffffff-ddz ? 0x3fffffff : tz+ddz; vz += sz; axis=2; }
  }
}

static void IRAM_TIER3 renderVerticalSweep(int32_t ex, int32_t ey, int32_t ez, float cy, float sy,
                                float pitch, float fov, float aspect) {
  static_assert(VIEW_H <= SCREEN_W * STRIP_LINES, "Column must fit strip buffer");
#ifdef MINESPCLONE_YSWEEP_REGION_PROOF
  ysweep_region_stats={};ysweep_regions.begin();
#endif
  const int32_t slope_step = (int32_t)(2.0f*fov/VIEW_H*65536.0f + 0.5f);
  const int32_t slope0 = (int32_t)(tanf(pitch)*65536.0f) + (VIEW_H/2)*slope_step;
  for (int y=0; y<VIEW_H; ++y) {
    const int32_t d = slope0-y*slope_step;
    sweep_slope[y] = d;
    const uint32_t a = d < 0 ? -d : d;
    sweep_inv_slope[y] = a > 1 ? (uint32_t)((1ULL<<32)/a) : (a ? 0xffffffffU : 0);
  }
  // V63hr: the ray parameter to the cloud layer depends only on the row, so build it once per frame (224 B of
  // stack, fits uint16: below CLOUD_FAR << 8) instead of once per pixel in every column.
  uint16_t cloud_t[VIEW_H];
  const bool clouds = cloudsActive();
  if (clouds)
    for (int y=0; y<VIEW_H; ++y) cloud_t[y] = (uint16_t)cloudRayT(ey, sweep_slope[y], sweep_inv_slope[y], 16);
  const int step = cfg.interlaced_lcd ? 2 : 1;
  const int start = cfg.interlaced_lcd ? (lcd_interlace_phase & 1) : 0;
  const int32_t rightX = (int32_t)(-sy*2.0f*fov*aspect/SCREEN_W*65536.0f);
  const int32_t rightZ = (int32_t)( cy*2.0f*fov*aspect/SCREEN_W*65536.0f);
  int32_t dx = (int32_t)(cy*65536.0f)+(start-SCREEN_W/2)*rightX;
  int32_t dz = (int32_t)(sy*65536.0f)+(start-SCREEN_W/2)*rightZ;
  for (int x=start; x<SCREEN_W; x+=step,dx+=rightX*step,dz+=rightZ*step) {
    if (!LAB_SWEEP_TRACE_COLUMN_ENABLED(x)) continue;
    LAB_SWEEP_COLUMN(x);
    if(active_world_h==32) sweepColumn<1>(ex,ey,ez,dx,dz,slope_step,strip_buf,cfg.max_ray_steps,cfg.fog_enabled,clouds?cloud_t:nullptr);
    else if(active_world_h==64) sweepColumn<2>(ex,ey,ez,dx,dz,slope_step,strip_buf,cfg.max_ray_steps,cfg.fog_enabled,clouds?cloud_t:nullptr);
    else sweepColumn<4>(ex,ey,ez,dx,dz,slope_step,strip_buf,cfg.max_ray_steps,cfg.fog_enabled,clouds?cloud_t:nullptr);
    if (cfg.show_crosshair) {
      if (x == SCREEN_W/2) {
        for (int y=VIEW_H/2-3; y<=VIEW_H/2+3; ++y) strip_buf[y]=0xFFFF;
      } else if (abs(x-SCREEN_W/2)<=3) strip_buf[VIEW_H/2]=0xFFFF;
    }
    renderPixels(x,0,1,VIEW_H,strip_buf);
    if (((x-start)&7)==0) { renderPixelsClose(); RPROF_T0(rp_y); platformYield(); RPROF_ADD(rp_y, yield_cyc);
#ifdef MINESPCLONE_YSWEEP_REGION_PROOF
      ysweep_regions.afterYield();
#endif
    }
  }
  renderPixelsClose();
#ifdef MINESPCLONE_YSWEEP_REGION_PROOF
  ysweep_regions.end();
#endif
}


// V42: one resizable workspace shared by both Plane Sweep specializations.
// Only the main loop owns this buffer; WebSocket callbacks never resize it.
// Experimental layout switch: 0 = original AoS, 1 = contiguous SoA.
// Allocate each layout as one typed allocation. SoA fields occupy contiguous
// arrays, with no aliasing or alignment assumptions.
// Render Lab can address 2,040 blocks per axis; retain the original cache and
// lane footprint on firmware and other targets.
#if defined(ENGINE_BROWSER_LIMITS)
using PlaneResume = uint16_t;
using PlaneCacheWord = uint64_t;
static constexpr unsigned PLANE_COORD_BITS = 16;
static constexpr PlaneCacheWord PLANE_MATERIAL_MASK=255;
#else
using PlaneResume = uint16_t;
using PlaneCacheWord = uint32_t;
static constexpr unsigned PLANE_COORD_BITS = 9;
static constexpr PlaneCacheWord PLANE_MATERIAL_MASK=15;
#endif
static_assert(MAX_COLS_XZ*CHUNK_W <= (1U << PLANE_COORD_BITS) &&
              MAX_WORLD_SUB_Y*8 <= 128, "packed cache coordinates exceed range");
static inline __attribute__((always_inline)) PlaneCacheWord planeVoxelKey(int m,int n,int y) {
#if defined(ENGINE_BROWSER_LIMITS)
  return (PlaneCacheWord(m) << (8 + 2*PLANE_COORD_BITS)) |
         (PlaneCacheWord(n) << (8 + PLANE_COORD_BITS)) | (PlaneCacheWord(y) << 8);
#else
  // 9 + 9 horizontal bits, 7 vertical bits, 4 material bits.
  return (PlaneCacheWord(m) << 20) | (PlaneCacheWord(n) << 11) | (PlaneCacheWord(y) << 4);
#endif
}

#if defined(ENGINE_BROWSER_LIMITS)
// Render Lab only: reuse actual empty-cube proofs and material reads across
// packets in this screen row. Physical coordinates work across axis groups.
// The firmware retains its existing packet-local cache and RAM footprint.
template<unsigned N> struct PlaneScopedCarry {
  static constexpr unsigned BLOCK_ENTRIES = N;
  static constexpr unsigned PROOF_ENTRIES = N;
  static constexpr unsigned CHUNK_BITS = 21;
  static constexpr unsigned HORIZONTAL_BITS = 11;
  static_assert(MAX_COLS_XZ*MAX_COLS_XZ*MAX_WORLD_SUB_Y <= (1u<<CHUNK_BITS),"Plane row cache chunk packing");
  static constexpr unsigned UNKNOWN = 16;
  struct SubchunkProofs {
    uint64_t empty2;      // 64 aligned 2-cubes
    uint8_t empty1[64];   // each byte describes the voxels of a 2-cube
    uint32_t key;
    uint8_t empty4, whole;
  };
  uint32_t row = 0;
  SubchunkProofs proofs[PROOF_ENTRIES] = {};
  uint64_t blocks[BLOCK_ENTRIES] = {};

  static uint32_t pos(int x,int y,int z) {
    return uint32_t(x) | (uint32_t(z)<<HORIZONTAL_BITS) | (uint32_t(y)<<(2*HORIZONTAL_BITS));
  }
  static unsigned blockIndex(unsigned x,unsigned y,unsigned z) {
    return ((x*293U)^(z*179U)^(y*109U))&(BLOCK_ENTRIES-1);
  }
  static unsigned chunkIndex(unsigned x,unsigned y,unsigned z) {
    // Preserve cache hashing for existing narrow scenes. Wide scenes use
    // the full stride; keys are never shared across window layouts.
    const unsigned stride = active_cols_xz>63 ? MAX_COLS_XZ : 63;
    return ((y>>3)*stride+(z>>3))*stride+(x>>3)
           + (active_cols_xz>63 ? (1u<<20) : 0);
  }
  static unsigned proofIndex(unsigned chunk) {return (chunk^(chunk>>5))&(PROOF_ENTRIES-1);}
  static unsigned octant(unsigned x,unsigned y,unsigned z) {return ((x&4)>>2)|((z&4)>>1)|(y&4);}
  static unsigned cube2(unsigned x,unsigned y,unsigned z) {return ((x&6)>>1)|((z&6)<<1)|((y&6)<<3);}
  static unsigned voxel(unsigned x,unsigned y,unsigned z) {return (x&1)|((z&1)<<1)|((y&1)<<2);}
  void begin() {
    constexpr uint32_t rowMask=UINT32_MAX>>CHUNK_BITS;
    row=(row+1)&rowMask;
    if(!row) {
      memset(blocks,0,sizeof(blocks));
      for(auto &p:proofs) p.key=0;
      row=1;
    }
  }
  uint64_t blockKey(int x,int y,int z) const {
    return (uint64_t(row)<<38)|(uint64_t(pos(x,y,z))<<8);
  }
  uint8_t material(int x,int y,int z) const {
    const uint64_t e=blocks[blockIndex(x,y,z)];
    return (e&~uint64_t(255))==blockKey(x,y,z) ? uint8_t(e) : 0;
  }
  void rememberMaterial(int x,int y,int z,uint8_t block) {
    blocks[blockIndex(x,y,z)]=blockKey(x,y,z)|block;
  }
  uint8_t empty(int x,int y,int z) const {
    if(unsigned(y)>=unsigned(active_world_h)) return 8; // above the world, not unknown
    const unsigned chunk=chunkIndex(x,y,z);
    const auto &p=proofs[proofIndex(chunk)];
    if(p.key!=((row<<CHUNK_BITS)|chunk)) return 0;
    if(p.whole) return p.whole;
    if((p.empty4>>octant(x,y,z))&1) return 4;
    const unsigned cell=cube2(x,y,z);
    if((p.empty2>>cell)&1) return 2;
    return (p.empty1[cell]>>voxel(x,y,z))&1;
  }
  void rememberEmpty(int x,int y,int z,int size,bool unknown) {
    if(unsigned(y)>=unsigned(active_world_h)) return;
    const unsigned chunk=chunkIndex(x,y,z), key=(row<<CHUNK_BITS)|chunk;
    auto &p=proofs[proofIndex(chunk)];
    if(p.key!=key) {
      p.key=key;p.whole=0;
      if(size!=8) {p.empty4=0;p.empty2=0;memset(p.empty1,0,sizeof(p.empty1));}
    }
    if(size==8) p.whole=8|(unknown?UNKNOWN:0);
    else if(size==4) p.empty4|=uint8_t(1u<<octant(x,y,z));
    else if(size==2) p.empty2|=uint64_t(1)<<cube2(x,y,z);
    else p.empty1[cube2(x,y,z)]|=uint8_t(1u<<voxel(x,y,z));
  }
};
static_assert(MAX_COLS_XZ*CHUNK_W<=(1u<<PlaneScopedCarry<128>::HORIZONTAL_BITS) &&
              MAX_COLS_XZ*CHUNK_W<=INT32_MAX/FP_ONE,"Plane row cache and ray coordinate packing");
using PlaneRowCarry = PlaneScopedCarry<1024>;
static PlaneRowCarry planeRowCarry;

// Only screen column zero sees this history. A coordinate match alone is
// not enough across frames: the ring may shift or a slot may be rewritten.
struct PlaneEdgeHistory {
  using Cache = PlaneScopedCarry<128>;
  Cache cache;
  uint64_t proofRevision[Cache::PROOF_ENTRIES] = {};
  uint64_t blockRevision[Cache::BLOCK_ENTRIES] = {};

  uint8_t empty(int x,int y,int z,uint64_t revision) const {
    if(unsigned(y)>=unsigned(active_world_h)) return 8;
    const unsigned i=Cache::proofIndex(Cache::chunkIndex(x,y,z));
    return proofRevision[i]==revision ? cache.empty(x,y,z) : 0;
  }
  uint8_t material(int x,int y,int z,uint64_t revision) const {
    const unsigned i=Cache::blockIndex(x,y,z);
    return blockRevision[i]==revision ? cache.material(x,y,z) : 0;
  }
  void rememberEmpty(int x,int y,int z,int size,bool unknown,uint64_t revision) {
    if(unsigned(y)>=unsigned(active_world_h)) return;
    const unsigned i=Cache::proofIndex(Cache::chunkIndex(x,y,z));
    if(proofRevision[i]!=revision) {
      proofRevision[i]=revision;
      cache.proofs[i].key=UINT32_MAX;
    }
    cache.rememberEmpty(x,y,z,size,unknown);
  }
  void rememberMaterial(int x,int y,int z,uint8_t block,uint64_t revision) {
    blockRevision[Cache::blockIndex(x,y,z)]=revision;
    cache.rememberMaterial(x,y,z,block);
  }
};
static PlaneEdgeHistory planeEdgeHistory;
// Browser-only comparison: uncached, packet-local (fixed 16 lanes in the
// lab UI), or shared row + revision-checked persistent left edge (default).
static uint8_t planeHostCacheMode=2;

static inline uint64_t planeEdgeRevision(int x,int y,int z,PoolSlot &resLast) {
  if(unsigned(y)>=unsigned(active_world_h)) return 2;
  const auto &col=getRingColumn(x>>3,z>>3);
  const int sy=y>>3;
  if(!(chunkNonempty(col,sy))) return resColumnUnknown(col,sy)?1:2;
  if(chunkInline(col,sy))return (UINT64_C(1)<<63)|chunkSlot(col,sy);
  const PoolSlot slot=chunkSlot(col,sy);
  // A proof reused across frames must still keep the current slot marked seen.
  if(slot!=resLast) {resLast=slot;resTouchSlot(slot);}
  // Binary siblings share one slot revision but hold different voxels.
  // After a ring remap they can occupy the same local proof key. Include
  // the format/half tag, leaving the high bit for inline references.
  const uint64_t revision=planeSlotRevision[slot];
  return revision && revision<(UINT64_C(1)<<61) ? (revision<<2)|chunkBinaryTag(col,sy) : 0;
}
#endif

template<unsigned W> struct PlaneLaneStorage {
  int32_t tm[W], tn[W], ty[W], dm[W], dn[W], t[W];
  int16_t n[W], y[W];
  int8_t sn[W];
  uint8_t axis[W];
  RayStepCount steps[W];
  PlaneResume resume[W];
};
static_assert(sizeof(PlaneLaneStorage<4>)==(30+sizeof(RayStepCount)+sizeof(PlaneResume))*4, "unexpected SoA layout");
static_assert(sizeof(PlaneLaneStorage<8>)==(30+sizeof(RayStepCount)+sizeof(PlaneResume))*8, "unexpected SoA layout");
static_assert(sizeof(PlaneLaneStorage<16>)==(30+sizeof(RayStepCount)+sizeof(PlaneResume))*16, "unexpected SoA layout");
static_assert(sizeof(PlaneLaneStorage<32>)==(30+sizeof(RayStepCount)+sizeof(PlaneResume))*32, "unexpected SoA layout");
struct PlaneLaneView {
  int32_t *tm, *tn, *ty, *dm, *dn, *t;
  int16_t *n, *y;
  int8_t *sn;
  uint8_t *axis;
  RayStepCount *steps;
  PlaneResume *resume;
};
static void *plane_lanesSoA=nullptr;
static unsigned plane_lane_capacitySoA=0;
template<unsigned W> static PlaneLaneView planeLaneView(void *storage) {
  auto &a=*static_cast<PlaneLaneStorage<W>*>(storage);
  return {a.tm,a.tn,a.ty,a.dm,a.dn,a.t,a.n,a.y,a.sn,a.axis,a.steps,a.resume};
}
static PlaneLaneView planeLaneView(unsigned width) {
  switch(width) {
    case 4: return planeLaneView<4>(plane_lanesSoA);
    case 8: return planeLaneView<8>(plane_lanesSoA);
    case 16: return planeLaneView<16>(plane_lanesSoA);
    case 32: return planeLaneView<32>(plane_lanesSoA);
    case 64: return planeLaneView<64>(plane_lanesSoA);
    case 128: return planeLaneView<128>(plane_lanesSoA);
    default: return {};
  }
}
static void releasePlaneLanesSoA() {
  if(!plane_lanesSoA) return;
  switch(plane_lane_capacitySoA) {
    case 4: delete[] static_cast<PlaneLaneStorage<4>*>(plane_lanesSoA); break;
    case 8: delete[] static_cast<PlaneLaneStorage<8>*>(plane_lanesSoA); break;
    case 16: delete[] static_cast<PlaneLaneStorage<16>*>(plane_lanesSoA); break;
    case 32: delete[] static_cast<PlaneLaneStorage<32>*>(plane_lanesSoA); break;
    case 64: delete[] static_cast<PlaneLaneStorage<64>*>(plane_lanesSoA); break;
    case 128: delete[] static_cast<PlaneLaneStorage<128>*>(plane_lanesSoA); break;
  }
  plane_lanesSoA=nullptr;
  plane_lane_capacitySoA=0;
}
static bool preparePlaneLanesSoA(unsigned width) {
  if(plane_lanesSoA && plane_lane_capacitySoA==width) return true;
  if(!validPlaneWidth(width)) return false;
  releasePlaneLanesSoA();
  switch(width) {
    case 4: plane_lanesSoA=new(std::nothrow) PlaneLaneStorage<4>[1]; break;
    case 8: plane_lanesSoA=new(std::nothrow) PlaneLaneStorage<8>[1]; break;
    case 16: plane_lanesSoA=new(std::nothrow) PlaneLaneStorage<16>[1]; break;
    case 32: plane_lanesSoA=new(std::nothrow) PlaneLaneStorage<32>[1]; break;
    case 64: plane_lanesSoA=new(std::nothrow) PlaneLaneStorage<64>[1]; break;
    case 128: plane_lanesSoA=new(std::nothrow) PlaneLaneStorage<128>[1]; break;
  }
  if(!plane_lanesSoA) return false;
  plane_lane_capacitySoA=width;
  return true;
}
struct PlaneLane {
  int32_t tm,tn,ty,dm,dn,t;
  int16_t n,y;
  int8_t sn;
  uint8_t axis;
  RayStepCount steps;
  PlaneResume resume;
};
static_assert(sizeof(PlaneLane)<=36, "unexpected lane layout");
static_assert(MAX_COLS_XZ*CHUNK_W<32767 && MAX_WORLD_SUB_Y*8<32767, "lane coordinates exceed range");
static PlaneLane *plane_lanesAoS=nullptr;
static unsigned plane_lane_capacityAoS=0;

static void releasePlaneLanesAoS() {
  if(!plane_lanesAoS) return;
  delete[] plane_lanesAoS;
  plane_lanesAoS=nullptr;
  plane_lane_capacityAoS=0;
}

static bool preparePlaneLanesAoS(unsigned width) {
  if(plane_lanesAoS && plane_lane_capacityAoS==width) return true;
  if(!validPlaneWidth(width)) return false;
  // Release first: resizing must not require two simultaneous allocations.
  releasePlaneLanesAoS();
  plane_lanesAoS=new(std::nothrow) PlaneLane[width];
  if(!plane_lanesAoS) return false;
  plane_lane_capacityAoS=width;
  return true;
}

static void releasePlaneLanes(){releasePlaneLanesSoA();releasePlaneLanesAoS();}
static bool preparePlaneLanes(unsigned w){if(renderer_mode==3 || renderer_mode==4){releasePlaneLanesSoA();return preparePlaneLanesAoS(w);}releasePlaneLanesAoS();return preparePlaneLanesSoA(w);}
// Multiword scheduler; one word for <=32 lanes.
template<unsigned N> struct PlaneMask {
 uint32_t w[N]={};
 inline __attribute__((always_inline)) explicit operator bool() const {for(unsigned j=0;j<N;++j)if(w[j])return true;return false;}
 inline __attribute__((always_inline)) void set(unsigned i){w[i>>5]|=1u<<(i&31);}
 inline __attribute__((always_inline)) void clear(unsigned i){w[i>>5]&=~(1u<<(i&31));}
 inline __attribute__((always_inline)) bool test(unsigned i)const{return w[i>>5]&(1u<<(i&31));}
 inline __attribute__((always_inline)) int pop(){for(unsigned j=0;j<N;++j)if(w[j]){int i=__builtin_ctz(w[j]);w[j]&=w[j]-1;return j*32+i;}return -1;}
};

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

#ifndef LAB_PLANE_TRACE_ROW
#define LAB_PLANE_TRACE_ROW(...) ((void)0)
#define LAB_PLANE_TRACE_EVENT(...) ((void)0)
#define LAB_PLANE_TRACE_DEPTH(...) ((void)0)
#endif

template<bool Jump,unsigned N>
static void PLANE_ATTR renderPlaneSweepSoA(int32_t ox,int32_t oy,int32_t oz,
    int32_t fx,int32_t fy,int32_t fz,int32_t rx,int32_t rz,
    int32_t ux,int32_t uy,int32_t uz) {
  const int width=plane_width;
  if(!plane_lanesSoA || plane_lane_capacitySoA!=(unsigned)width) {bench_render_failed=true; return;}
  const PlaneLaneView lanes=planeLaneView(width);

  PlaneCacheWord cache[8];
#if defined(ENGINE_BROWSER_LIMITS)
  const bool localCache=planeHostCacheMode!=0;
  const bool sharedCache=planeHostCacheMode==2;
  const bool carry=sharedCache && N<4 && width<SCREEN_W;
#endif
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
  const bool clouds=cloudsActive();
  for(int py=renderRowStart(start,stride);py<render_row_hi;py+=stride) {
    uint32_t res_hole_lanes[(SCREEN_W+31)/32]={};   // V64a (R0): lanes of this row that met unknown space
    const int ny=VIEW_H/2-py;
    const int32_t dy=fy+ny*uy, bx=fx+ny*ux-SCREEN_W/2*rx,bz=fz+ny*uz-SCREEN_W/2*rz;
    LAB_PLANE_TRACE_ROW(py,ox,oy,oz,bx,dy,bz,rx,rz);
    const int sy=dy<0?-1:1;
    const int ylo=dy<0?render_ylo:0;
    const int yhi=dy>0?render_yhi:((oy>>FP_SHIFT)>=active_world_h?(oy>>FP_SHIFT):active_world_h-1);
    PROF(++prof.rows);
    const int32_t ddy=sweepDelta(dy);
    const int32_t cloudT=clouds&&ddy!=0x3fffffff?cloudRayT(oy,dy,(uint32_t)ddy,20):0;
    if((unsigned)((oy>>FP_SHIFT)-ylo)>(unsigned)(yhi-ylo)) {
      PROF(++prof.rejectedRows);
      const uint16_t sky=renderSky(dy);
      if(cloudT) cloudSkyRow(strip_buf,SCREEN_W,sky,cloudT,dy,ox,oz,bx,bz,rx,rz);
      else for(int px=0;px<SCREEN_W;++px) strip_buf[px]=sky;
    } else {
    const int32_t firstY=first(oy,dy,ddy);
    const uint16_t rowSky=renderSky(dy);
    // V63hr: the sky under the row is filled once, before the lanes (hits overwrite it); clouds step along the row
    if(cloudT) cloudSkyRow(strip_buf,SCREEN_W,rowSky,cloudT,dy,ox,oz,bx,bz,rx,rz);
    else for(int px=0;px<SCREEN_W;++px) strip_buf[px]=rowSky;
#if defined(ENGINE_BROWSER_LIMITS)
    if(carry) planeRowCarry.begin();
#endif
    for(int base=0;base<SCREEN_W;base+=width) {
      const int count=SCREEN_W-base<width?SCREEN_W-base:width;
#if TRAVERSAL_PROFILE
      const uint32_t initStart=platformMicros();
#endif
      PROF(prof.rays+=count);
      PlaneMask<N> groups[4];
      for(int i=0;i<count;++i) {
        
        const int32_t dx=bx+(base+i)*rx, dz=bz+(base+i)*rz;
        const bool xmajor=abs(dx)>=abs(dz);
        const int32_t major=xmajor?dx:dz, minor=xmajor?dz:dx;
        const unsigned group=(xmajor?0:2)+(major<0?1:0);
        groups[group].set(i);
        lanes.dm[i]=sweepDelta(major); lanes.dn[i]=sweepDelta(minor);
        lanes.tm[i]=first(xmajor?ox:oz,major,lanes.dm[i]); lanes.tn[i]=first(xmajor?oz:ox,minor,lanes.dn[i]);
        lanes.ty[i]=firstY;
        lanes.n[i]=(xmajor?oz:ox)>>FP_SHIFT; lanes.y[i]=oy>>FP_SHIFT;
        lanes.sn[i]=minor<0?-1:1; lanes.t[i]=0; lanes.axis[i]=0; lanes.steps[i]=0;
        lanes.resume[i]=(PlaneResume)((xmajor?ox:oz)>>FP_SHIFT);
      }
#if TRAVERSAL_PROFILE
      const uint32_t traversalStart=platformMicros();
      PROF(prof.initUs+=traversalStart-initStart);
#endif
      for(unsigned g=0;g<4;++g) {
        auto pending=groups[g]; if(!pending) continue;
        const bool xm=g<2; const int sm=(g&1)?-1:1;
        int m=(xm?ox:oz)>>FP_SHIFT;
        const unsigned boundM=xm?active_world_w:active_world_d;
        const unsigned boundN=xm?active_world_d:active_world_w;
        // Cache the last visited aligned XZ chunk across lanes and planes.
        int cachedX=-1,cachedZ=-1; const ChunkColumn *col=nullptr;
        // A cached proven-empty 3D region can be reused across lanes.
        int emptyX=-1,emptyY=-1,emptyZ=-1,emptySize=0;
        bool emptyUnknown=false; PoolSlot resLast=INVALID_SLOT;   // V64a: the cached empty cube is unloaded space
        // Major/minor orientation is group-local; reset before any group reuse.
#if defined(ENGINE_BROWSER_LIMITS)
        if(localCache)
#endif
        memset(cache,0xff,sizeof(cache));
        uint8_t yieldCounter=0;
        while(pending && (unsigned)m<boundM) {
          if((++yieldCounter&7U)==0U) platformYield();
          PROF(++prof.planeIterations);
          int nextM=sm>0?(int)boundM:-1;
          auto todo=pending;
          while(todo) {
            const int i=todo.pop();
            
            if(Jump && lanes.resume[i]!=m) {
              if(sm>0 ? lanes.resume[i]<nextM : lanes.resume[i]>nextM) nextM=lanes.resume[i];
              continue;
            }
            LAB_NATIVE_SELECT(base+i,py);
#if defined(ENGINE_BROWSER_LIMITS)
            const bool firstColumn=sharedCache && base+i==0;
#endif
            int laneM=m;
            LAB_PLANE_TRACE_EVENT(14,xm?m:lanes.n[i],lanes.y[i],xm?lanes.n[i]:m,lanes.t[i],m,lanes.t[i],g);
            while(lanes.steps[i]<budget && (unsigned)lanes.n[i]<boundN && (unsigned)(lanes.y[i]-ylo)<=(unsigned)(yhi-ylo)) {
              const int x=xm?m:lanes.n[i],z=xm?lanes.n[i]:m,y=lanes.y[i];
              const int lx=x&7,ly=y&7,lz=z&7;
              uint8_t block=0;
              const PlaneCacheWord key=planeVoxelKey(m,lanes.n[i],y);
              const unsigned index=(unsigned(lanes.n[i])*5U+unsigned(y))&7U;
#if defined(ENGINE_BROWSER_LIMITS)
              // Off still computes an aligned cube and jumps over it, but
              // does not retain that proof for another occupancy query.
              if(!localCache) emptySize=0;
              PlaneCacheWord entry=localCache?cache[index]:0;
              bool hit=localCache && (entry & ~PLANE_MATERIAL_MASK)==key;
              bool empty=false;
              uint64_t edgeRevision=0;
              if(!hit) {
                empty=emptySize && (x&~(emptySize-1))==emptyX && (y&~(emptySize-1))==emptyY && (z&~(emptySize-1))==emptyZ;
                if(!empty && (firstColumn || (carry && base))) {
                  if(firstColumn) edgeRevision=planeEdgeRevision(x,y,z,resLast);
                  const uint8_t proof=firstColumn ? (edgeRevision?planeEdgeHistory.empty(x,y,z,edgeRevision):0)
                                                  : planeRowCarry.empty(x,y,z);
                  if(proof) {
                    emptySize=proof&15;emptyUnknown=(proof&PlaneRowCarry::UNKNOWN)!=0;
                    const int align=~(emptySize-1);
                    emptyX=x&align;emptyY=y&align;emptyZ=z&align;empty=true;
                    // Only insert what the first ray actually used in this row.
                    if(firstColumn && carry) planeRowCarry.rememberEmpty(x,y,z,emptySize,emptyUnknown);
                  } else {
                    const uint8_t found=firstColumn ? (edgeRevision?planeEdgeHistory.material(x,y,z,edgeRevision):0)
                                                    : planeRowCarry.material(x,y,z);
                    if(found) {
                      entry=key|found;cache[index]=entry;hit=true;
                      if(firstColumn && carry) planeRowCarry.rememberMaterial(x,y,z,found);
                    }
                  }
                }
              }
#else
              const PlaneCacheWord entry=cache[index];
              const bool hit=(entry & ~PLANE_MATERIAL_MASK)==key;
#endif
              PROF(++prof.visits; if(hit) ++prof.cacheHits; else ++prof.cacheMisses);
              if(hit) {LAB_COUNT(8);block=uint8_t(entry&PLANE_MATERIAL_MASK);LAB_PLANE_TRACE_EVENT(11,x,y,z,lanes.t[i],block,lanes.t[i],0);}
#if PLANE_CACHE_STATS
              if(sweep_diagnostics) { if(hit) ++hits; else ++misses; }
#endif
              if(!hit) {
#if !defined(ENGINE_BROWSER_LIMITS)
                bool empty=(emptySize && (x&~(emptySize-1))==emptyX && (y&~(emptySize-1))==emptyY && (z&~(emptySize-1))==emptyZ);
#endif
                PROF(if(empty) ++prof.emptyReuse);
                if(empty){LAB_COUNT(9);LAB_PLANE_TRACE_EVENT(12,x,y,z,lanes.t[i],emptySize,lanes.t[i],0);}
                bool residentRecord=false;
                if(!empty) {
#if defined(ENGINE_BROWSER_LIMITS)
                  if(!localCache) col=&getRingColumn(x>>3,z>>3);
                  else
#endif
                  if(cachedX!=(x>>3)||cachedZ!=(z>>3)) {cachedX=x>>3;cachedZ=z>>3;col=&getRingColumn(cachedX,cachedZ);}
                  residentRecord=unsigned(y)<unsigned(active_world_h)&&chunkNonempty(*col,y>>3);
                  LAB_COUNT(3);
                  if(residentRecord && !chunkInline(*col,y>>3) && chunkSlot(*col,y>>3)!=resLast) {resLast=chunkSlot(*col,y>>3); resTouchSlot(resLast);}
                  const int size=residentRecord?hddaChunkEmptySize(*col,y>>3,lx,ly,lz):8;
                  LAB_PLANE_TRACE_EVENT(13,x,y,z,lanes.t[i],size,lanes.t[i],0);
                  PROF(++prof.size[size]);
                  if(size) {emptySize=size;emptyX=x&~(size-1);emptyY=y&~(size-1);emptyZ=z&~(size-1);empty=true;emptyUnknown=!residentRecord && resColumnUnknown(*col,y>>3);}
#if defined(ENGINE_BROWSER_LIMITS)
                  if(size && carry) planeRowCarry.rememberEmpty(x,y,z,size,emptyUnknown);
                  if(size && edgeRevision) planeEdgeHistory.rememberEmpty(x,y,z,size,emptyUnknown,edgeRevision);
#endif
                  if(sweep_diagnostics) {++sweep_stats.chunk_tests;if(size>1)++sweep_stats.chunk_rejects;}
                }
                // hddaEmptySize()==0 already proves this voxel occupied.
                if(!empty && residentRecord) {
                  LAB_COUNT(5);block=chunkVoxel(*col,y>>3,lx,ly,lz);
#if defined(ENGINE_BROWSER_LIMITS)
                  if(block && carry) planeRowCarry.rememberMaterial(x,y,z,block);
                  if(block && edgeRevision) planeEdgeHistory.rememberMaterial(x,y,z,block,edgeRevision);
#endif
                }
                if(sweep_diagnostics && !empty && !block) ++sweep_stats.fine_cells;
#if defined(ENGINE_BROWSER_LIMITS)
                if(localCache)
#endif
                cache[index]=key|block;
              }
              if(block) {
                const int axis=lanes.axis[i];
                const bool glass_cutout=(block==BLOCK_GLASS && render_style==RS_TEXTURE);
                bool skipGlass=false;
                if(glass_cutout) {
                  const int dir_sign=axis==1?sy:((axis==0)==xm?sm:lanes.sn[i]);
                  if(glassFaceHidden(x,y,z,axis,dir_sign,lanes.steps[i]==0)) skipGlass=true;
                }
                if(!skipGlass) {
                  const int32_t dx=bx+(base+i)*rx, dz=bz+(base+i)*rz;
                  const int32_t px=ox+(int32_t)(((int64_t)lanes.t[i]*dx)>>16);
                  const int32_t pz=oz+(int32_t)(((int64_t)lanes.t[i]*dz)>>16);
                  const int32_t yy=oy+(int32_t)(((int64_t)lanes.t[i]*dy)>>16);
                  const int32_t u=axis==0?pz:px, v=axis==1?pz:yy;
                  const int tu=(u>>(FP_SHIFT-4))&15, tv=15-((v>>(FP_SHIFT-4))&15);
                  const uint8_t pal=texelRead(block,axis==1&&dy<0,(unsigned)((tv<<4)|tu));
                  if(!(glass_cutout && pal==GLASS_PANE_PAL)) {
                    PROF(++prof.hits);
                    LAB_PLANE_TRACE_EVENT(3,x,y,z,lanes.t[i],block,lanes.t[i],0);
                    LAB_NATIVE_HIT(base+i,py,block,axis,dy,lanes.t[i],u,v,dx,dz);
                    LAB_NATIVE_STEPS(lanes.steps[i]);
                    strip_buf[base+i]=sweepShadePal(block,pal,axis,dy,lanes.t[i],tu,tv,cfg.fog_enabled);
                    pending.clear(i); break;
                  }
                }
              }
              // A proven-empty aligned cube permits a per-lane jump.
              // Preserve the exact event order, saturation and step budget;
              // no occupancy/cache accesses inside this bounded event loop.
              if(Jump && emptySize>1 && (x&~(emptySize-1))==emptyX &&
                 (y&~(emptySize-1))==emptyY && (z&~(emptySize-1))==emptyZ) {
                LAB_COUNT(7);
                if(emptyUnknown) {   // V64b (R1): first unknown subchunk of this lane; Fog stops the lane here
                  const uint32_t laneBit=1U<<((base+i)&31); uint32_t &laneWord=res_hole_lanes[(base+i)>>5];
                  if(!(laneWord&laneBit)) {laneWord|=laneBit; resNoteFirstUnknown(x>>3,z>>3,y>>3);}
                  if(unknown_fog) {pending.clear(i); break;}   // strip_buf already holds the sky colour
                }
                LAB_PLANE_TRACE_EVENT(1,x,y,z,lanes.t[i],emptySize,lanes.t[i],0);
                const int em=xm?emptyX:emptyZ, en=xm?emptyZ:emptyX;
                bool batched=false;
                if(emptySize==8) {
                  const int p[3]={x,y,z}, sign[3]={xm?sm:lanes.sn[i],sy,xm?lanes.sn[i]:sm};
                  const int32_t t[3]={xm?lanes.tm[i]:lanes.tn[i],lanes.ty[i],xm?lanes.tn[i]:lanes.tm[i]};
                  const int32_t d[3]={xm?lanes.dm[i]:lanes.dn[i],ddy,xm?lanes.dn[i]:lanes.dm[i]}; CubeExit e;
                  if(cubeExit8(p,sign,t,d,budget-lanes.steps[i],e)) {
                    const int cm=e.count[xm?0:2],cn=e.count[xm?2:0],cy=e.count[1];
                    laneM+=sm*cm; lanes.n[i]+=lanes.sn[i]*cn; lanes.y[i]+=sy*cy;
                    lanes.tm[i]=cubeAdvance(lanes.tm[i],lanes.dm[i],cm); lanes.tn[i]=cubeAdvance(lanes.tn[i],lanes.dn[i],cn); lanes.ty[i]=cubeAdvance(lanes.ty[i],ddy,cy);
                    PROF(++prof.fast8; prof.batchedEvents+=cm+cn+cy);
                    lanes.steps[i]+=cm+cn+cy; lanes.axis[i]=e.axis; lanes.t[i]=e.dist;batched=true;
                  }
                }
                PROF(if(emptySize==8 && !batched) ++prof.fallback8);
                if(!batched) {
#if TRAVERSAL_PROFILE
                const unsigned histStart=lanes.steps[i];
#endif
                do {
#if PLANE_FAST_AXIS
                  const uint8_t event=planeSelectAxis(lanes.tm[i],lanes.tn[i],lanes.ty[i],xm);
                  if(event==1) {
#else
                  if(lanes.ty[i]<=lanes.tm[i] && lanes.ty[i]<=lanes.tn[i] && lanes.ty[i]!=inf) {
#endif
                    lanes.t[i]=lanes.ty[i]; lanes.ty[i]=advance(lanes.ty[i],ddy); lanes.y[i]+=sy; lanes.axis[i]=1;
#if PLANE_FAST_AXIS
                  } else if(event==2) {
#else
                  } else if(lanes.tn[i]!=inf && (lanes.tn[i]<lanes.tm[i] || (xm && lanes.tn[i]==lanes.tm[i]))) {
#endif
                    lanes.t[i]=lanes.tn[i]; lanes.tn[i]=advance(lanes.tn[i],lanes.dn[i]); lanes.n[i]+=lanes.sn[i]; lanes.axis[i]=xm?2:0;
#if PLANE_FAST_AXIS
                  } else if(event==0) {
#else
                  } else if(lanes.tm[i]!=inf) {
#endif
                    lanes.t[i]=lanes.tm[i]; lanes.tm[i]=advance(lanes.tm[i],lanes.dm[i]); laneM+=sm; lanes.axis[i]=xm?0:2;
                  } else {pending.clear(i); break;}
                  ++lanes.steps[i]; PROF(++prof.iterativeEvents);
                } while(lanes.steps[i]<budget && (unsigned)laneM<boundM &&
                        (unsigned)lanes.n[i]<boundN && (unsigned)(lanes.y[i]-ylo)<=(unsigned)(yhi-ylo) &&
                        (laneM&~(emptySize-1))==em && (lanes.n[i]&~(emptySize-1))==en &&
                        (lanes.y[i]&~(emptySize-1))==emptyY);
#if TRAVERSAL_PROFILE
                PROF(++cubeHistogram[emptySize][lanes.steps[i]-histStart]);
#endif
                }
                LAB_CUBE_EXIT(emptySize,x,y,z,xm?laneM:lanes.n[i],lanes.y[i],xm?lanes.n[i]:laneM);
                if((x&~(emptySize-1))!=((xm?laneM:lanes.n[i])&~(emptySize-1)) || (y&~(emptySize-1))!=(lanes.y[i]&~(emptySize-1)) || (z&~(emptySize-1))!=((xm?lanes.n[i]:laneM)&~(emptySize-1))) {
                  LAB_PLANE_TRACE_EVENT(2,x,y,z,lanes.t[i],emptySize,lanes.t[i],0);
                }
                if(!pending.test(i) || lanes.steps[i]>=budget || (unsigned)laneM>=boundM ||
                   (unsigned)lanes.n[i]>=boundN || (unsigned)(lanes.y[i]-ylo)>(unsigned)(yhi-ylo)) {
                  pending.clear(i); break;
                }
                if(laneM!=m) break; // sleep until the cube's exit plane
                continue; // minor-axis exit within this same plane
              }
              // Tie order: Y, Z, X, matching original traversal.
              PROF(if(lanes.ty[i]!=inf || lanes.tn[i]!=inf || lanes.tm[i]!=inf) ++prof.iterativeEvents);
#if PLANE_FAST_AXIS
              const uint8_t event=planeSelectAxis(lanes.tm[i],lanes.tn[i],lanes.ty[i],xm);
              if(event==1) {
#else
              if(lanes.ty[i]<=lanes.tm[i] && lanes.ty[i]<=lanes.tn[i] && lanes.ty[i]!=inf) {
#endif
                lanes.t[i]=lanes.ty[i]; lanes.ty[i]=advance(lanes.ty[i],ddy); lanes.y[i]+=sy; lanes.axis[i]=1; ++lanes.steps[i]; LAB_PLANE_TRACE_EVENT(15,x,y,z,lanes.t[i],1,lanes.t[i],0);
#if PLANE_FAST_AXIS
              } else if(event==2) {
#else
              } else if(lanes.tn[i]!=inf && (lanes.tn[i]<lanes.tm[i] || (xm && lanes.tn[i]==lanes.tm[i]))) {
#endif
                lanes.t[i]=lanes.tn[i]; lanes.tn[i]=advance(lanes.tn[i],lanes.dn[i]); lanes.n[i]+=lanes.sn[i]; lanes.axis[i]=xm?2:0; ++lanes.steps[i]; LAB_PLANE_TRACE_EVENT(15,x,y,z,lanes.t[i],1,lanes.t[i],0);
#if PLANE_FAST_AXIS
              } else if(event==0) {
#else
              } else if(lanes.tm[i]!=inf) {
#endif
                lanes.t[i]=lanes.tm[i]; lanes.tm[i]=advance(lanes.tm[i],lanes.dm[i]); lanes.axis[i]=xm?0:2; ++lanes.steps[i]; LAB_PLANE_TRACE_EVENT(15,x,y,z,lanes.t[i],1,lanes.t[i],0); if(Jump) laneM+=sm; break;
              } else {pending.clear(i);break;}
            }
            LAB_PLANE_TRACE_DEPTH(lanes.t[i]);
            LAB_NATIVE_STEPS(lanes.steps[i]);
            if(lanes.steps[i]>=budget || (unsigned)lanes.n[i]>=boundN || (unsigned)(lanes.y[i]-ylo)>(unsigned)(yhi-ylo)) pending.clear(i);
            if(Jump && pending.test(i)) {
              if((unsigned)laneM>=boundM) pending.clear(i);
              else {
                lanes.resume[i]=(PlaneResume)laneM;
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
    for(unsigned w=0;w<(SCREEN_W+31)/32;++w) if(res_hole_lanes[w]) resAddHoles((unsigned)__builtin_popcount(res_hole_lanes[w]));
    renderPixels(0,py,SCREEN_W,1,strip_buf);
    PROF(prof.lcdUs+=platformMicros()-lcdStart);
    if(((py-start)&7)==0) { renderPixelsClose(); platformYield(); }
  }
  renderPixelsClose();
#if PLANE_CACHE_STATS
  if(sweep_diagnostics) platformLog("[Plane cache] hits=%lu misses=%lu\n", (unsigned long)hits, (unsigned long)misses);
#endif
}

template<bool Jump,unsigned N>
static void PLANE_ATTR renderPlaneSweepAoS(int32_t ox,int32_t oy,int32_t oz,
    int32_t fx,int32_t fy,int32_t fz,int32_t rx,int32_t rz,
    int32_t ux,int32_t uy,int32_t uz) {
  const int width=plane_width;
  if(!plane_lanesAoS || plane_lane_capacityAoS!=(unsigned)width) {bench_render_failed=true; return;}
  PlaneLane *lanes=plane_lanesAoS;

  PlaneCacheWord cache[8];
#if defined(ENGINE_BROWSER_LIMITS)
  const bool localCache=planeHostCacheMode!=0;
  const bool sharedCache=planeHostCacheMode==2;
  const bool carry=sharedCache && N<4 && width<SCREEN_W;
#endif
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
  const bool clouds=cloudsActive();
  for(int py=renderRowStart(start,stride);py<render_row_hi;py+=stride) {
    uint32_t res_hole_lanes[(SCREEN_W+31)/32]={};   // V64a (R0): lanes of this row that met unknown space
    const int ny=VIEW_H/2-py;
    const int32_t dy=fy+ny*uy, bx=fx+ny*ux-SCREEN_W/2*rx,bz=fz+ny*uz-SCREEN_W/2*rz;
    LAB_PLANE_TRACE_ROW(py,ox,oy,oz,bx,dy,bz,rx,rz);
    const int sy=dy<0?-1:1;
    const int ylo=dy<0?render_ylo:0;
    const int yhi=dy>0?render_yhi:((oy>>FP_SHIFT)>=active_world_h?(oy>>FP_SHIFT):active_world_h-1);
    PROF(++prof.rows);
    const int32_t ddy=sweepDelta(dy);
    const int32_t cloudT=clouds&&ddy!=0x3fffffff?cloudRayT(oy,dy,(uint32_t)ddy,20):0;
    if((unsigned)((oy>>FP_SHIFT)-ylo)>(unsigned)(yhi-ylo)) {
      PROF(++prof.rejectedRows);
      const uint16_t sky=renderSky(dy);
      if(cloudT) cloudSkyRow(strip_buf,SCREEN_W,sky,cloudT,dy,ox,oz,bx,bz,rx,rz);
      else for(int px=0;px<SCREEN_W;++px) strip_buf[px]=sky;
    } else {
    const int32_t firstY=first(oy,dy,ddy);
    const uint16_t rowSky=renderSky(dy);
    // V63hr: the sky under the row is filled once, before the lanes (hits overwrite it); clouds step along the row
    if(cloudT) cloudSkyRow(strip_buf,SCREEN_W,rowSky,cloudT,dy,ox,oz,bx,bz,rx,rz);
    else for(int px=0;px<SCREEN_W;++px) strip_buf[px]=rowSky;
#if defined(ENGINE_BROWSER_LIMITS)
    if(carry) planeRowCarry.begin();
#endif
    for(int base=0;base<SCREEN_W;base+=width) {
      const int count=SCREEN_W-base<width?SCREEN_W-base:width;
#if TRAVERSAL_PROFILE
      const uint32_t initStart=platformMicros();
#endif
      PROF(prof.rays+=count);
      PlaneMask<N> groups[4];
      for(int i=0;i<count;++i) {
                PlaneLane &a=lanes[i];

        const int32_t dx=bx+(base+i)*rx, dz=bz+(base+i)*rz;
        const bool xmajor=abs(dx)>=abs(dz);
        const int32_t major=xmajor?dx:dz, minor=xmajor?dz:dx;
        const unsigned group=(xmajor?0:2)+(major<0?1:0);
        groups[group].set(i);
        a.dm=sweepDelta(major); a.dn=sweepDelta(minor);
        a.tm=first(xmajor?ox:oz,major,a.dm); a.tn=first(xmajor?oz:ox,minor,a.dn);
        a.ty=firstY;
        a.n=(xmajor?oz:ox)>>FP_SHIFT; a.y=oy>>FP_SHIFT;
        a.sn=minor<0?-1:1; a.t=0; a.axis=0; a.steps=0;
        a.resume=(PlaneResume)((xmajor?ox:oz)>>FP_SHIFT);
      }
#if TRAVERSAL_PROFILE
      const uint32_t traversalStart=platformMicros();
      PROF(prof.initUs+=traversalStart-initStart);
#endif
      for(unsigned g=0;g<4;++g) {
        auto pending=groups[g]; if(!pending) continue;
        const bool xm=g<2; const int sm=(g&1)?-1:1;
        int m=(xm?ox:oz)>>FP_SHIFT;
        const unsigned boundM=xm?active_world_w:active_world_d;
        const unsigned boundN=xm?active_world_d:active_world_w;
        // Cache the last visited aligned XZ chunk across lanes and planes.
        int cachedX=-1,cachedZ=-1; const ChunkColumn *col=nullptr;
        // A cached proven-empty 3D region can be reused across lanes.
        int emptyX=-1,emptyY=-1,emptyZ=-1,emptySize=0;
        bool emptyUnknown=false; PoolSlot resLast=INVALID_SLOT;   // V64a: the cached empty cube is unloaded space
        // Major/minor orientation is group-local; reset before any group reuse.
#if defined(ENGINE_BROWSER_LIMITS)
        if(localCache)
#endif
        memset(cache,0xff,sizeof(cache));
        uint8_t yieldCounter=0;
        while(pending && (unsigned)m<boundM) {
          if((++yieldCounter&7U)==0U) platformYield();
          PROF(++prof.planeIterations);
          int nextM=sm>0?(int)boundM:-1;
          auto todo=pending;
          while(todo) {
            const int i=todo.pop();
                    PlaneLane &a=lanes[i];

            if(Jump && a.resume!=m) {
              if(sm>0 ? a.resume<nextM : a.resume>nextM) nextM=a.resume;
              continue;
            }
            LAB_NATIVE_SELECT(base+i,py);
#if defined(ENGINE_BROWSER_LIMITS)
            const bool firstColumn=sharedCache && base+i==0;
#endif
            int laneM=m;
            LAB_PLANE_TRACE_EVENT(14,xm?m:a.n,a.y,xm?a.n:m,a.t,m,a.t,g);
            while(a.steps<budget && (unsigned)a.n<boundN && (unsigned)(a.y-ylo)<=(unsigned)(yhi-ylo)) {
              const int x=xm?m:a.n,z=xm?a.n:m,y=a.y;
              const int lx=x&7,ly=y&7,lz=z&7;
              uint8_t block=0;
              const PlaneCacheWord key=planeVoxelKey(m,a.n,y);
              const unsigned index=(unsigned(a.n)*5U+unsigned(y))&7U;
#if defined(ENGINE_BROWSER_LIMITS)
              // Off still computes an aligned cube and jumps over it, but
              // does not retain that proof for another occupancy query.
              if(!localCache) emptySize=0;
              PlaneCacheWord entry=localCache?cache[index]:0;
              bool hit=localCache && (entry & ~PLANE_MATERIAL_MASK)==key;
              bool empty=false;
              uint64_t edgeRevision=0;
              if(!hit) {
                empty=emptySize && (x&~(emptySize-1))==emptyX && (y&~(emptySize-1))==emptyY && (z&~(emptySize-1))==emptyZ;
                if(!empty && (firstColumn || (carry && base))) {
                  if(firstColumn) edgeRevision=planeEdgeRevision(x,y,z,resLast);
                  const uint8_t proof=firstColumn ? (edgeRevision?planeEdgeHistory.empty(x,y,z,edgeRevision):0)
                                                  : planeRowCarry.empty(x,y,z);
                  if(proof) {
                    emptySize=proof&15;emptyUnknown=(proof&PlaneRowCarry::UNKNOWN)!=0;
                    const int align=~(emptySize-1);
                    emptyX=x&align;emptyY=y&align;emptyZ=z&align;empty=true;
                    // Only insert what the first ray actually used in this row.
                    if(firstColumn && carry) planeRowCarry.rememberEmpty(x,y,z,emptySize,emptyUnknown);
                  } else {
                    const uint8_t found=firstColumn ? (edgeRevision?planeEdgeHistory.material(x,y,z,edgeRevision):0)
                                                    : planeRowCarry.material(x,y,z);
                    if(found) {
                      entry=key|found;cache[index]=entry;hit=true;
                      if(firstColumn && carry) planeRowCarry.rememberMaterial(x,y,z,found);
                    }
                  }
                }
              }
#else
              const PlaneCacheWord entry=cache[index];
              const bool hit=(entry & ~PLANE_MATERIAL_MASK)==key;
#endif
              PROF(++prof.visits; if(hit) ++prof.cacheHits; else ++prof.cacheMisses);
              if(hit) {LAB_COUNT(8);block=uint8_t(entry&PLANE_MATERIAL_MASK);LAB_PLANE_TRACE_EVENT(11,x,y,z,a.t,block,a.t,0);}
#if PLANE_CACHE_STATS
              if(sweep_diagnostics) { if(hit) ++hits; else ++misses; }
#endif
              if(!hit) {
#if !defined(ENGINE_BROWSER_LIMITS)
                bool empty=(emptySize && (x&~(emptySize-1))==emptyX && (y&~(emptySize-1))==emptyY && (z&~(emptySize-1))==emptyZ);
#endif
                PROF(if(empty) ++prof.emptyReuse);
                if(empty){LAB_COUNT(9);LAB_PLANE_TRACE_EVENT(12,x,y,z,a.t,emptySize,a.t,0);}
                bool residentRecord=false;
                if(!empty) {
#if defined(ENGINE_BROWSER_LIMITS)
                  if(!localCache) col=&getRingColumn(x>>3,z>>3);
                  else
#endif
                  if(cachedX!=(x>>3)||cachedZ!=(z>>3)) {cachedX=x>>3;cachedZ=z>>3;col=&getRingColumn(cachedX,cachedZ);}
                  residentRecord=unsigned(y)<unsigned(active_world_h)&&chunkNonempty(*col,y>>3);
                  LAB_COUNT(3);
                  if(residentRecord && !chunkInline(*col,y>>3) && chunkSlot(*col,y>>3)!=resLast) {resLast=chunkSlot(*col,y>>3); resTouchSlot(resLast);}
                  const int size=residentRecord?hddaChunkEmptySize(*col,y>>3,lx,ly,lz):8;
                  LAB_PLANE_TRACE_EVENT(13,x,y,z,a.t,size,a.t,0);
                  PROF(++prof.size[size]);
                  if(size) {emptySize=size;emptyX=x&~(size-1);emptyY=y&~(size-1);emptyZ=z&~(size-1);empty=true;emptyUnknown=!residentRecord && resColumnUnknown(*col,y>>3);}
#if defined(ENGINE_BROWSER_LIMITS)
                  if(size && carry) planeRowCarry.rememberEmpty(x,y,z,size,emptyUnknown);
                  if(size && edgeRevision) planeEdgeHistory.rememberEmpty(x,y,z,size,emptyUnknown,edgeRevision);
#endif
                  if(sweep_diagnostics) {++sweep_stats.chunk_tests;if(size>1)++sweep_stats.chunk_rejects;}
                }
                // hddaEmptySize()==0 already proves this voxel occupied.
                if(!empty && residentRecord) {
                  LAB_COUNT(5);block=chunkVoxel(*col,y>>3,lx,ly,lz);
#if defined(ENGINE_BROWSER_LIMITS)
                  if(block && carry) planeRowCarry.rememberMaterial(x,y,z,block);
                  if(block && edgeRevision) planeEdgeHistory.rememberMaterial(x,y,z,block,edgeRevision);
#endif
                }
                if(sweep_diagnostics && !empty && !block) ++sweep_stats.fine_cells;
#if defined(ENGINE_BROWSER_LIMITS)
                if(localCache)
#endif
                cache[index]=key|block;
              }
              if(block) {
                const int axis=a.axis;
                const bool glass_cutout=(block==BLOCK_GLASS && render_style==RS_TEXTURE);
                bool skipGlass=false;
                if(glass_cutout) {
                  const int dir_sign=axis==1?sy:((axis==0)==xm?sm:a.sn);
                  if(glassFaceHidden(x,y,z,axis,dir_sign,a.steps==0)) skipGlass=true;
                }
                if(!skipGlass) {
                  const int32_t dx=bx+(base+i)*rx, dz=bz+(base+i)*rz;
                  const int32_t px=ox+(int32_t)(((int64_t)a.t*dx)>>16);
                  const int32_t pz=oz+(int32_t)(((int64_t)a.t*dz)>>16);
                  const int32_t yy=oy+(int32_t)(((int64_t)a.t*dy)>>16);
                  const int32_t u=axis==0?pz:px, v=axis==1?pz:yy;
                  const int tu=(u>>(FP_SHIFT-4))&15, tv=15-((v>>(FP_SHIFT-4))&15);
                  const uint8_t pal=texelRead(block,axis==1&&dy<0,(unsigned)((tv<<4)|tu));
                  if(!(glass_cutout && pal==GLASS_PANE_PAL)) {
                    PROF(++prof.hits);
                    LAB_PLANE_TRACE_EVENT(3,x,y,z,a.t,block,a.t,0);
                    LAB_NATIVE_HIT(base+i,py,block,axis,dy,a.t,u,v,dx,dz);
                    LAB_NATIVE_STEPS(a.steps);
                    strip_buf[base+i]=sweepShadePal(block,pal,axis,dy,a.t,tu,tv,cfg.fog_enabled);
                    pending.clear(i); break;
                  }
                }
              }
              // A proven-empty aligned cube permits a per-lane jump.
              // Preserve the exact event order, saturation and step budget;
              // no occupancy/cache accesses inside this bounded event loop.
              if(Jump && emptySize>1 && (x&~(emptySize-1))==emptyX &&
                 (y&~(emptySize-1))==emptyY && (z&~(emptySize-1))==emptyZ) {
                LAB_COUNT(7);
                if(emptyUnknown) {   // V64b (R1): first unknown subchunk of this lane; Fog stops the lane here
                  const uint32_t laneBit=1U<<((base+i)&31); uint32_t &laneWord=res_hole_lanes[(base+i)>>5];
                  if(!(laneWord&laneBit)) {laneWord|=laneBit; resNoteFirstUnknown(x>>3,z>>3,y>>3);}
                  if(unknown_fog) {pending.clear(i); break;}   // strip_buf already holds the sky colour
                }
                LAB_PLANE_TRACE_EVENT(1,x,y,z,a.t,emptySize,a.t,0);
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
                  } else {pending.clear(i); break;}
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
                if((x&~(emptySize-1))!=((xm?laneM:a.n)&~(emptySize-1)) || (y&~(emptySize-1))!=(a.y&~(emptySize-1)) || (z&~(emptySize-1))!=((xm?a.n:laneM)&~(emptySize-1))) {
                  LAB_PLANE_TRACE_EVENT(2,x,y,z,a.t,emptySize,a.t,0);
                }
                if(!pending.test(i) || a.steps>=budget || (unsigned)laneM>=boundM ||
                   (unsigned)a.n>=boundN || (unsigned)(a.y-ylo)>(unsigned)(yhi-ylo)) {
                  pending.clear(i); break;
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
                a.t=a.ty; a.ty=advance(a.ty,ddy); a.y+=sy; a.axis=1; ++a.steps; LAB_PLANE_TRACE_EVENT(15,x,y,z,a.t,1,a.t,0);
#if PLANE_FAST_AXIS
              } else if(event==2) {
#else
              } else if(a.tn!=inf && (a.tn<a.tm || (xm && a.tn==a.tm))) {
#endif
                a.t=a.tn; a.tn=advance(a.tn,a.dn); a.n+=a.sn; a.axis=xm?2:0; ++a.steps; LAB_PLANE_TRACE_EVENT(15,x,y,z,a.t,1,a.t,0);
#if PLANE_FAST_AXIS
              } else if(event==0) {
#else
              } else if(a.tm!=inf) {
#endif
                a.t=a.tm; a.tm=advance(a.tm,a.dm); a.axis=xm?0:2; ++a.steps; LAB_PLANE_TRACE_EVENT(15,x,y,z,a.t,1,a.t,0); if(Jump) laneM+=sm; break;
              } else {pending.clear(i);break;}
            }
            LAB_PLANE_TRACE_DEPTH(a.t);
            LAB_NATIVE_STEPS(a.steps);
            if(a.steps>=budget || (unsigned)a.n>=boundN || (unsigned)(a.y-ylo)>(unsigned)(yhi-ylo)) pending.clear(i);
            if(Jump && pending.test(i)) {
              if((unsigned)laneM>=boundM) pending.clear(i);
              else {
                a.resume=(PlaneResume)laneM;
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
    for(unsigned w=0;w<(SCREEN_W+31)/32;++w) if(res_hole_lanes[w]) resAddHoles((unsigned)__builtin_popcount(res_hole_lanes[w]));
    renderPixels(0,py,SCREEN_W,1,strip_buf);
    PROF(prof.lcdUs+=platformMicros()-lcdStart);
    if(((py-start)&7)==0) { renderPixelsClose(); platformYield(); }
  }
  renderPixelsClose();
#if PLANE_CACHE_STATS
  if(sweep_diagnostics) platformLog("[Plane cache] hits=%lu misses=%lu\n", (unsigned long)hits, (unsigned long)misses);
#endif
}


#include "renderer_hsweep.h"

static void engineRenderViewport() {
  resFrameBegin();   // V64a (R0)
  cloudFrameSetup();   // V63hr: clouds anchored to world coordinates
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

  if (renderer_mode >= 2)
    MinespcloneDiag::setStageQuiet(MinespcloneDiag::STAGE_GAME_RENDER_PLANE_SWEEP);
  else if (vertical_sweep)
    MinespcloneDiag::setStageQuiet(MinespcloneDiag::STAGE_GAME_RENDER_VERTICAL_SWEEP);
  else
    MinespcloneDiag::setStageQuiet(MinespcloneDiag::STAGE_GAME_RENDER_HDDA);

  if (renderer_mode == 4) {
    renderHorizontalSweep(eyeX,eyeY,eyeZ,fwdX,fwdY,fwdZ,rightStepX,rightStepZ,upStepX,upStepY,upStepZ);
  } else if (renderer_mode >= 2) {
    if (renderer_mode==2) {
      if (plane_width<=32) renderPlaneSweepSoA<true,1>(eyeX,eyeY,eyeZ,fwdX,fwdY,fwdZ,rightStepX,rightStepZ,upStepX,upStepY,upStepZ);
      else if (plane_width<=64) renderPlaneSweepSoA<true,2>(eyeX,eyeY,eyeZ,fwdX,fwdY,fwdZ,rightStepX,rightStepZ,upStepX,upStepY,upStepZ);
      else renderPlaneSweepSoA<true,4>(eyeX,eyeY,eyeZ,fwdX,fwdY,fwdZ,rightStepX,rightStepZ,upStepX,upStepY,upStepZ);
    }
    else {
      if (plane_width<=32) renderPlaneSweepAoS<true,1>(eyeX,eyeY,eyeZ,fwdX,fwdY,fwdZ,rightStepX,rightStepZ,upStepX,upStepY,upStepZ);
      else if (plane_width<=64) renderPlaneSweepAoS<true,2>(eyeX,eyeY,eyeZ,fwdX,fwdY,fwdZ,rightStepX,rightStepZ,upStepX,upStepY,upStepZ);
      else renderPlaneSweepAoS<true,4>(eyeX,eyeY,eyeZ,fwdX,fwdY,fwdZ,rightStepX,rightStepZ,upStepX,upStepY,upStepZ);
    }
  } else if (vertical_sweep) {
    renderVerticalSweep(eyeX, eyeY, eyeZ, cy, sy, player.pitch, fov_scale, aspect);
  } else if (cfg.fog_enabled) {
    renderStripsSpecialized<true>(eyeX, eyeY, eyeZ, fwdX, fwdY, fwdZ,
        rightStepX, rightStepZ, upStepX, upStepY, upStepZ, cfg.max_ray_steps,
        cfg.show_crosshair, cfg.interlaced_lcd, lcd_interlace_phase);
  } else {
    renderStripsSpecialized<false>(eyeX, eyeY, eyeZ, fwdX, fwdY, fwdZ,
        rightStepX, rightStepZ, upStepX, upStepY, upStepZ, cfg.max_ray_steps,
        cfg.show_crosshair, cfg.interlaced_lcd, lcd_interlace_phase);
  }
  lcd_interlace_phase ^= 1;
  resFrameEnd(worldNowMs());   // V64a (R0)
}
