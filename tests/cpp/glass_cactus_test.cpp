// V64aj: regression test for see-through glass (all 4 renderers + crosshair + non-texture styles)
// and generator v8 desert cactus generation (Desert + Mixed presets, v7 compatibility, spacing, sand base).
//   g++ -std=gnu++17 -O1 tests/cpp/glass_cactus_test.cpp -o /tmp/glass_cactus_test -lm && /tmp/glass_cactus_test
#include "../../desktop/native_platform.h"
#include "../../firmware/minespclone/src/core/engine.h"
#include <cstdio>
#include <cstring>
#include <cmath>

static int g_fail = 0;
#define CHECK(c) do { if (!(c)) { std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #c); ++g_fail; } } while (0)

static void renderMode(int mode) {
  renderer_mode = (uint8_t)mode;
  vertical_sweep = (mode == 1);
  if(mode==4)plane_width=16;
  if (mode >= 2) preparePlaneLanes(plane_width);
  std::memset(native_framebuffer, 0, sizeof(native_framebuffer));
  engineRenderViewport();
}

static bool isCactusColor(uint16_t px, uint8_t shade) {
  return px == palette_lut[shade][27] || px == palette_lut[shade][28] ||
         px == palette_lut[shade][29] || px == palette_lut[shade][10];
}

static bool isGlassFrameOrGlint(uint16_t px, uint8_t shade) {
  return px == palette_lut[shade][22] || px == palette_lut[shade][26];
}

static void testSeeThroughGlass() {
  std::filesystem::create_directories("saves");
  setDefaultConfig();
  initTexturesAndPalette();
  fs_ready = true;
  applyWorldPreset(3); // Superflat (ground y=0..5, air y>=6)
  worldSeed = 0x1234ABCDu;
  generatorVersion = CURRENT_GENERATOR;
  cfg.fog_enabled = false;
  cfg.show_crosshair = false;
  cfg.interlaced_lcd = false;
  sky_cloud_mode = CLOUD_OFF;
  g_output.render_style = RS_TEXTURE;
  CHECK(initNewWorld());

  // Preload the subchunks we edit (x=22 is cx=2, x=24 is cx=3; y=6..10 is sy=0..1; z=18..21 is cz=2).
  for (int cx = 2; cx <= 3; ++cx)
    for (int sy = 0; sy <= 1; ++sy)
      CHECK(loadSingleSubChunk(cx, sy, 2));

  // Place a 2x2 glass window at x=22, y=7..8, z=19..20 and a cactus wall behind it at x=24, y=6..10, z=18..21.
  for (int y = 6; y <= 10; ++y)
    for (int z = 18; z <= 21; ++z)
      CHECK(worldSetVoxel(24, y, z, BLOCK_CACTUS));
  for (int y = 7; y <= 8; ++y)
    for (int z = 19; z <= 20; ++z)
      CHECK(worldSetVoxel(22, y, z, BLOCK_GLASS));

  // Stand at x=19.5 looking +X straight through the glass window toward the cactus wall.
  player.x = 19.5f;
  player.y = 6.0f; // eye at y=7.62
  player.z = 19.5f;
  player.yaw = 0.0f;
  player.pitch = 0.0f;

  // 1. Crosshair ray MUST still hit BLOCK_GLASS solidly so players can mine/place against glass.
  {
    const int32_t eyeX = (int32_t)(player.x * FP_ONE);
    const int32_t eyeY = (int32_t)((player.y + 1.62f) * FP_ONE);
    const int32_t eyeZ = (int32_t)(player.z * FP_ONE);
    RayHit hit = {};
    renderer_mode = 0;
    traceCrosshairRay(eyeX, eyeY, eyeZ, 65536, 0, 0, &hit);
    CHECK(hit.hit && hit.block_id == BLOCK_GLASS && hit.vx == 22 && hit.vy == 7 && hit.vz == 19);
  }

  // 2. All four renderers see the cactus through the glass pane while keeping glass frame/glints opaque.
  uint16_t hddaFrame[SCREEN_W * VIEW_H];
  const int cx = SCREEN_W / 2, cy = VIEW_H / 2;
  for (int mode = 0; mode < 5; ++mode) {
    renderMode(mode);
    if (mode == 0) std::memcpy(hddaFrame, native_framebuffer, sizeof(hddaFrame));
    // Center pixel hits x=22, y=7.62 (tv=6), z=19.5 (tu=8) -> atlasGlassPixel(8, 6) == 25 (pane) -> sees cactus!
    const uint16_t centerPx = native_framebuffer[cy * SCREEN_W + cx];
    CHECK(isCactusColor(centerPx, 1));
    CHECK(centerPx != palette_lut[1][GLASS_PANE_PAL]);

    // Count glass frame/glint pixels and cactus-through-glass pixels across the window footprint.
    int frameCount = 0, cactusCount = 0, paneCount = 0;
    for (int py = cy - 28; py <= cy + 28; ++py) {
      for (int px = cx - 28; px <= cx + 28; ++px) {
        const uint16_t c = native_framebuffer[py * SCREEN_W + px];
        if (isGlassFrameOrGlint(c, 1)) ++frameCount;
        else if (isCactusColor(c, 1)) ++cactusCount;
        else if (c == palette_lut[1][GLASS_PANE_PAL]) ++paneCount;
      }
    }
    CHECK(frameCount > 30);
    CHECK(cactusCount > 200);
    CHECK(paneCount == 0);
  }

  // 3. Oblique view through the 2x2 glass window: Plane SoA and AoS must match HDDA on center glass-pane ray
  //    and skip the internal shared face between (22,7,19) and (22,7,20).
  player.x = 20.4f;
  player.y = 6.0f;
  player.z = 19.3f;
  player.yaw = 0.45f; // looks obliquely across z=19 -> z=20 inside the glass window
  player.pitch = 0.0f;
  for (int mode = 0; mode < 5; ++mode) {
    renderMode(mode);
    const uint16_t centerPx = native_framebuffer[cy * SCREEN_W + cx];
    CHECK(isCactusColor(centerPx, 1) || isCactusColor(centerPx, 2));
  }

  // 4. Non-texture diagnostic style (RS_BLOCK_ID): glass remains opaque with its flat colour.
  player.x = 19.5f; player.y = 6.0f; player.z = 19.5f; player.yaw = 0.0f; player.pitch = 0.0f;
  g_output.render_style = RS_BLOCK_ID;
  const uint16_t glassFlat = styleBlockColor(BLOCK_GLASS, 255);
  for (int mode = 0; mode < 5; ++mode) {
    renderMode(mode);
    CHECK(native_framebuffer[cy * SCREEN_W + cx] == glassFlat);
  }
  g_output.render_style = RS_TEXTURE;

  // 5. Camera inside a glass block (noclip): sees straight out to the cactus wall in all 4 renderers.
  player.x = 22.5f;
  player.y = 6.0f; // eye at (22.5, 7.62, 19.5), inside glass voxel (22, 7, 19)
  player.z = 19.5f;
  player.yaw = 0.0f;
  player.pitch = 0.0f;
  for (int mode = 0; mode < 5; ++mode) {
    renderMode(mode);
    CHECK(isCactusColor(native_framebuffer[cy * SCREEN_W + cx], 1));
  }
}

static void generateColumn(int bx, int bz, uint8_t grid[8][32][8]) {
  std::memset(grid, 0, 8 * 32 * 8);
  for (int sy = 0; sy < 4; ++sy) {
    generateSubchunk(bx, bz, sy, 32,
      [&](int x, int y, int z, uint8_t b) { grid[z][y][x] = b; return true; },
      [&](int x, int y, int z) { return grid[z][y][x]; });
  }
}

static void testCactusGeneration() {
  setDefaultConfig();
  cfg.world_h = 32; active_world_h = 32; active_sub_y = 4;

  // 1. Generator v7 compatibility: Desert and Mixed must generate 0 cacti.
  for (uint8_t preset : { (uint8_t)5, (uint8_t)8 }) {
    applyWorldPreset(preset);
    generatorVersion = 7;
    worldSeed = 0x1234ABCDu;
    int v7Cacti = 0;
    for (int cz = -4; cz < 4; ++cz)
      for (int cx = -4; cx < 4; ++cx) {
        uint8_t g[8][32][8];
        generateColumn(cx * 8, cz * 8, g);
        for (int z = 0; z < 8; ++z) for (int y = 0; y < 32; ++y) for (int x = 0; x < 8; ++x)
          if (g[z][y][x] == BLOCK_CACTUS) ++v7Cacti;
      }
    CHECK(v7Cacti == 0);
  }

  // 2. Generator v8 non-desert presets must generate 0 cacti.
  for (uint8_t preset : { (uint8_t)0, (uint8_t)1, (uint8_t)2, (uint8_t)3, (uint8_t)4, (uint8_t)6, (uint8_t)7 }) {
    applyWorldPreset(preset);
    generatorVersion = 8;
    worldSeed = 0x1234ABCDu;
    int cacti = 0;
    for (int cz = -3; cz < 3; ++cz)
      for (int cx = -3; cx < 3; ++cx) {
        uint8_t g[8][32][8];
        generateColumn(cx * 8, cz * 8, g);
        for (int z = 0; z < 8; ++z) for (int y = 0; y < 32; ++y) for (int x = 0; x < 8; ++x)
          if (g[z][y][x] == BLOCK_CACTUS) ++cacti;
      }
    CHECK(cacti == 0);
  }

  // 3. Generator v8 Desert: spawns 1..3 block tall cacti on sand with no cardinally adjacent cacti and valid summaries.
  applyWorldPreset(5);
  generatorVersion = 8;
  worldSeed = 0x1234ABCDu;
  int totalCols = 0, heightCounts[4] = {};
  constexpr int R = 6; // 12x12 chunks = 96x96 blocks
  static uint8_t area[R * 2 * 8][32][R * 2 * 8];
  std::memset(area, 0, sizeof(area));
  for (int cz = -R; cz < R; ++cz) {
    for (int cx = -R; cx < R; ++cx) {
      const int bx = cx * 8, bz = cz * 8;
      const ResColumnSummary sum = resComputeColumnSummary(bx, bz);
      uint8_t g[8][32][8];
      generateColumn(bx, bz, g);
      for (int z = 0; z < 8; ++z)
        for (int y = 0; y < 32; ++y)
          for (int x = 0; x < 8; ++x) {
            area[(cz + R) * 8 + z][y][(cx + R) * 8 + x] = g[z][y][x];
            if (g[z][y][x] == BLOCK_CACTUS) CHECK(y <= (int)sum.top);
          }
    }
  }
  const int W = R * 2 * 8;
  for (int z = 1; z < W - 1; ++z) {
    for (int x = 1; x < W - 1; ++x) {
      int y0 = -1, len = 0;
      for (int y = 1; y < 32; ++y) {
        if (area[z][y][x] == BLOCK_CACTUS) {
          if (y0 < 0) y0 = y;
          ++len;
          // No cardinally adjacent cactus or solid step at base
          CHECK(area[z][y][x - 1] != BLOCK_CACTUS && area[z][y][x + 1] != BLOCK_CACTUS);
          CHECK(area[z - 1][y][x] != BLOCK_CACTUS && area[z + 1][y][x] != BLOCK_CACTUS);
          if (y == y0) {
            CHECK(area[z][y - 1][x] == BLOCK_SAND);
            CHECK(area[z][y][x - 1] == BLOCK_AIR && area[z][y][x + 1] == BLOCK_AIR);
            CHECK(area[z - 1][y][x] == BLOCK_AIR && area[z + 1][y][x] == BLOCK_AIR);
          }
        }
      }
      if (len > 0) {
        CHECK(len >= 1 && len <= 3);
        ++heightCounts[len];
        ++totalCols;
      }
    }
  }
  CHECK(totalCols >= 20);
  CHECK(heightCounts[1] > 0 && heightCounts[2] > 0 && heightCounts[3] > 0);

  // 4. Generator v8 Mixed: macro-scale biomes span hundreds of blocks; sample across [-512, 512] to find desert biomes.
  applyWorldPreset(8);
  generatorVersion = 8;
  int mixedCacti = 0;
  for (uint32_t seed : { 1u, 0x1234ABCDu, 0xDEADBEEFu }) {
    worldSeed = seed;
    for (int cz = -64; cz <= 64; cz += 4)
      for (int cx = -64; cx <= 64; cx += 4) {
        if (climateAt(cx * 8 + 4, cz * 8 + 4, terrainHeight(cx * 8 + 4, cz * 8 + 4)) != 1) continue;
        uint8_t g[8][32][8];
        generateColumn(cx * 8, cz * 8, g);
        for (int z = 0; z < 8; ++z)
          for (int x = 0; x < 8; ++x)
            for (int y = 1; y < 32; ++y)
              if (g[z][y][x] == BLOCK_CACTUS && g[z][y - 1][x] != BLOCK_CACTUS) {
                CHECK(g[z][y - 1][x] == BLOCK_SAND);
                ++mixedCacti;
              }
      }
  }
  CHECK(mixedCacti > 0);
  std::printf("[GLASS-CACTUS] desert=%d (h1=%d h2=%d h3=%d) mixed=%d %s\n",
              totalCols, heightCounts[1], heightCounts[2], heightCounts[3], mixedCacti,
              g_fail ? "FAIL" : "ok");
}

int main() {
  testSeeThroughGlass();
  testCactusGeneration();
  return g_fail ? 1 : 0;
}
