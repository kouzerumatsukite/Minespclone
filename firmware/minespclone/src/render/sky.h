#pragma once
// Sky colour and clouds (split from renderer.h, Refactor v2 Phase 4).
// Included only by renderer.h, in order; do not include elsewhere.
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
  return g_output.render_style == RS_TEXTURE ? skyColor(slope) : (uint16_t)0;
}

// Sky clouds. A layer CLOUD_GAP blocks above the world top, seen from below by rays that leave the world going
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
static inline void cloudDriftStep(uint32_t dt_us) {
  if (dt_us > 250000u) dt_us = 250000u;                                 // a long pause doesn't jump the sky
  const uint32_t step = (uint32_t)(((uint64_t)dt_us * (uint32_t)CLOUD_DRIFT_Q20_PER_S) / 1000000u);
  cloud_drift_x = (cloud_drift_x + (int32_t)step) & CLOUD_PERIOD_MASK;
}

static inline bool cloudsActive() { return sky_cloud_mode != CLOUD_OFF && g_output.render_style == RS_TEXTURE; }
static inline void cloudFrameSetup() {
  cloud_origin_x = (((stream_offset_x & 127) << FP_SHIFT) - cloud_drift_x) & CLOUD_PERIOD_MASK;
  cloud_origin_z = (stream_offset_z & 127) << FP_SHIFT;
}
// Ray parameter to the cloud layer for a ray going up, in Q8 blocks (same scale as the renderer's t), or 0 when the
// ray doesn't reach the layer before CLOUD_FAR. inv is the renderer's reciprocal of the Y slope with invFrac
// fraction bits: HDDA / plane sweeps 2^36/|dy| (20), V-Sweep 2^32/|slope| (16). Height is kept to 1/16 block,
// which moves a far cloud edge by well under a block. Also sets cloud_thick_t, the parameter across the slab.
static inline __attribute__((always_inline)) void cloudSetThick(uint32_t inv12) { cloud_thick_t = (int32_t)((CLOUD_THICK * inv12) >> 4); }   // Q12 >> 4 = Q8
// In flash: runs once per screen row, not per pixel, so IRAM is kept for the pixel loops.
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
// In flash: Fancy is an option and its cell walk is the largest cloud function, so it stays out of IRAM.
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
