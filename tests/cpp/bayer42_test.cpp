// V63dx/V63dy: the 4x2 Bayer dither (OLED output mode "4x2 Bayer") follows the owner's order exactly.
//   HDDA / plane (DITHER_BAYER42, 4 wide x 2 tall):   1 5 7 3 / 7 3 1 5
//   V-Sweep      (DITHER_BAYER24, 2 wide x 4 tall):   1 7 / 5 3 / 7 1 / 3 5
// Ranks are thresholds in eighths: for every grey level the lit cells are exactly those with rank <= some odd R,
// so a tile shows 0, 2, 4, 6 or 8 dots, never decreasing as the grey rises; black 0, white 8.
#include <cstdio>
#include <cstdint>
static inline uint8_t platformReadByte(const uint8_t* p) { return *p; }   // device_platform.h's, host side
#include "../../firmware/minespclone/src/oled/device_oled_screens.h"

static int fails = 0;
#define CHECK(c) do { if (!(c)) { ++fails; std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #c); } } while (0)

static uint16_t gray565(unsigned g) { return (uint16_t)(((g >> 3) << 11) | ((g >> 2) << 5) | (g >> 3)); }

// rank[row][col] of a W x H tile; mode 6 or 7. Tiles are checked at an offset too (x, y wrap).
template <int W, int H>
static void checkTile(const int (&rank)[H][W], uint8_t mode, int ox, int oy) {
  int prevLit = 0;
  for (unsigned g = 0; g < 256; ++g) {
    int lit = 0; bool on[H][W];
    for (int r = 0; r < H; ++r)
      for (int c = 0; c < W; ++c) { on[r][c] = deviceOledScreens::ditherPixelMode(gray565(g), ox + c, oy + r, mode, 0, false); lit += on[r][c]; }
    CHECK(lit % 2 == 0);
    for (int r = 0; r < H; ++r)
      for (int c = 0; c < W; ++c) CHECK(on[r][c] == (rank[r][c] <= lit - 1));   // 2 dots -> the 1s, 4 -> 1s and 3s, ...
    CHECK(lit >= prevLit);
    prevLit = lit;
  }
  int lit0 = 0, lit255 = 0;
  for (int r = 0; r < H; ++r)
    for (int c = 0; c < W; ++c) {
      lit0 += deviceOledScreens::ditherPixelMode(gray565(0), ox + c, oy + r, mode, 0, false);
      lit255 += deviceOledScreens::ditherPixelMode(gray565(255), ox + c, oy + r, mode, 0, false);
    }
  CHECK(lit0 == 0 && lit255 == W * H);
}

int main() {
  static const int H42[2][4] = {{1, 5, 7, 3}, {7, 3, 1, 5}};
  static const int V24[4][2] = {{1, 7}, {5, 3}, {7, 1}, {3, 5}};
  for (int c = 0; c < 4; ++c) for (int r = 0; r < 2; ++r) CHECK((int)deviceOledScreens::bayer42Value(c, r) == H42[r][c]);
  checkTile<4, 2>(H42, 6, 0, 0);
  checkTile<4, 2>(H42, 6, 8, 18);    // repeats every 4 x 2
  checkTile<2, 4>(V24, 7, 0, 0);
  checkTile<2, 4>(V24, 7, 6, 20);    // repeats every 2 x 4
  // 5 tone levels: 0, 2, 4, 6 and 8 dots all appear on the grey ramp; the band sizes are printed for reference.
  int band[9] = {};
  for (unsigned g = 0; g < 256; ++g) {
    int lit = 0;
    for (int r = 0; r < 2; ++r) for (int c = 0; c < 4; ++c) lit += deviceOledScreens::ditherPixelMode(gray565(g), c, r, 6, 0, false);
    ++band[lit];
  }
  for (int k = 0; k <= 8; k += 2) CHECK(band[k] > 0);
  std::printf("bayer42_test: grey inputs per dot count 0/2/4/6/8: %d %d %d %d %d\n", band[0], band[2], band[4], band[6], band[8]);
  // V63fj: grey levels with each output mode's dither. For a grey between two neighbouring levels, a tile shows only
  // those two levels, the share of the upper one never falls as the grey rises, and the number of different shares
  // (thresholds) per step is the mode's: threshold 1 (plain bands), 2x2 Bayer 4, 4x4 Bayer 16, 4x2 / 2x4 4.
  for (unsigned bits = 1; bits <= 4; ++bits) {
    const unsigned top = (1U << bits) - 1U;
    struct M { uint8_t mode; int w, h, steps; } ms[] = {{4, 4, 4, 1}, {3, 2, 2, 4}, {2, 4, 4, 16}, {6, 4, 2, 4}, {7, 2, 4, 4}};
    for (const M& m : ms) {
      int prevLo = 0, prevUp = 0, shares = 0, prevShare = -1; bool ok = true;
      for (unsigned g = 0; g < 256; ++g) {
        unsigned lo = 99, hi = 0; int up = 0;
        for (int r = 0; r < m.h; ++r) for (int c = 0; c < m.w; ++c) {
          const unsigned lv = deviceOledScreens::greyLevelMode(gray565(g), c, r, m.mode, 0, bits);
          if (lv < lo) lo = lv; if (lv > hi) hi = lv;
        }
        if (hi > lo + 1 || hi > top) ok = false;
        for (int r = 0; r < m.h; ++r) for (int c = 0; c < m.w; ++c) up += deviceOledScreens::greyLevelMode(gray565(g), c, r, m.mode, 0, bits) > lo;
        if ((int)lo < prevLo || ((int)lo == prevLo && up < prevUp && hi != lo)) ok = false;
        if (lo == 0 && hi <= 1) { const int share = hi == lo ? (lo ? m.w * m.h : 0) : up; if (share != prevShare && share > 0 && share < m.w * m.h) ++shares; prevShare = share; }
        prevLo = (int)lo; prevUp = hi == lo ? 0 : up;
      }
      CHECK(ok);
      CHECK(deviceOledScreens::greyLevelMode(gray565(0), 1, 1, m.mode, 0, bits) == 0 && deviceOledScreens::greyLevelMode(gray565(255), 1, 1, m.mode, 0, bits) == top);
      if (bits <= 2) CHECK(shares == m.steps - 1);         // partial tiles between level 0 and 1 (deeper: fewer grey inputs per step)
    }
    // threshold: exactly 2^bits plain bands, no pattern
    unsigned seen = 0;
    for (unsigned g = 0; g < 256; ++g) {
      const unsigned lv = deviceOledScreens::greyLevelMode(gray565(g), 0, 0, 4, 0, bits);
      for (int r = 0; r < 4; ++r) for (int c = 0; c < 4; ++c) CHECK(deviceOledScreens::greyLevelMode(gray565(g), c, r, 4, 0, bits) == lv);
      seen |= 1U << lv;
    }
    CHECK(seen == (1U << (top + 1)) - 1U);
  }
  if (fails) { std::printf("bayer42_test: %d failed\n", fails); return 1; }
  std::printf("bayer42_test: ok\n");
  return 0;
}
