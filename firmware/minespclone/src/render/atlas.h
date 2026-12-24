#pragma once
// Texture atlas, palette LUT and texel cache (split from renderer.h, Refactor v2 Phase 4).
// Included only by renderer.h, in order; do not include elsewhere.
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
