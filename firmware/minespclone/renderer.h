#pragma once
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
// V63hk: glass = light frame (22), pale blue pane (25), two white glints (26). Opaque to rays: the tracers stop at the
// first occupied voxel, so glass looks like glass but does not show the world behind it (same as water and leaves).
static constexpr bool atlasEdge(unsigned x, unsigned y) { return x == 0 || x == 15 || y == 0 || y == 15; }
static constexpr uint8_t atlasGlassPixel(unsigned x, unsigned y) {
  return atlasEdge(x, y) ? 22 :
         (((x + y) == 6 || (x + y) == 7) && x >= 2 && x <= 6) || ((x + y) == 13 && x >= 7 && x <= 10) ? 26 : 25;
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
         block == BLOCK_CLOUD ? (y > 11 ? 22 : 23) :
         block == BLOCK_SNOW ? ((hash2d(x, y, 42) & 7U) == 0 ? 22 : 26) :
         block == BLOCK_ICE ? ((hash2d(x, y, 42) & 3U) == 0 ? 25 : 24) :
         block == BLOCK_GLASS ? atlasGlassPixel(x, y) :
         block == BLOCK_CACTUS ? atlasCactusSidePixel(x, y) : 0;
}
static constexpr uint8_t atlasTopPixel(unsigned block, unsigned x, unsigned y) {
  return block == BLOCK_GRASS ? atlasGrassGreen(x, y) :
         block == BLOCK_DIRT ? atlasDirtBase(x, y) :
         block == BLOCK_WOOD ? atlasWoodTopPixel(x, y) :
         block == BLOCK_CLOUD ? 23 :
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
#include "render_output.h"
// Sky colour for a ray that leaves the world; non-texture output modes use black.
static inline uint16_t renderSky(int32_t slope) {
  return render_style == RS_TEXTURE ? palette_lut[0][slope > 7500 ? 24 : 25] : (uint16_t)0;
}

// Sky cloud layer: 32x32 1-bit tile in flash (128 B, 8x8 blocks per cell).
// Modes: 0 = Off (plain sky), 1 = Fast (flat layer), 2 = Fancy (3D blocky 3-block-thick slab).
// Reuses the per-row Y reciprocal (deltaDistY / sweepDelta / sweep_inv_slope) so there is
// zero division per sky pixel; scanline renderers step (u, v) linearly with zero multiplies.
enum : uint8_t { CLOUD_OFF = 0, CLOUD_FAST = 1, CLOUD_FANCY = 2, CLOUD_MODE_COUNT = 3 };
static uint8_t sky_cloud_mode = CLOUD_FAST;
static constexpr int32_t SKY_CLOUD_HEIGHT_PAD = 10;   // blocks above active_world_h (bottom face)
static constexpr int32_t SKY_CLOUD_THICKNESS  = 3;    // blocks thick in Fancy mode
static constexpr int32_t SKY_CLOUD_MIN_SLOPE  = 6000;  // Q16.16 (~5.2 deg): dissolves into horizon sky
static constexpr int32_t SKY_CLOUD_FADE_SHIFT = 10;    // 16 smooth blend steps over 16384 slope units (~5.2..18.9 deg)
static constexpr int32_t SKY_CLOUD_DRIFT_Q16_PER_SEC = 42000;  // ~0.64 blocks/sec eastbound drift (1 cell every ~12.5 s)
static int32_t  sky_cloud_drift_u = 0;                 // Q16.16 drift offset, wrapped cleanly mod 256 blocks
static uint32_t sky_cloud_last_us = 0;

static inline void skyCloudUpdateDrift() {
  const uint32_t now = platformMicros();
  if (sky_cloud_last_us != 0) {
    uint32_t dt_us = now - sky_cloud_last_us;
    if (dt_us > 250000U) dt_us = 250000U;
    const int32_t du = (int32_t)(((uint64_t)dt_us * (uint64_t)SKY_CLOUD_DRIFT_Q16_PER_SEC) / 1000000ULL);
    sky_cloud_drift_u = (sky_cloud_drift_u + du) & 0x00FFFFFF;
  }
  sky_cloud_last_us = now;
}

static inline int32_t skyCloudOriginU(int32_t eyeX) {
  return ((eyeX >> 4) + ((stream_offset_x & 255) << 16) + sky_cloud_drift_u) & 0x00FFFFFF;
}

static inline int32_t skyCloudOriginV(int32_t eyeZ) {
  return ((eyeZ >> 4) + ((stream_offset_z & 255) << 16)) & 0x00FFFFFF;
}

static inline uint16_t skyCloudLerp565(uint16_t sky, uint16_t col, uint32_t a16) {
  if (a16 >= 16U) return col;
  if (a16 == 0U) return sky;
  const uint32_t inv = 16U - a16;
  const uint32_t r = ((sky >> 11) * inv + (col >> 11) * a16 + 8U) >> 4;
  const uint32_t g = (((sky >> 5) & 63U) * inv + ((col >> 5) & 63U) * a16 + 8U) >> 4;
  const uint32_t b = ((sky & 31U) * inv + (col & 31U) * a16 + 8U) >> 4;
  return (uint16_t)((r << 11) | (g << 5) | b);
}

static inline uint32_t skyCloudHorizonAlpha(int32_t abs_rdy) {
  if (abs_rdy <= SKY_CLOUD_MIN_SLOPE) return 0U;
  const uint32_t a = (uint32_t)(abs_rdy - SKY_CLOUD_MIN_SLOPE) >> SKY_CLOUD_FADE_SHIFT;
  return a < 16U ? (a + 1U) : 16U;
}

static const uint8_t sky_cloud_map[128] ENGINE_FLASH = {
  0x00,0x3C,0x00,0x00,  0x00,0x7E,0x00,0x00,  0x00,0x7E,0x03,0x00,  0x00,0x3C,0x07,0x80,
  0x00,0x00,0x07,0x80,  0x00,0x00,0x03,0x00,  0x1E,0x00,0x00,0x00,  0x3F,0x00,0x00,0x00,
  0x3F,0x80,0x00,0x0E,  0x1F,0x00,0x00,0x1F,  0x0E,0x00,0x00,0x1F,  0x00,0x00,0x00,0x0E,
  0x00,0x07,0xC0,0x00,  0x00,0x0F,0xE0,0x00,  0x00,0x1F,0xF0,0x00,  0x00,0x0F,0xE0,0x00,
  0x00,0x03,0x80,0x00,  0x00,0x00,0x00,0x00,  0x07,0x80,0x00,0x00,  0x0F,0xC0,0x00,0x00,
  0x0F,0xC0,0x0F,0x00,  0x07,0x80,0x1F,0x80,  0x00,0x00,0x1F,0x80,  0x00,0x00,0x0F,0x00,
  0x00,0x00,0x00,0x00,  0x00,0x38,0x00,0x00,  0x00,0x7C,0x00,0x70,  0x00,0x7C,0x00,0xF8,
  0x00,0x38,0x00,0xF8,  0x00,0x00,0x00,0x70,  0x00,0x00,0x00,0x00,  0x00,0x00,0x00,0x00
};

static inline bool skyCloudCell(int32_t cx, int32_t cz) {
  const uint32_t ux = (uint32_t)cx & 31U;
  const uint32_t uz = (uint32_t)cz & 31U;
  const uint8_t b = platformReadByte(&sky_cloud_map[(uz << 2) | (ux >> 3)]);
  return (b & (uint8_t)(1U << (ux & 7U))) != 0;
}

static inline bool skyCloudHit(int32_t u_q16, int32_t v_q16) {
  return skyCloudCell(u_q16 >> 19, v_q16 >> 19);
}

// Trace the short 2D segment from (u0,v0) to (u1,v1) across 8-block cloud cells (Q16.16, cell = 1<<19).
// Returns sky_col if clear, cap_col if entry cell is filled, or sideX_col / sideZ_col on vertical face hit.
static inline uint16_t skyCloudTraceFancy(
    int32_t u0, int32_t v0, int32_t u1, int32_t v1,
    uint16_t sky_col, uint16_t cap_col, uint16_t sideX_col, uint16_t sideZ_col)
{
  int32_t cx = u0 >> 19;
  int32_t cz = v0 >> 19;
  if (skyCloudCell(cx, cz)) return cap_col;
  const int32_t ex = u1 >> 19;
  const int32_t ez = v1 >> 19;
  if (cx == ex && cz == ez) return sky_col;

  const int32_t du = u1 - u0;
  const int32_t dv = v1 - v0;
  const int32_t sx = du >= 0 ? 1 : -1;
  const int32_t sz = dv >= 0 ? 1 : -1;
  const int32_t adu = du >= 0 ? du : -du;
  const int32_t adv = dv >= 0 ? dv : -dv;
  const int32_t cell = 1 << 19;
  const int32_t fx = u0 & (cell - 1);
  const int32_t fz = v0 & (cell - 1);
  // Distance to first cell boundary in Q16.16 along each axis
  int64_t nextX = adu ? (int64_t)(sx > 0 ? (cell - fx) : fx) * (int64_t)adv : (1LL << 60);
  int64_t nextZ = adv ? (int64_t)(sz > 0 ? (cell - fz) : fz) * (int64_t)adu : (1LL << 60);
  const int64_t stepX = (int64_t)cell * (int64_t)adv;
  const int64_t stepZ = (int64_t)cell * (int64_t)adu;

  for (int k = 0; k < 4; ++k) {
    if (cx == ex && cz == ez) break;
    if (nextX <= nextZ) {
      cx += sx;
      nextX += stepX;
      if (skyCloudCell(cx, cz)) return sideX_col;
    } else {
      cz += sz;
      nextZ += stepZ;
      if (skyCloudCell(cx, cz)) return sideZ_col;
    }
  }
  return sky_col;
}

struct SkyCloudRow {
  uint8_t mode; // 0=inactive, 1=fast, 2=fancy
  uint16_t sky_col;
  uint16_t cap_col;
  uint16_t sideX_col;
  uint16_t sideZ_col;
  int32_t u, v, du, dv;
  int32_t u1, v1, du1, dv1;

  inline uint16_t sampleAt(int px) const {
    if (!mode) return sky_col;
    const int32_t uu = u + du * px;
    const int32_t vv = v + dv * px;
    if (mode == CLOUD_FAST) return skyCloudHit(uu, vv) ? cap_col : sky_col;
    return skyCloudTraceFancy(uu, vv, u1 + du1 * px, v1 + dv1 * px, sky_col, cap_col, sideX_col, sideZ_col);
  }
  inline uint16_t sampleNext() {
    if (!mode) return sky_col;
    uint16_t c;
    if (mode == CLOUD_FAST) {
      c = skyCloudHit(u, v) ? cap_col : sky_col;
    } else {
      c = skyCloudTraceFancy(u, v, u1, v1, sky_col, cap_col, sideX_col, sideZ_col);
      u1 += du1;
      v1 += dv1;
    }
    u += du;
    v += dv;
    return c;
  }
};

static inline int32_t sweepDelta(int32_t d);

static inline SkyCloudRow skyCloudMakeRow(
    int32_t eyeX, int32_t eyeY, int32_t eyeZ,
    int32_t rdx0, int32_t rdy, int32_t rdz0,
    int32_t rightStepX, int32_t rightStepZ,
    int32_t deltaY)
{
  SkyCloudRow r;
  r.sky_col = renderSky(rdy);
  r.mode = CLOUD_OFF;
  r.cap_col = r.sideX_col = r.sideZ_col = r.sky_col;
  r.u = r.v = r.du = r.dv = 0;
  r.u1 = r.v1 = r.du1 = r.dv1 = 0;
  if (sky_cloud_mode == CLOUD_OFF || render_style != RS_TEXTURE) return r;

  const int32_t cloudY0 = (int32_t)(active_world_h + SKY_CLOUD_HEIGHT_PAD) << FP_SHIFT;
  const int32_t cloudY1 = cloudY0 + (SKY_CLOUD_THICKNESS << FP_SHIFT);
  int32_t dh0 = 0, dh1 = 0, abs_rdy = 0;
  bool looking_up = false;
  if (eyeY < cloudY0 && rdy > SKY_CLOUD_MIN_SLOPE) {
    dh0 = cloudY0 - eyeY;
    dh1 = cloudY1 - eyeY;
    abs_rdy = rdy;
    looking_up = true;
  } else if (eyeY > cloudY1 && rdy < -SKY_CLOUD_MIN_SLOPE) {
    dh0 = eyeY - cloudY1;
    dh1 = eyeY - cloudY0;
    abs_rdy = -rdy;
  } else {
    return r;
  }

  const int32_t ox16 = skyCloudOriginU(eyeX);
  const int32_t oz16 = skyCloudOriginV(eyeZ);
  const int32_t t0 = (int32_t)(((int64_t)dh0 * (int64_t)deltaY) >> 28);
  r.u = ox16 + (int32_t)(((int64_t)t0 * (int64_t)rdx0) >> 12);
  r.v = oz16 + (int32_t)(((int64_t)t0 * (int64_t)rdz0) >> 12);
  r.du = (int32_t)(((int64_t)t0 * (int64_t)rightStepX) >> 12);
  r.dv = (int32_t)(((int64_t)t0 * (int64_t)rightStepZ) >> 12);

  const uint32_t alpha = skyCloudHorizonAlpha(abs_rdy);
  if (sky_cloud_mode == CLOUD_FANCY) {
    const int32_t t1 = (int32_t)(((int64_t)dh1 * (int64_t)deltaY) >> 28);
    r.u1 = ox16 + (int32_t)(((int64_t)t1 * (int64_t)rdx0) >> 12);
    r.v1 = oz16 + (int32_t)(((int64_t)t1 * (int64_t)rdz0) >> 12);
    r.du1 = (int32_t)(((int64_t)t1 * (int64_t)rightStepX) >> 12);
    r.dv1 = (int32_t)(((int64_t)t1 * (int64_t)rightStepZ) >> 12);
    r.cap_col   = skyCloudLerp565(r.sky_col, looking_up ? palette_lut[1][23] : palette_lut[0][23], alpha);
    r.sideX_col = skyCloudLerp565(r.sky_col, palette_lut[0][23], alpha);
    r.sideZ_col = skyCloudLerp565(r.sky_col, palette_lut[0][22], alpha);
    r.mode = CLOUD_FANCY;
  } else {
    r.cap_col = skyCloudLerp565(r.sky_col, palette_lut[0][23], alpha);
    r.mode = CLOUD_FAST;
  }
  return r;
}
static uint16_t strip_buf[SCREEN_W * STRIP_LINES];

// ============================================================================
// 4. PROCEDURAL 16x16 TEXTURE ATLASES & SHADED RGB565 PALETTE GENERATOR
// ============================================================================
static inline uint16_t rgb565(uint8_t r, uint8_t g, uint8_t b) {
  return ((uint16_t)(r & 0xF8) << 8) | ((uint16_t)(g & 0xFC) << 3) | (b >> 3);
}

// V63hj: natural, less saturated texture colours (owner: the old ones looked weird). Index roles: 0-2 bedrock,
// 2-3 stone, 4-5 dirt, 6-8 grass, 9-10 sand, 11-12 water, 13-14 bark (13 also wood rings / plank seams), 15-17 leaves,
// 18-19 cobblestone, 20-21 wood top / planks, 22-23 cloud, 24-25 sky (and ice), 26 snow, 27-29 cactus (V63hk: groove,
// body, ridge; a cooler green than leaves), 30-31 unused by textures. Glass reuses 22 (frame), 25 (pane), 26 (glints).
static constexpr uint8_t base_rgb[32][3] = {
    {  40,  40,  44 }, {  62,  62,  66 }, {  96,  96,  98 }, { 126, 126, 126 },
    { 106,  76,  50 }, { 132,  95,  63 }, {  74, 118,  44 }, {  94, 144,  54 },
    { 116, 164,  68 }, { 204, 188, 140 }, { 222, 207, 158 }, {  50,  96, 168 },
    {  70, 120, 194 }, {  80,  58,  35 }, { 108,  82,  52 }, {  42,  88,  34 },
    {  58, 110,  44 }, {  78, 130,  54 }, { 116, 116, 114 }, { 140, 140, 136 },
    { 172, 138,  88 }, { 190, 156, 104 }, { 222, 228, 234 }, { 242, 245, 249 },
    { 135, 206, 250 }, { 186, 230, 253 }, { 248, 250, 252 }, {  36,  84,  56 },
    {  52, 110,  70 }, {  74, 136,  88 }, {  16, 185, 129 }, { 244,  63,  94 },
  };

static void initTexturesAndPalette() {
  const uint8_t shade_mul[4] = { 255, 210, 174, 134 };
  for (int s = 0; s < 4; s++) {
    for (int c = 0; c < 32; c++) {
      uint8_t r = (uint16_t(base_rgb[c][0]) * shade_mul[s]) >> 8;
      uint8_t g = (uint16_t(base_rgb[c][1]) * shade_mul[s]) >> 8;
      uint8_t b = (uint16_t(base_rgb[c][2]) * shade_mul[s]) >> 8;
      palette_lut[s][c] = rgb565(r, g, b);
    }
  }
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

static inline int hddaEmptySize(const SubChunk &sc, int x, int y, int z) {
  if (!sc.y_summary) return 8;
  LAB_COUNT(2); LAB_COUNT(4);
  if (!(sc.y4[((z >> 2) << 1) | (x >> 2)] & (0x0FU << (y & 4)))) return 4;
  LAB_COUNT(1); LAB_COUNT(4);
  if (!(sc.y2[((z >> 1) << 2) | (x >> 1)] & (0x03U << (y & 6)))) return 2;
  LAB_COUNT(0); LAB_COUNT(4);
  if (!(sc.vertical_mask[(z << 3) | x] & (1U << y))) return 1;
  return 0;
}

// V41: merged 8-cube fast path. All arithmetic is bounded 32-bit.
struct CubeExit { int count[3]; int axis; int32_t dist; };
static inline int cubeCount8(int32_t t,int32_t d,int32_t limit) {
  if(t>limit) return 0;
  int n=0;
  if(t+(d<<2)<=limit) { t+=d<<2; n+=4; }
  if(t+(d<<1)<=limit) { t+=d<<1; n+=2; }
  if(t+d<=limit) ++n;
  return n+1;
}
static inline bool cubeExit8(const int p[3],const int step[3],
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
static void hddaSkipCube(int size, int32_t &vx, int32_t &vy, int32_t &vz,
    int32_t &tx, int32_t &ty, int32_t &tz,
    int32_t dx, int32_t dy, int32_t dz, int32_t sx, int32_t sy, int32_t sz,
    int &steps, int max_steps, int &axis, int32_t &dist) {
  if(size==8) {
    const int p[3]={vx,vy,vz}, sign[3]={sx,sy,sz};
    const int32_t t[3]={tx,ty,tz}, d[3]={dx,dy,dz}; CubeExit e;
    if(cubeExit8(p,sign,t,d,max_steps-steps,e)) {
      vx+=sx*e.count[0]; vy+=sy*e.count[1]; vz+=sz*e.count[2];
      tx=cubeAdvance(tx,dx,e.count[0]); ty=cubeAdvance(ty,dy,e.count[1]); tz=cubeAdvance(tz,dz,e.count[2]);
      steps+=e.count[0]+e.count[1]+e.count[2]; axis=e.axis;dist=e.dist;return;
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
static inline uint16_t blendSkyFog(uint16_t color, int32_t t, int32_t slope) {
  const int32_t end = cfg.max_ray_steps ? cfg.max_ray_steps : 1;
  const int32_t start = end >> 2;
  const int32_t d = t >> FP_SHIFT;
  if (d <= start) return color;
  const uint16_t sky = palette_lut[0][slope > 7500 ? 24 : 25];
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
template <int WORLD_H_CONST, bool FOG_ENABLED>
static uint16_t ENGINE_IRAM traceRaySpecialized(
    int32_t eyeX, int32_t eyeY, int32_t eyeZ,
    int32_t rdx,  int32_t rdy,  int32_t rdz,
    int32_t stepY, int32_t deltaDistY, int32_t initSideDistY,
    int max_steps,
    RayHit *out_hit = nullptr,
    const SkyCloudRow *cloud_row = nullptr,
    int cloud_px = 0)
{
  const int32_t stepX = (rdx >= 0) ? 1 : -1;
  const int32_t stepZ = (rdz >= 0) ? 1 : -1;

  const uint32_t absX = (uint32_t)(rdx >= 0 ? rdx : -rdx);
  const uint32_t absZ = (uint32_t)(rdz >= 0 ? rdz : -rdz);
  const bool use_hdda = (renderer_mode == 0);

  const int32_t deltaDistX = (absX < 16 || (use_hdda && absX < 512)) ? 0x07FFFFFFL : (int32_t)((1ULL << 36) / absX);
  const int32_t deltaDistZ = (absZ < 16 || (use_hdda && absZ < 512)) ? 0x07FFFFFFL : (int32_t)((1ULL << 36) / absZ);

  int32_t vx = eyeX >> FP_SHIFT;
  int32_t vy = eyeY >> FP_SHIFT;
  int32_t vz = eyeZ >> FP_SHIFT;

  const int32_t fracX = eyeX & (FP_ONE - 1);
  const int32_t fracZ = eyeZ & (FP_ONE - 1);

  int32_t sideDistX = (int32_t)(((int64_t)(stepX > 0 ? (FP_ONE - fracX) : fracX) * deltaDistX) >> FP_SHIFT);
  int32_t sideDistY = initSideDistY;
  int32_t sideDistZ = (int32_t)(((int64_t)(stepZ > 0 ? (FP_ONE - fracZ) : fracZ) * deltaDistZ) >> FP_SHIFT);

  const uint32_t boundW = (uint32_t)active_world_w;
  const uint32_t boundD = (uint32_t)active_world_d;

  int hit_axis = 0;
  int32_t dist_fp = 0;
  int steps_used = 0;

  const int ylo = (!out_hit && stepY<0) ? render_ylo : 0;
  const int yhi = (!out_hit && stepY>0) ? render_yhi : (vy > WORLD_H_CONST-1 ? vy : WORLD_H_CONST-1);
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
        if ((col.nonempty_mask >> sy) & 1U) {
          const PoolSlot slot = col.slot_idx[sy];
          if (slot != res_last) { res_last = slot; resTouchSlot(slot); }
          size = hddaEmptySize(subchunk_pool[slot], vx & 7, ly, vz & 7);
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

      if (((col.nonempty_mask >> sy) & 1U) == 0) {
        // Fast 8x8 2D macro-skip across empty sub-chunk within current Y-slab
        while ((vx >> 3) == cx && (vz >> 3) == cz) {
          if (sideDistX < sideDistZ) {
            if (sideDistX >= t_slab_end) goto advance_y_slab;
            dist_fp = sideDistX; sideDistX += deltaDistX; vx += stepX; hit_axis = 0;
          } else {
            if (sideDistZ >= t_slab_end) goto advance_y_slab;
            dist_fp = sideDistZ; sideDistZ += deltaDistZ; vz += stepZ; hit_axis = 2;
          }
          if ((uint32_t)vx >= boundW || (uint32_t)vz >= boundD) goto ray_miss;
          steps_used++;
        }
        continue;
      }

      const SubChunk *sc = &subchunk_pool[col.slot_idx[sy]];
      LAB_COUNT(5);
      const uint8_t block = subchunkGetVoxel(sc, vx & 7, ly, vz & 7);

      if (block != BLOCK_AIR) {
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
        uint8_t pal_idx;
        if (hit_axis == 1 && stepY < 0) {
          pal_idx = platformReadByte(top_atlas.ptr(block, (tex_v << 4) | tex_u));
        } else {
          pal_idx = platformReadByte(tex_atlas.ptr(block, (tex_v << 4) | tex_u));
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

      // Advance 1 step in 2D XZ until next crossing hits the Y-slab ceiling/floor
      if (sideDistX < sideDistZ) {
        if (sideDistX >= t_slab_end) break;
        dist_fp = sideDistX; sideDistX += deltaDistX; vx += stepX; hit_axis = 0;
      } else {
        if (sideDistZ >= t_slab_end) break;
        dist_fp = sideDistZ; sideDistZ += deltaDistZ; vz += stepZ; hit_axis = 2;
      }
      if ((uint32_t)vx >= boundW || (uint32_t)vz >= boundD) goto ray_miss;
      steps_used++;
    }

  advance_y_slab:
    dist_fp = sideDistY;
    sideDistY += deltaDistY;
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

  return cloud_row ? cloud_row->sampleAt(cloud_px) : renderSky(rdy);
}

static uint16_t traceCrosshairRay(
    int32_t eyeX, int32_t eyeY, int32_t eyeZ,
    int32_t rdx,  int32_t rdy,  int32_t rdz,
    RayHit *out_hit)
{
  const int32_t stepY = (rdy >= 0) ? 1 : -1;
  const uint32_t absY = (uint32_t)(rdy >= 0 ? rdy : -rdy);
  const bool use_hdda = (renderer_mode == 0);
  const int32_t deltaDistY = (absY < 16 || (use_hdda && absY < 512)) ? 0x07FFFFFFL : (int32_t)((1ULL << 36) / absY);
  const int32_t fracY = eyeY & (FP_ONE - 1);
  const int32_t initSideDistY = (int32_t)(((int64_t)(stepY > 0 ? (FP_ONE - fracY) : fracY) * deltaDistY) >> FP_SHIFT);

  if (cfg.world_h == 16) {
    return cfg.fog_enabled
      ? traceRaySpecialized<16, true>(eyeX, eyeY, eyeZ, rdx, rdy, rdz, stepY, deltaDistY, initSideDistY, cfg.max_ray_steps, out_hit)
      : traceRaySpecialized<16, false>(eyeX, eyeY, eyeZ, rdx, rdy, rdz, stepY, deltaDistY, initSideDistY, cfg.max_ray_steps, out_hit);
  } else if (cfg.world_h == 24) {
    return cfg.fog_enabled
      ? traceRaySpecialized<24, true>(eyeX, eyeY, eyeZ, rdx, rdy, rdz, stepY, deltaDistY, initSideDistY, cfg.max_ray_steps, out_hit)
      : traceRaySpecialized<24, false>(eyeX, eyeY, eyeZ, rdx, rdy, rdz, stepY, deltaDistY, initSideDistY, cfg.max_ray_steps, out_hit);
  } else {
    return cfg.fog_enabled
      ? traceRaySpecialized<32, true>(eyeX, eyeY, eyeZ, rdx, rdy, rdz, stepY, deltaDistY, initSideDistY, cfg.max_ray_steps, out_hit)
      : traceRaySpecialized<32, false>(eyeX, eyeY, eyeZ, rdx, rdy, rdz, stepY, deltaDistY, initSideDistY, cfg.max_ray_steps, out_hit);
  }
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

template <int WORLD_H_CONST, bool FOG_ENABLED>
static void ENGINE_IRAM renderStripsSpecialized(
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
    const int rowHi=rdy>=0?render_yhi:(eyeCellY>=WORLD_H_CONST?eyeCellY:WORLD_H_CONST-1);
    PROF(++prof.rows);
    if((unsigned)(eyeCellY-rowLo)>(unsigned)(rowHi-rowLo)) {
      PROF(++prof.rejectedRows);
      const int32_t deltaY = ((sky_cloud_mode != CLOUD_OFF) && (rdy > SKY_CLOUD_MIN_SLOPE || rdy < -SKY_CLOUD_MIN_SLOPE)) ? sweepDelta(rdy) : 0;
      SkyCloudRow cloudRow = skyCloudMakeRow(eyeX, eyeY, eyeZ, rdx, rdy, rdz, rightStepX, rightStepZ, deltaY);
      if (cloudRow.mode) {
        for(int px=0;px<SCREEN_W;++px) *dst++=cloudRow.sampleNext();
      } else {
        const uint16_t sky=cloudRow.sky_col;
        for(int px=0;px<SCREEN_W;++px) *dst++=sky;
      }
      if (edgeStyle) edgeSkyRow();
    } else {
    // Shared Y-axis DDA setup computed once per scanline (saves 127 64-bit divisions per row)
    const int32_t stepY = (rdy >= 0) ? 1 : -1;
    const uint32_t absY = (uint32_t)(rdy >= 0 ? rdy : -rdy);
    const bool use_hdda = (renderer_mode == 0);
    const int32_t deltaDistY = (absY < 16 || (use_hdda && absY < 512)) ? 0x07FFFFFFL : (int32_t)((1ULL << 36) / absY);
    const int32_t initSideDistY = (int32_t)(((int64_t)(stepY > 0 ? (FP_ONE - fracY) : fracY) * deltaDistY) >> FP_SHIFT);
    const SkyCloudRow cloudRow = skyCloudMakeRow(eyeX, eyeY, eyeZ, rdx, rdy, rdz, rightStepX, rightStepZ, deltaDistY);

    PROF(prof.rays+=SCREEN_W);
    EdgeLeft edgeLeft = {0, 0xFFFF, 0};
    for (int px = 0; px < SCREEN_W; px++) {
      if (edgeStyle) { style_hit_key = 0; style_hit_dist = 0xFFFF; }
      const uint16_t traced = traceRaySpecialized<WORLD_H_CONST, FOG_ENABLED>(
          eyeX, eyeY, eyeZ, rdx, rdy, rdz, stepY, deltaDistY, initSideDistY, max_steps, nullptr, &cloudRow, px);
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

    platformBeginPixels();
    platformPixels(0, strip_y, SCREEN_W, 1, strip_buf);
    platformEndPixels();
    if ((strip_y & 7) == 0) platformYield();
  }
}


// ============================================================================
// Experimental fixed-point vertical sweep. Q12.20 positions/depth,
// Q16.16 directions. One XZ DDA per screen column.
// Intersect each unresolved ray's Y interval with a 32-bit occupancy mask.
// No floating point or division in the inner traversal loop.
// ============================================================================
static int32_t sweep_slope[VIEW_H];
static uint32_t sweep_inv_slope[VIEW_H]; // unsigned Q16.16 reciprocal
static int32_t sweep_cloud_t0[VIEW_H];     // Q12.12 ray distance to cloud entry plane (0 = no clouds)
static uint8_t sweep_cloud_alpha[VIEW_H];  // bits 0..4: horizon fade alpha (1..16), bit 7: looking_up

static inline uint32_t sweepOccupancy(const ChunkColumn &col, int lx, int lz) {
  uint32_t mask = 0;
  uint32_t resident = col.nonempty_mask;
  while (resident) {
    const int sy = __builtin_ctz(resident);
    resident &= resident - 1;
    const SubChunk *sc = &subchunk_pool[col.slot_idx[sy]];
    mask |= (uint32_t)sc->vertical_mask[(lz << 3) | lx] << (sy * 8);
  }
  return mask;
}

// Inclusive bit interval, clipped to the 32-bit world column.
static inline uint32_t sweepRange(int lo, int hi) {
  if (lo > hi || hi < 0 || lo > 31) return 0;
  if (lo < 0) lo = 0;
  if (hi > 31) hi = 31;
  return (~0U << lo) & (~0U >> (31 - hi));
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
static inline int32_t sweepDelta(int32_t d) {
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

static inline uint16_t sweepShade(uint8_t block, int axis, int32_t slope,
                                  int32_t t, int32_t u, int32_t v, bool fog) {
  const int tu = (u >> (FP_SHIFT - 4)) & 15;
  const int tv = 15 - ((v >> (FP_SHIFT - 4)) & 15);
  const bool top = axis == 1 && slope < 0;
  const uint8_t pal = platformReadByte((top ? top_atlas : tex_atlas).ptr(block, (tv << 4) | tu));
  int shade = axis == 1 ? (top ? 0 : 3) : (axis == 0 ? 1 : 2);
  if (render_style != RS_TEXTURE)
    return renderStyleHit(block, (uint8_t)shade, axis, t, (unsigned)tu, (unsigned)tv, 0, cfg.max_ray_steps);
  const uint16_t color = palette_lut[shade][pal];
  return fog ? blendSkyFog(color, t, slope) : color;
}

// Saturating advance of a boundary event sequence. No signed overflow.
static inline int32_t sweepAdvance(int32_t t, int32_t delta, int n) {
  const int64_t v = (int64_t)t + (int64_t)delta*n;
  return v >= 0x3fffffff ? 0x3fffffff : (int32_t)v;
}

static inline uint32_t sweepChunkY(const ChunkColumn &col, int size, int lx, int lz) {
  uint32_t mask = 0, bits = col.nonempty_mask;
  while (bits) {
    int sy = __builtin_ctz(bits); bits &= bits-1;
    const SubChunk &sc = subchunk_pool[col.slot_idx[sy]];
    const uint8_t summary = size == 8 ? sc.y_summary : size == 4 ? sc.y4[(lz >> 2)*2 + (lx >> 2)] : sc.y2[(lz >> 1)*4 + (lx >> 1)];
    mask |= (uint32_t)summary << (sy*8);
  }
  return mask;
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

static void sweepColumn(int32_t ox, int32_t oy, int32_t oz,
                        int32_t dx, int32_t dz, int32_t slope_step,
                        uint16_t *dst, int max_steps, bool fog) {
  uint32_t pending[(VIEW_H + 31) / 32] = {};
  // Only rows inside the row window are resolved; rows outside never become pending, so the march
  // ends as soon as the visible rows are done (OLED gameplay shows a 48-row crop of the view).
  const int row_lo = render_row_lo, row_hi = render_row_hi;
  int remaining = row_hi - row_lo;
  RPROF_T0(rp_sky);
  const int32_t ox16 = skyCloudOriginU(ox), oz16 = skyCloudOriginV(oz);
  for (int py = row_lo; py < row_hi; ++py) {
    pending[py >> 5] |= 1U << (py & 31);
    const int32_t ct0 = sweep_cloud_t0[py];
    if (ct0) {
      const int32_t u0 = ox16 + (int32_t)(((int64_t)ct0 * (int64_t)dx) >> 12);
      const int32_t v0 = oz16 + (int32_t)(((int64_t)ct0 * (int64_t)dz) >> 12);
      const uint16_t sky = renderSky(sweep_slope[py]);
      const uint8_t af = sweep_cloud_alpha[py];
      const uint32_t alpha = af & 31U;
      if (sky_cloud_mode == CLOUD_FANCY) {
        const int32_t ct1 = ct0 + (int32_t)(((int64_t)(SKY_CLOUD_THICKNESS << FP_SHIFT) * (int64_t)sweep_inv_slope[py]) >> 24);
        const int32_t u1 = ox16 + (int32_t)(((int64_t)ct1 * (int64_t)dx) >> 12);
        const int32_t v1 = oz16 + (int32_t)(((int64_t)ct1 * (int64_t)dz) >> 12);
        const uint16_t cap = skyCloudLerp565(sky, (af & 0x80U) ? palette_lut[1][23] : palette_lut[0][23], alpha);
        const uint16_t sx  = skyCloudLerp565(sky, palette_lut[0][23], alpha);
        const uint16_t sz  = skyCloudLerp565(sky, palette_lut[0][22], alpha);
        dst[py] = skyCloudTraceFancy(u0, v0, u1, v1, sky, cap, sx, sz);
      } else {
        dst[py] = skyCloudHit(u0, v0) ? skyCloudLerp565(sky, palette_lut[0][23], alpha) : sky;
      }
    } else {
      dst[py] = renderSky(sweep_slope[py]);
    }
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
  uint8_t yieldCounter = 0;
  bool res_hole = false;   // V64a (R0): this screen column already counted as a hole
  while (enter < depthLimit && remaining &&
       (unsigned)vx < (unsigned)active_world_w &&
       (unsigned)vz < (unsigned)active_world_d) {
    if ((++yieldCounter & 15U) == 0U) platformYield();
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
      const ChunkColumn &col = getRingColumn(vx >> 3, vz >> 3);
      // V64b (R1): rows of unloaded subchunks; with Unknown Chunks = Fog they behave as solid and draw the sky colour.
      const uint32_t unknownRows = resColumnUnknownRows(col);
      const uint32_t fogRows = unknown_fog ? unknownRows : 0U;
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
          const uint32_t chunkY = sweepChunkY(col,size,vx&7,vz&7) | fogRows;   // V64b: Fog stops rays in unknown space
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
            const uint32_t bits = res_hole ? 0 : unknownRows;
            if (bits) {
              const int64_t lowA = eye36 + (int64_t)sweep_slope[last]*enter, lowB = eye36 + (int64_t)sweep_slope[last]*end;
              const int64_t highA = eye36 + (int64_t)sweep_slope[first]*enter, highB = eye36 + (int64_t)sweep_slope[first]*end;
              const int lo = (int)(((lowA < lowB ? lowA : lowB)-1)>>36);
              const int hi = (int)((highA > highB ? highA : highB)>>36);
              const uint32_t met = bits & sweepRange(lo,hi);
              if (met) {   // V64b (R1): the column's first unknown subchunks for R3
                res_hole = true; resNoteHole();
                for (int u = 0; u < MAX_SUB_Y; ++u) if (met & (0xFFUL << (u * 8))) resNoteFirstUnknown(vx >> 3, vz >> 3, u);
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
            reject = !(chunkY & sweepRange(lo,hi));
          }
          LAB_SWEEP_TRACE_EVENT(pending,4+(int)reject,vx,0,vz,enter,size,end,chunkY);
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
      const uint32_t occ = sweepOccupancy(col, vx & 7, vz & 7) | fogRows;
      LAB_SWEEP_TRACE_EVENT(pending,10,vx,0,vz,enter,1,exit,occ);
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
          const bool reject=!(occ&sweepRange(lowY,highY));
          if(sweep_diagnostics){++sweep_stats.packet_tests;if(reject)++sweep_stats.packet_rejects;}
          for(int word=base>>5;word<=((endPy-1)>>5);++word){
            uint32_t candidates=packet[word];if(!candidates)continue;
            LAB_SWEEP_TRACE_WORD(word,candidates,6,vx,lowY,vz,enter,highY,exit,occ);
            LAB_SWEEP_WORD(word,candidates,10,1);
            if(reject){LAB_SWEEP_TRACE_WORD(word,candidates,7,vx,lowY,vz,enter,highY,exit,occ);LAB_SWEEP_WORD(word,candidates,11,1);continue;}
          if (sweep_diagnostics) sweep_stats.pixel_tests += __builtin_popcount(candidates);
          while (candidates) {
            const int bit = __builtin_ctz(candidates);
            candidates &= candidates-1;
            const int py = word*32+bit, gap = py-prev;
            ya -= stepA*gap; yb -= stepB*gap; prev = py;
            const int32_t slope = sweep_slope[py];
            // Half-open depth slab [enter,exit). Falling rays at an exact
            // entry boundary enter the lower voxel, except at the eye.
            const int a = (int)((ya - (slope < 0 && enter > 0 ? 1 : 0)) >> 36);
            const int b = (int)((yb - (slope > 0 ? 1 : 0)) >> 36);
            LAB_SWEEP_PIXEL(py,0,1);
            const uint32_t hit = occ & (slope < 0 ? sweepRange(b,a) : sweepRange(a,b));
            LAB_SWEEP_TRACE_WORD(word,1U<<bit,8,vx,a,vz,enter,b,exit,hit);
            if (!hit) continue;
            const int vy = slope < 0 ? 31-__builtin_clz(hit) : __builtin_ctz(hit);
            int hitAxis = axis;
            int32_t t = enter, u = sideU, v = (int32_t)(ya >> 16);
            if (vy != a) {
              if (!slope) continue;
              const int32_t boundary = (vy + (slope < 0 ? 1 : 0))*FP_ONE;
              const uint32_t distance = slope < 0 ? oy-boundary : boundary-oy;
              const uint64_t tt = ((uint64_t)distance*sweep_inv_slope[py]) >> 16;
              if (tt >= (uint32_t)exit) continue;
              t = tt < (uint32_t)enter ? enter : (int32_t)tt;
              hitAxis = 1;
              u = ox + (int32_t)(((int64_t)dx*t)>>16);
              v = oz + (int32_t)(((int64_t)dz*t)>>16);
            }
            if ((fogRows >> vy) & 1U) {   // V64b (R1): reached unloaded space with Fog on
              dst[py] = renderSky(slope);
              pending[word] &= ~(1U<<bit);
              --remaining;
              continue;
            }
            const SubChunk *sc = &subchunk_pool[col.slot_idx[vy>>3]];
            const uint8_t block = subchunkGetVoxel(sc,vx&7,vy&7,vz&7);
            LAB_SWEEP_TRACE_WORD(word,1U<<bit,3,vx,vy,vz,t,block,t,0);
            LAB_SWEEP_TRACE_END_WORD(word,1U<<bit,t);
            LAB_SWEEP_PIXEL(py,5,1);LAB_SWEEP_HIT(py,block,hitAxis,slope,t,u,v,dx,dz);
            { RPROF_T0(rp_sh); dst[py] = sweepShade(block,hitAxis,slope,t,u,v,fog); RPROF_ADD(rp_sh, shade_cyc); }
            pending[word] &= ~(1U<<bit);
            --remaining;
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

static void renderVerticalSweep(int32_t ex, int32_t ey, int32_t ez, float cy, float sy,
                                float pitch, float fov, float aspect) {
  static_assert(VIEW_H <= SCREEN_W * STRIP_LINES, "Column must fit strip buffer");
  const int32_t slope_step = (int32_t)(2.0f*fov/VIEW_H*65536.0f + 0.5f);
  const int32_t slope0 = (int32_t)(tanf(pitch)*65536.0f) + (VIEW_H/2)*slope_step;
  const int32_t cloudY0 = (int32_t)(active_world_h + SKY_CLOUD_HEIGHT_PAD) << FP_SHIFT;
  const int32_t cloudY1 = cloudY0 + (SKY_CLOUD_THICKNESS << FP_SHIFT);
  for (int y=0; y<VIEW_H; ++y) {
    const int32_t d = slope0-y*slope_step;
    sweep_slope[y] = d;
    const uint32_t a = d < 0 ? -d : d;
    const uint32_t inv = a > 1 ? (uint32_t)((1ULL<<32)/a) : (a ? 0xffffffffU : 0);
    sweep_inv_slope[y] = inv;
    int32_t dh0 = 0;
    bool looking_up = false;
    if (sky_cloud_mode != CLOUD_OFF && render_style == RS_TEXTURE) {
      if (ey < cloudY0 && d > SKY_CLOUD_MIN_SLOPE) { dh0 = cloudY0 - ey; looking_up = true; }
      else if (ey > cloudY1 && d < -SKY_CLOUD_MIN_SLOPE) { dh0 = ey - cloudY1; }
    }
    if (dh0 > 0) {
      const uint32_t alpha = skyCloudHorizonAlpha((int32_t)a);
      sweep_cloud_t0[y] = (int32_t)(((int64_t)dh0 * (int64_t)inv) >> 24);
      sweep_cloud_alpha[y] = (uint8_t)(alpha | (looking_up ? 0x80U : 0U));
    } else {
      sweep_cloud_t0[y] = 0;
      sweep_cloud_alpha[y] = 0;
    }
  }
  const int step = cfg.interlaced_lcd ? 2 : 1;
  const int start = cfg.interlaced_lcd ? (lcd_interlace_phase & 1) : 0;
  const int32_t rightX = (int32_t)(-sy*2.0f*fov*aspect/SCREEN_W*65536.0f);
  const int32_t rightZ = (int32_t)( cy*2.0f*fov*aspect/SCREEN_W*65536.0f);
  int32_t dx = (int32_t)(cy*65536.0f)+(start-SCREEN_W/2)*rightX;
  int32_t dz = (int32_t)(sy*65536.0f)+(start-SCREEN_W/2)*rightZ;
  for (int x=start; x<SCREEN_W; x+=step,dx+=rightX*step,dz+=rightZ*step) {
    if (!LAB_SWEEP_TRACE_COLUMN_ENABLED(x)) continue;
    LAB_SWEEP_COLUMN(x);
    sweepColumn(ex,ey,ez,dx,dz,slope_step,strip_buf,cfg.max_ray_steps,cfg.fog_enabled);
    if (cfg.show_crosshair) {
      if (x == SCREEN_W/2) {
        for (int y=VIEW_H/2-3; y<=VIEW_H/2+3; ++y) strip_buf[y]=0xFFFF;
      } else if (abs(x-SCREEN_W/2)<=3) strip_buf[VIEW_H/2]=0xFFFF;
    }
    platformBeginPixels();
    platformPixels(x,0,1,VIEW_H,strip_buf);
    platformEndPixels();
    if (((x-start)&7)==0) { RPROF_T0(rp_y); platformYield(); RPROF_ADD(rp_y, yield_cyc); }
  }
}


// V42: one resizable workspace shared by both Plane Sweep specializations.
// Only the main loop owns this buffer; WebSocket callbacks never resize it.
// Experimental layout switch: 0 = original AoS, 1 = contiguous SoA.
// Allocate exactly 32 bytes per lane, in one typed allocation. Each field
// occupies a contiguous array, with no aliasing or alignment assumptions.
template<unsigned W> struct PlaneLaneStorage {
  int32_t tm[W], tn[W], ty[W], dm[W], dn[W], t[W];
  int16_t n[W], y[W];
  int8_t sn[W];
  uint8_t axis[W], steps[W], resume[W];
};
static_assert(sizeof(PlaneLaneStorage<4>)==32*4, "unexpected SoA layout");
static_assert(sizeof(PlaneLaneStorage<8>)==32*8, "unexpected SoA layout");
static_assert(sizeof(PlaneLaneStorage<16>)==32*16, "unexpected SoA layout");
static_assert(sizeof(PlaneLaneStorage<32>)==32*32, "unexpected SoA layout");
struct PlaneLaneView {
  int32_t *tm, *tn, *ty, *dm, *dn, *t;
  int16_t *n, *y;
  int8_t *sn;
  uint8_t *axis, *steps, *resume;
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
  uint8_t axis,steps,resume;
};
static_assert(sizeof(PlaneLane)==32, "unexpected lane layout");
static_assert(MAX_COLS_XZ*CHUNK_W<32767 && MAX_SUB_Y*8<32767, "lane coordinates exceed range");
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
static bool preparePlaneLanes(unsigned w){if(renderer_mode==3){releasePlaneLanesSoA();return preparePlaneLanesAoS(w);}releasePlaneLanesAoS();return preparePlaneLanesSoA(w);}
// Multiword scheduler; one word for <=32 lanes.
template<unsigned N> struct PlaneMask {
 uint32_t w[N]={};
 explicit operator bool() const {for(unsigned j=0;j<N;++j)if(w[j])return true;return false;}
 void set(unsigned i){w[i>>5]|=1u<<(i&31);}
 void clear(unsigned i){w[i>>5]&=~(1u<<(i&31));}
 bool test(unsigned i)const{return w[i>>5]&(1u<<(i&31));}
 int pop(){for(unsigned j=0;j<N;++j)if(w[j]){int i=__builtin_ctz(w[j]);w[j]&=w[j]-1;return j*32+i;}return -1;}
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

  static_assert(MAX_COLS_XZ*CHUNK_W<=255 && MAX_SUB_Y*8<=255, "packed cache coordinates exceed byte range");
  uint32_t cache[8];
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
  for(int py=renderRowStart(start,stride);py<render_row_hi;py+=stride) {
    uint32_t res_hole_lanes[(SCREEN_W+31)/32]={};   // V64a (R0): lanes of this row that met unknown space
    const int ny=VIEW_H/2-py;
    const int32_t dy=fy+ny*uy, bx=fx+ny*ux-SCREEN_W/2*rx,bz=fz+ny*uz-SCREEN_W/2*rz;
    LAB_PLANE_TRACE_ROW(py,ox,oy,oz,bx,dy,bz,rx,rz);
    const int sy=dy<0?-1:1;
    const int ylo=dy<0?render_ylo:0;
    const int yhi=dy>0?render_yhi:((oy>>FP_SHIFT)>=active_world_h?(oy>>FP_SHIFT):active_world_h-1);
    PROF(++prof.rows);
    if((unsigned)((oy>>FP_SHIFT)-ylo)>(unsigned)(yhi-ylo)) {
      PROF(++prof.rejectedRows);
      const int32_t ddy = ((sky_cloud_mode != CLOUD_OFF) && (dy > SKY_CLOUD_MIN_SLOPE || dy < -SKY_CLOUD_MIN_SLOPE)) ? sweepDelta(dy) : 0;
      SkyCloudRow cloudRow = skyCloudMakeRow(ox, oy, oz, bx, dy, bz, rx, rz, ddy);
      if (cloudRow.mode) {
        for(int px=0;px<SCREEN_W;++px) strip_buf[px]=cloudRow.sampleNext();
      } else {
        const uint16_t sky=cloudRow.sky_col;
        for(int px=0;px<SCREEN_W;++px) strip_buf[px]=sky;
      }
    } else {
    const int32_t ddy=sweepDelta(dy), firstY=first(oy,dy,ddy);
    SkyCloudRow cloudRow = skyCloudMakeRow(ox, oy, oz, bx, dy, bz, rx, rz, ddy);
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
        lanes.resume[i]=(uint8_t)((xmajor?ox:oz)>>FP_SHIFT);
        strip_buf[base+i]=cloudRow.sampleNext();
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
            int laneM=m;
            LAB_PLANE_TRACE_EVENT(14,xm?m:lanes.n[i],lanes.y[i],xm?lanes.n[i]:m,lanes.t[i],m,lanes.t[i],g);
            while(lanes.steps[i]<budget && (unsigned)lanes.n[i]<boundN && (unsigned)(lanes.y[i]-ylo)<=(unsigned)(yhi-ylo)) {
              const int x=xm?m:lanes.n[i],z=xm?lanes.n[i]:m,y=lanes.y[i];
              const int lx=x&7,ly=y&7,lz=z&7;
              uint8_t block=0;
              const uint32_t key=(uint32_t(m)<<24)|(uint32_t(lanes.n[i])<<16)|(uint32_t(y)<<8);
              const unsigned index=(unsigned(lanes.n[i])*5U+unsigned(y))&7U;
              const uint32_t entry=cache[index];
              const bool hit=(entry&0xffffff00U)==key;
              PROF(++prof.visits; if(hit) ++prof.cacheHits; else ++prof.cacheMisses);
              if(hit) {LAB_COUNT(8);block=uint8_t(entry);LAB_PLANE_TRACE_EVENT(11,x,y,z,lanes.t[i],block,lanes.t[i],0);}
#if PLANE_CACHE_STATS
              if(sweep_diagnostics) { if(hit) ++hits; else ++misses; }
#endif
              if(!hit) {
                bool empty=(emptySize && (x&~(emptySize-1))==emptyX && (y&~(emptySize-1))==emptyY && (z&~(emptySize-1))==emptyZ);
                PROF(if(empty) ++prof.emptyReuse);
                if(empty){LAB_COUNT(9);LAB_PLANE_TRACE_EVENT(12,x,y,z,lanes.t[i],emptySize,lanes.t[i],0);}
                const SubChunk *sc=nullptr;
                if(!empty) {
                  if(cachedX!=(x>>3)||cachedZ!=(z>>3)) {cachedX=x>>3;cachedZ=z>>3;col=&getRingColumn(cachedX,cachedZ);}
                  if(col->nonempty_mask&(1U<<(y>>3))) sc=&subchunk_pool[col->slot_idx[y>>3]];
                  LAB_COUNT(3);
                  if(sc && col->slot_idx[y>>3]!=resLast) {resLast=col->slot_idx[y>>3]; resTouchSlot(resLast);}
                  const int size=sc?hddaEmptySize(*sc,lx,ly,lz):8;
                  LAB_PLANE_TRACE_EVENT(13,x,y,z,lanes.t[i],size,lanes.t[i],0);
                  PROF(++prof.size[size]);
                  if(size) {emptySize=size;emptyX=x&~(size-1);emptyY=y&~(size-1);emptyZ=z&~(size-1);empty=true;emptyUnknown=!sc && resColumnUnknown(*col,y>>3);}
                  if(sweep_diagnostics) {++sweep_stats.chunk_tests;if(size>1)++sweep_stats.chunk_rejects;}
                }
                // hddaEmptySize()==0 already proves this voxel occupied.
                if(!empty && sc) {
                  LAB_COUNT(5);block=subchunkGetVoxel(sc,lx,ly,lz);
                }
                if(sweep_diagnostics && !empty && !block) ++sweep_stats.fine_cells;
                cache[index]=key|block;
              }
              if(block) {
                PROF(++prof.hits);
                const int32_t dx=bx+(base+i)*rx, dz=bz+(base+i)*rz;
                const int32_t px=ox+(int32_t)(((int64_t)lanes.t[i]*dx)>>16);
                const int32_t pz=oz+(int32_t)(((int64_t)lanes.t[i]*dz)>>16);
                const int32_t yy=oy+(int32_t)(((int64_t)lanes.t[i]*dy)>>16);
                LAB_PLANE_TRACE_EVENT(3,x,y,z,lanes.t[i],block,lanes.t[i],0);
                LAB_NATIVE_HIT(base+i,py,block,lanes.axis[i],dy,lanes.t[i],lanes.axis[i]==0?pz:px,lanes.axis[i]==1?pz:yy,dx,dz);
                strip_buf[base+i]=sweepShade(block,lanes.axis[i],dy,lanes.t[i],lanes.axis[i]==0?pz:px,lanes.axis[i]==1?pz:yy,cfg.fog_enabled);
                pending.clear(i); break;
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
                lanes.resume[i]=(uint8_t)laneM;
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
    platformBeginPixels();
    platformPixels(0,py,SCREEN_W,1,strip_buf);
    platformEndPixels();
    PROF(prof.lcdUs+=platformMicros()-lcdStart);
    if(((py-start)&7)==0) platformYield();
  }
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

  static_assert(MAX_COLS_XZ*CHUNK_W<=255 && MAX_SUB_Y*8<=255, "packed cache coordinates exceed byte range");
  uint32_t cache[8];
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
  for(int py=renderRowStart(start,stride);py<render_row_hi;py+=stride) {
    uint32_t res_hole_lanes[(SCREEN_W+31)/32]={};   // V64a (R0): lanes of this row that met unknown space
    const int ny=VIEW_H/2-py;
    const int32_t dy=fy+ny*uy, bx=fx+ny*ux-SCREEN_W/2*rx,bz=fz+ny*uz-SCREEN_W/2*rz;
    LAB_PLANE_TRACE_ROW(py,ox,oy,oz,bx,dy,bz,rx,rz);
    const int sy=dy<0?-1:1;
    const int ylo=dy<0?render_ylo:0;
    const int yhi=dy>0?render_yhi:((oy>>FP_SHIFT)>=active_world_h?(oy>>FP_SHIFT):active_world_h-1);
    PROF(++prof.rows);
    if((unsigned)((oy>>FP_SHIFT)-ylo)>(unsigned)(yhi-ylo)) {
      PROF(++prof.rejectedRows);
      const int32_t ddy = ((sky_cloud_mode != CLOUD_OFF) && (dy > SKY_CLOUD_MIN_SLOPE || dy < -SKY_CLOUD_MIN_SLOPE)) ? sweepDelta(dy) : 0;
      SkyCloudRow cloudRow = skyCloudMakeRow(ox, oy, oz, bx, dy, bz, rx, rz, ddy);
      if (cloudRow.mode) {
        for(int px=0;px<SCREEN_W;++px) strip_buf[px]=cloudRow.sampleNext();
      } else {
        const uint16_t sky=cloudRow.sky_col;
        for(int px=0;px<SCREEN_W;++px) strip_buf[px]=sky;
      }
    } else {
    const int32_t ddy=sweepDelta(dy), firstY=first(oy,dy,ddy);
    SkyCloudRow cloudRow = skyCloudMakeRow(ox, oy, oz, bx, dy, bz, rx, rz, ddy);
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
        a.resume=(uint8_t)((xmajor?ox:oz)>>FP_SHIFT);
        strip_buf[base+i]=cloudRow.sampleNext();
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
            int laneM=m;
            LAB_PLANE_TRACE_EVENT(14,xm?m:a.n,a.y,xm?a.n:m,a.t,m,a.t,g);
            while(a.steps<budget && (unsigned)a.n<boundN && (unsigned)(a.y-ylo)<=(unsigned)(yhi-ylo)) {
              const int x=xm?m:a.n,z=xm?a.n:m,y=a.y;
              const int lx=x&7,ly=y&7,lz=z&7;
              uint8_t block=0;
              const uint32_t key=(uint32_t(m)<<24)|(uint32_t(a.n)<<16)|(uint32_t(y)<<8);
              const unsigned index=(unsigned(a.n)*5U+unsigned(y))&7U;
              const uint32_t entry=cache[index];
              const bool hit=(entry&0xffffff00U)==key;
              PROF(++prof.visits; if(hit) ++prof.cacheHits; else ++prof.cacheMisses);
              if(hit) {LAB_COUNT(8);block=uint8_t(entry);LAB_PLANE_TRACE_EVENT(11,x,y,z,a.t,block,a.t,0);}
#if PLANE_CACHE_STATS
              if(sweep_diagnostics) { if(hit) ++hits; else ++misses; }
#endif
              if(!hit) {
                bool empty=(emptySize && (x&~(emptySize-1))==emptyX && (y&~(emptySize-1))==emptyY && (z&~(emptySize-1))==emptyZ);
                PROF(if(empty) ++prof.emptyReuse);
                if(empty){LAB_COUNT(9);LAB_PLANE_TRACE_EVENT(12,x,y,z,a.t,emptySize,a.t,0);}
                const SubChunk *sc=nullptr;
                if(!empty) {
                  if(cachedX!=(x>>3)||cachedZ!=(z>>3)) {cachedX=x>>3;cachedZ=z>>3;col=&getRingColumn(cachedX,cachedZ);}
                  if(col->nonempty_mask&(1U<<(y>>3))) sc=&subchunk_pool[col->slot_idx[y>>3]];
                  LAB_COUNT(3);
                  if(sc && col->slot_idx[y>>3]!=resLast) {resLast=col->slot_idx[y>>3]; resTouchSlot(resLast);}
                  const int size=sc?hddaEmptySize(*sc,lx,ly,lz):8;
                  LAB_PLANE_TRACE_EVENT(13,x,y,z,a.t,size,a.t,0);
                  PROF(++prof.size[size]);
                  if(size) {emptySize=size;emptyX=x&~(size-1);emptyY=y&~(size-1);emptyZ=z&~(size-1);empty=true;emptyUnknown=!sc && resColumnUnknown(*col,y>>3);}
                  if(sweep_diagnostics) {++sweep_stats.chunk_tests;if(size>1)++sweep_stats.chunk_rejects;}
                }
                // hddaEmptySize()==0 already proves this voxel occupied.
                if(!empty && sc) {
                  LAB_COUNT(5);block=subchunkGetVoxel(sc,lx,ly,lz);
                }
                if(sweep_diagnostics && !empty && !block) ++sweep_stats.fine_cells;
                cache[index]=key|block;
              }
              if(block) {
                PROF(++prof.hits);
                const int32_t dx=bx+(base+i)*rx, dz=bz+(base+i)*rz;
                const int32_t px=ox+(int32_t)(((int64_t)a.t*dx)>>16);
                const int32_t pz=oz+(int32_t)(((int64_t)a.t*dz)>>16);
                const int32_t yy=oy+(int32_t)(((int64_t)a.t*dy)>>16);
                LAB_PLANE_TRACE_EVENT(3,x,y,z,a.t,block,a.t,0);
                LAB_NATIVE_HIT(base+i,py,block,a.axis,dy,a.t,a.axis==0?pz:px,a.axis==1?pz:yy,dx,dz);
                strip_buf[base+i]=sweepShade(block,a.axis,dy,a.t,a.axis==0?pz:px,a.axis==1?pz:yy,cfg.fog_enabled);
                pending.clear(i); break;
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
                a.resume=(uint8_t)laneM;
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
    platformBeginPixels();
    platformPixels(0,py,SCREEN_W,1,strip_buf);
    platformEndPixels();
    PROF(prof.lcdUs+=platformMicros()-lcdStart);
    if(((py-start)&7)==0) platformYield();
  }
#if PLANE_CACHE_STATS
  if(sweep_diagnostics) platformLog("[Plane cache] hits=%lu misses=%lu\n", (unsigned long)hits, (unsigned long)misses);
#endif
}


static void engineRenderViewport() {
  resFrameBegin();   // V64a (R0)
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

  skyCloudUpdateDrift();

  if (renderer_mode >= 2)
    MinespcloneDiag::setStageQuiet(MinespcloneDiag::STAGE_GAME_RENDER_PLANE_SWEEP);
  else if (vertical_sweep)
    MinespcloneDiag::setStageQuiet(MinespcloneDiag::STAGE_GAME_RENDER_VERTICAL_SWEEP);
  else
    MinespcloneDiag::setStageQuiet(MinespcloneDiag::STAGE_GAME_RENDER_HDDA);

  if (renderer_mode >= 2) {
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
  } else if (cfg.world_h == 16) {
    if (cfg.fog_enabled) {
      renderStripsSpecialized<16, true>(eyeX, eyeY, eyeZ, fwdX, fwdY, fwdZ,
          rightStepX, rightStepZ, upStepX, upStepY, upStepZ, cfg.max_ray_steps,
          cfg.show_crosshair, cfg.interlaced_lcd, lcd_interlace_phase);
    } else {
      renderStripsSpecialized<16, false>(eyeX, eyeY, eyeZ, fwdX, fwdY, fwdZ,
          rightStepX, rightStepZ, upStepX, upStepY, upStepZ, cfg.max_ray_steps,
          cfg.show_crosshair, cfg.interlaced_lcd, lcd_interlace_phase);
    }
  } else if (cfg.world_h == 24) {
    if (cfg.fog_enabled) {
      renderStripsSpecialized<24, true>(eyeX, eyeY, eyeZ, fwdX, fwdY, fwdZ,
          rightStepX, rightStepZ, upStepX, upStepY, upStepZ, cfg.max_ray_steps,
          cfg.show_crosshair, cfg.interlaced_lcd, lcd_interlace_phase);
    } else {
      renderStripsSpecialized<24, false>(eyeX, eyeY, eyeZ, fwdX, fwdY, fwdZ,
          rightStepX, rightStepZ, upStepX, upStepY, upStepZ, cfg.max_ray_steps,
          cfg.show_crosshair, cfg.interlaced_lcd, lcd_interlace_phase);
    }
  } else {
    if (cfg.fog_enabled) {
      renderStripsSpecialized<32, true>(eyeX, eyeY, eyeZ, fwdX, fwdY, fwdZ,
          rightStepX, rightStepZ, upStepX, upStepY, upStepZ, cfg.max_ray_steps,
          cfg.show_crosshair, cfg.interlaced_lcd, lcd_interlace_phase);
    } else {
      renderStripsSpecialized<32, false>(eyeX, eyeY, eyeZ, fwdX, fwdY, fwdZ,
          rightStepX, rightStepZ, upStepX, upStepY, upStepZ, cfg.max_ray_steps,
          cfg.show_crosshair, cfg.interlaced_lcd, lcd_interlace_phase);
    }
  }
  lcd_interlace_phase ^= 1;
  resFrameEnd(worldNowMs());   // V64a (R0)
}
