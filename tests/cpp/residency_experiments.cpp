// V64g (R6, R7): measure-first experiments. Measures only; nothing here changes the engine.
//  R6 uniform subchunks: for every preset (newest generator version it exists in) and three seeds, generates an
//     area of columns and counts subchunks that are empty, one block kind all through (uniform), or mixed. Also the
//     5x5 window around the spawn point, as the pool slots a shared uniform slab would save there.
//  R7 hierarchy above the subchunk: in the same 5x5 x 4 window per preset, counts 2x2-column x 1 subchunk groups
//     that are completely empty, and casts a model ray march (128 x 96 rays, 8 headings) two ways: subchunk skip
//     only (as HDDA skips an empty subchunk today) and with an extra 16-block skip over empty groups. Prints the
//     empty-space steps of each. A model, not the renderer: HDDA's own summaries inside a subchunk are left out, so
//     voxel steps are high; the empty-space step counts are what R7 would change.
//   g++ -std=gnu++17 -O1 tests/cpp/residency_experiments.cpp -o residency_experiments -lm && ./residency_experiments
#include "../../desktop/native_platform.h"
#include "../../firmware/minespclone/src/core/engine.h"
#include <cmath>

static const int N = 5, NS = 4;          // the default 5x5 window, 4 subchunks high
static uint8_t g_blk[N * 8][NS * 8][N * 8];
static uint8_t g_sub_empty[N][NS][N];

static void genSub(int bx, int bz, int sy, RawSubChunk &staged, int &puts) {
  staged = RawSubChunk{}; puts = 0;
  generateSubchunk(bx, bz, sy, active_world_h,
    [&](int x, int y, int z, uint8_t b) { if (b) ++puts; subchunkSetVoxelRaw(&staged, x, y & 7, z, b); return true; },
    [&](int x, int y, int z) { return subchunkGetVoxel(&staged, x, y & 7, z); });
}
// 0 empty, 1 uniform (one block kind in all 512), 2 mixed; kind = the uniform block
static int classify(const RawSubChunk &sc, uint8_t &kind) {
  kind = subchunkGetVoxel(&sc, 0, 0, 0);
  bool same = true, any = false;
  for (int y = 0; y < 8; ++y) for (int z = 0; z < 8; ++z) for (int x = 0; x < 8; ++x) {
    const uint8_t b = subchunkGetVoxel(&sc, x, y, z);
    if (b) any = true;
    if (b != kind) same = false;
  }
  if (!any) return 0;
  return same ? 1 : 2;
}

static bool groupEmpty(int gx, int sy, int gz) {   // 2x2 columns, partial at the window edge
  for (int dz = 0; dz < 2; ++dz) for (int dx = 0; dx < 2; ++dx) {
    const int cx = gx * 2 + dx, cz = gz * 2 + dz;
    if (cx < N && cz < N && !g_sub_empty[cx][sy][cz]) return false;
  }
  return true;
}
static float exitT(const float o[3], const float d[3], float t, const int lo[3], int size) {
  float best = 1e30f;
  for (int a = 0; a < 3; ++a) {
    if (d[a] > 1e-7f) best = std::fmin(best, ((float)(lo[a] + size) - o[a]) / d[a]);
    else if (d[a] < -1e-7f) best = std::fmin(best, ((float)lo[a] - o[a]) / d[a]);
  }
  return best > t ? best : t;
}
struct Steps { unsigned long long voxel = 0, sub = 0, group = 0; };
static void march(const float o[3], const float d[3], bool hier, Steps &s) {
  float t = 0.0f;
  const int dims[3] = { N * 8, NS * 8, N * 8 };
  for (int guard = 0; guard < 4096; ++guard) {
    float p[3]; int v[3];
    for (int a = 0; a < 3; ++a) { p[a] = o[a] + d[a] * t; v[a] = (int)std::floor(p[a]); }
    if (v[0] < 0 || v[1] < 0 || v[2] < 0 || v[0] >= dims[0] || v[1] >= dims[1] || v[2] >= dims[2]) return;
    const int cx = v[0] >> 3, sy = v[1] >> 3, cz = v[2] >> 3;
    if (hier && groupEmpty(cx >> 1, sy, cz >> 1)) {
      const int lo[3] = { (cx >> 1) * 16, sy * 8, (cz >> 1) * 16 };
      // a group is 16 x 8 x 16: exit through the nearest of its faces
      float best = 1e30f;
      const int hi[3] = { lo[0] + 16, lo[1] + 8, lo[2] + 16 };
      for (int a = 0; a < 3; ++a) {
        if (d[a] > 1e-7f) best = std::fmin(best, ((float)hi[a] - o[a]) / d[a]);
        else if (d[a] < -1e-7f) best = std::fmin(best, ((float)lo[a] - o[a]) / d[a]);
      }
      t = (best > t ? best : t) + 1e-4f; ++s.group; continue;
    }
    if (g_sub_empty[cx][sy][cz]) {
      const int lo[3] = { cx * 8, sy * 8, cz * 8 };
      t = exitT(o, d, t, lo, 8) + 1e-4f; ++s.sub; continue;
    }
    ++s.voxel;
    if (g_blk[v[0]][v[1]][v[2]]) return;   // hit
    t = exitT(o, d, t, v, 1) + 1e-4f;
  }
}

int main() {
  const uint32_t seeds[] = { 1u, 0x1234ABCDu, 0xDEADBEEFu };
  setDefaultConfig();
  std::fprintf(stderr, "[R6] preset: empty / uniform / mixed subchunks over 12x12 columns x 3 seeds; uniform kinds; "
                       "uniform in the 5x5 spawn window (pool slots a shared slab would save)\n");
  unsigned long tE = 0, tU = 0, tM = 0, wU = 0, wM = 0;
  for (unsigned preset = 0; preset < PRESET_COUNT; ++preset) {
    unsigned ver = CURRENT_GENERATOR; while (ver > 0 && !validPresetVersion(preset, ver)) --ver;
    unsigned long e = 0, u = 0, m = 0, winU = 0, winM = 0, kinds[256] = {};
    unsigned long long emptyGroups = 0, groups = 0;
    Steps a, b; unsigned long long rays = 0;
    for (uint32_t seed : seeds) {
      applyWorldPreset((uint8_t)preset); generatorVersion = (uint8_t)ver; worldSeed = seed;
      cfg.world_h = 32; active_world_h = 32; active_sub_y = NS;
      const int base = -48 + (int)(seed % 97) * 8;
      for (int cz = 0; cz < 12; ++cz) for (int cx = 0; cx < 12; ++cx) for (int sy = 0; sy < NS; ++sy) {
        RawSubChunk sc; int puts; genSub(base + cx * 8, base + cz * 8, sy, sc, puts);
        uint8_t k; const int c = classify(sc, k);
        if (c == 0) ++e; else if (c == 1) { ++u; ++kinds[k]; } else ++m;
      }
      // 5x5 window centred on the spawn column (world origin), for R6 and R7
      const int wx0 = -2 * 8, wz0 = -2 * 8;
      for (int cz = 0; cz < N; ++cz) for (int cx = 0; cx < N; ++cx) for (int sy = 0; sy < NS; ++sy) {
        RawSubChunk sc; int puts; genSub(wx0 + cx * 8, wz0 + cz * 8, sy, sc, puts);
        uint8_t k; const int c = classify(sc, k);
        g_sub_empty[cx][sy][cz] = c == 0;
        if (c == 1) ++winU; else if (c == 2) ++winM;
        for (int y = 0; y < 8; ++y) for (int z = 0; z < 8; ++z) for (int x = 0; x < 8; ++x)
          g_blk[cx * 8 + x][sy * 8 + y][cz * 8 + z] = subchunkGetVoxel(&sc, x, y, z);
      }
      for (int sy = 0; sy < NS; ++sy) for (int gz = 0; gz < 3; ++gz) for (int gx = 0; gx < 3; ++gx) { ++groups; if (groupEmpty(gx, sy, gz)) ++emptyGroups; }
      // eye above the ground at the window centre
      int gy = NS * 8 - 2; while (gy > 0 && !g_blk[20][gy][20]) --gy;
      const float o[3] = { 20.5f, (float)gy + 2.6f, 20.5f };
      for (int h = 0; h < 8; ++h) {
        const float yaw = (float)h * 0.7853982f, pitch = -0.12f;
        const float fx = std::cos(pitch) * std::cos(yaw), fz = std::cos(pitch) * std::sin(yaw), fy = std::sin(pitch);
        const float rx = -std::sin(yaw), rz = std::cos(yaw);
        const float ux = -std::sin(pitch) * std::cos(yaw), uz = -std::sin(pitch) * std::sin(yaw), uy = std::cos(pitch);
        const float th = 0.7f, tv = th * (float)VIEW_H / (float)SCREEN_W;   // about 70 degrees across
        for (int py = 0; py < VIEW_H; ++py) for (int px = 0; px < SCREEN_W; ++px) {
          const float sx = ((px + 0.5f) / SCREEN_W * 2.0f - 1.0f) * th, syv = (1.0f - (py + 0.5f) / VIEW_H * 2.0f) * tv;
          float d[3] = { fx + rx * sx + ux * syv, fy + uy * syv, fz + rz * sx + uz * syv };
          const float l = std::sqrt(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]); d[0] /= l; d[1] /= l; d[2] /= l;
          march(o, d, false, a); march(o, d, true, b); ++rays;
        }
      }
    }
    const unsigned long tot = e + u + m;
    std::fprintf(stderr, "[R6] preset %u %-10s gen %u: empty %4.1f%% uniform %4.1f%% mixed %4.1f%% (uniform kinds:",
                 preset, terrainName(preset), ver, 100.0 * e / tot, 100.0 * u / tot, 100.0 * m / tot);
    for (int k = 0; k < 256; ++k) if (kinds[k]) std::fprintf(stderr, " %d=%lu", k, kinds[k]);
    std::fprintf(stderr, ") window: %lu uniform of %lu data subchunks\n", winU / 3, (winU + winM) / 3);
    const unsigned long long ea = a.sub, eb = b.sub + b.group;
    std::fprintf(stderr, "[R7] preset %u %-10s: empty groups %llu of %llu; per ray: voxel %.1f, empty-space steps %.2f -> %.2f (%+.0f%%), all steps %.1f -> %.1f (%+.1f%%)\n",
                 preset, terrainName(preset), emptyGroups, groups, (double)a.voxel / rays, (double)ea / rays, (double)eb / rays,
                 ea ? 100.0 * ((double)eb - (double)ea) / (double)ea : 0.0,
                 (double)(a.voxel + ea) / rays, (double)(b.voxel + eb) / rays,
                 100.0 * ((double)(b.voxel + eb) - (double)(a.voxel + ea)) / (double)(a.voxel + ea));
    tE += e; tU += u; tM += m; wU += winU; wM += winM;
  }
  const unsigned long tot = tE + tU + tM;
  std::fprintf(stderr, "[R6] all presets: empty %.1f%% uniform %.1f%% mixed %.1f%%; 5x5 window: %.1f uniform of %.1f data subchunks on average\n",
               100.0 * tE / tot, 100.0 * tU / tot, 100.0 * tM / tot, (double)wU / (3.0 * PRESET_COUNT), (double)(wU + wM) / (3.0 * PRESET_COUNT));
  return 0;
}
