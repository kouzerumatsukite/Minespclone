#pragma once
// Strip buffer, RGB565 palette and texture/palette init (split from renderer.h, Refactor v2 Phase 4).
// Included only by renderer.h, in order; do not include elsewhere.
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

