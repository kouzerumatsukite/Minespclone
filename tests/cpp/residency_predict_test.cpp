// V64c (R2): empty prediction against the generator. For every preset, every generator version that preset
// exists in, and several seeds, compares resComputeColumnSummary() with generateSubchunk() over an area of
// columns: a subchunk predicted empty that the generator puts any block in is a failure, whatever the count.
// Also prints how many of the truly empty subchunks the prediction catches, and host timings.
//   g++ -std=gnu++17 -O1 tests/cpp/residency_predict_test.cpp -o residency_predict_test -lm
//   ./residency_predict_test [columns-per-side]   (default 12: 144 columns, 576 subchunks per world)
#include "../../desktop/native_platform.h"
#include "../../firmware/minespclone/src/core/engine.h"
#include <chrono>

static int g_fail = 0;

static long long usNow() {
  return std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now().time_since_epoch()).count();
}
static int genCount(int bx, int bz, int sy) {
  int puts = 0;
  RawSubChunk staged = {};
  generateSubchunk(bx, bz, sy, active_world_h,
    [&](int x, int y, int z, uint8_t b) { if (b) ++puts; subchunkSetVoxelRaw(&staged, x, y & 7, z, b); return true; },
    [&](int x, int y, int z) { return subchunkGetVoxel(&staged, x, y & 7, z); });
  return puts;
}

int main(int argc, char **argv) {
  const int side = argc > 1 ? std::atoi(argv[1]) : 12;
  const uint32_t seeds[] = { 1u, 0x1234ABCDu, 0xDEADBEEFu };
  setDefaultConfig();
  cfg.world_h = 32; active_world_h = 32; active_sub_y = 4;
  unsigned long worlds = 0, subchunks = 0, empty = 0, predicted = 0;
  long long tSummary = 0, tSky = 0, tSurface = 0; unsigned long nSummary = 0, nSky = 0, nSurface = 0;
  for (unsigned preset = 0; preset < PRESET_COUNT; ++preset)
  for (unsigned ver = 0; ver <= CURRENT_GENERATOR; ++ver) {
    if (!validPresetVersion(preset, ver)) continue;
    unsigned long pEmpty = 0, pPred = 0, pBad = 0;
    for (uint32_t seed : seeds) {
      applyWorldPreset((uint8_t)preset); generatorVersion = (uint8_t)ver; worldSeed = seed;
      cfg.world_h = 32; active_world_h = 32;
      ++worlds;
      // An area that straddles 0 and has negative coordinates, offset per seed.
      const int base = -side * 4 + (int)(seed % 97) * 8;
      for (int cz = 0; cz < side; ++cz) for (int cx = 0; cx < side; ++cx) {
        const int bx = base + cx * 8, bz = base + cz * 8;
        long long t0 = usNow();
        const ResColumnSummary s = resComputeColumnSummary(bx, bz);
        tSummary += usNow() - t0; ++nSummary;
        for (int sy = 0; sy < 4; ++sy) {
          t0 = usNow();
          const int n = genCount(bx, bz, sy);
          const long long dt = usNow() - t0;
          const bool pred = sy * 8 > (int)s.top;
          if (pred) { tSky += dt; ++nSky; } else if (sy * 8 <= (int)s.top && sy * 8 + 7 >= (int)s.low) { tSurface += dt; ++nSurface; }
          ++subchunks;
          if (!n) { ++empty; ++pEmpty; }
          if (pred) { ++predicted; ++pPred; }
          if (pred && n) {
            ++pBad; ++g_fail;
            if (g_fail < 20) std::fprintf(stderr, "[RESPRED] FAIL preset %u gen %u seed %08lX column %d,%d sy %d: predicted empty, generator put %d blocks (top %u)\n",
                                         preset, ver, (unsigned long)seed, bx, bz, sy, n, (unsigned)s.top);
          }
        }
      }
    }
    std::fprintf(stderr, "[RESPRED] preset %u (%s) gen %u: empty %lu, predicted %lu (%lu%%), wrong %lu\n", preset,
                 terrainName(preset), ver, pEmpty, pPred, pEmpty ? pPred * 100 / pEmpty : 0UL, pBad);
  }
  std::fprintf(stderr, "[RESPRED] %lu worlds, %lu subchunks: %lu empty, %lu predicted (%lu%% of empty), %d wrong\n",
               worlds, subchunks, empty, predicted, empty ? predicted * 100 / empty : 0UL, g_fail);
  std::fprintf(stderr, "[RESPRED] host time: summary %.1f us/column, predicted sky subchunk generated %.1f us, surface subchunk %.1f us\n",
               nSummary ? (double)tSummary / nSummary : 0.0, nSky ? (double)tSky / nSky : 0.0, nSurface ? (double)tSurface / nSurface : 0.0);
  std::fprintf(stderr, g_fail ? "[RESPRED] FAIL\n" : "[RESPRED] PASS\n");
  return g_fail ? 1 : 0;
}
