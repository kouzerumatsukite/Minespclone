#include <cassert>
#include <stdint.h>
#include <stdio.h>
#include "../../firmware/minespclone/save_map.h"

int main() {
  {
    SaveMapLayout m = saveMapLayout(0, 0, 0, 0);
    assert(m.scale == 1 && m.side == 32 && m.used_w == 32 && m.used_h == 32);
  }
  {
    // Three horizontal regions fit at full voxel resolution; the map remains square.
    SaveMapLayout m = saveMapLayout(-2, 4, 0, 4);
    assert(m.scale == 1 && m.side == 96);
    assert(m.used_w == 96 && m.used_h == 32 && m.offset_z == 32);
  }
  {
    // Four horizontal regions advance one aggregation level instead of stretching.
    SaveMapLayout m = saveMapLayout(0, 0, 3, 0);
    assert(m.scale == 2 && m.side == 64);
    assert(m.used_w == 64 && m.used_h == 16 && m.offset_z == 24);
  }
  {
    SaveMapLayout m = saveMapLayout(-50, -50, 49, 49);
    assert(m.side <= SAVE_MAP_MAX);
    assert(m.scale > 32); // more than one region can aggregate into a pixel
  }
  {
    // Very large signed coordinate spans keep scaling without uint16/uint32 overflow.
    SaveMapLayout m = saveMapLayout(INT32_MIN, INT32_MIN, INT32_MAX, INT32_MAX);
    assert(m.side <= SAVE_MAP_MAX && m.scale > 65535U);
  }
  {
    // At coarse scales, multiple neighboring regions collapse into one pixel;
    // status priority must still preserve pending compaction.
    uint8_t pixels[(SAVE_MAP_MAX * SAVE_MAP_MAX) / 4] = {};
    SaveMapLayout m = saveMapLayout(0, 0, 99, 0);
    assert(m.scale > 32 && m.side <= SAVE_MAP_MAX);
    saveMapPaintRegion(pixels, m, 0, 0, SAVE_MAP_GREEN);
    saveMapPaintRegion(pixels, m, 1, 0, SAVE_MAP_RED);
    assert(saveMapGet(pixels, m.offset_x, m.offset_z) == SAVE_MAP_RED);
    saveMapPaintRegion(pixels, m, 0, 0, SAVE_MAP_YELLOW);
    assert(saveMapGet(pixels, m.offset_x, m.offset_z) == SAVE_MAP_YELLOW);
  }
  {
    uint8_t pixels[(SAVE_MAP_MAX * SAVE_MAP_MAX) / 4] = {};
    SaveMapLayout m = saveMapLayout(-1, -1, 1, 1);
    saveMapPaintRegion(pixels, m, 0, 0, SAVE_MAP_GREEN);
    saveMapPaintRegion(pixels, m, 0, 0, SAVE_MAP_RED);
    saveMapPaintRegion(pixels, m, 0, 0, SAVE_MAP_YELLOW);
    saveMapPaintRegion(pixels, m, 0, 0, SAVE_MAP_BLACK);
    const unsigned x = m.offset_x + (32U / m.scale);
    const unsigned y = m.offset_z + (32U / m.scale);
    assert(saveMapGet(pixels, x, y) == SAVE_MAP_YELLOW);
  }
  {
    uint8_t before[(SAVE_MAP_MAX * SAVE_MAP_MAX) / 4] = {};
    uint8_t after[(SAVE_MAP_MAX * SAVE_MAP_MAX) / 4] = {};
    saveMapSet(before, 2, 4, SAVE_MAP_RED);
    saveMapSet(after, 2, 4, SAVE_MAP_GREEN);
    saveMapSet(after, 3, 4, SAVE_MAP_GREEN);
    saveMapSet(after, 5, 4, SAVE_MAP_YELLOW);
    unsigned cursor = 0;
    SaveMapDiffRun run;
    assert(saveMapNextDiffRun(before, after, 8, 4, cursor, run));
    assert(run.x == 2 && run.length == 2 && run.status == SAVE_MAP_GREEN);
    assert(saveMapNextDiffRun(before, after, 8, 4, cursor, run));
    assert(run.x == 5 && run.length == 1 && run.status == SAVE_MAP_YELLOW);
    assert(!saveMapNextDiffRun(before, after, 8, 4, cursor, run));
    // An unchanged row produces no display writes.
    cursor = 0;
    assert(!saveMapNextDiffRun(before, after, 8, 3, cursor, run));
  }
  puts("save_map_test: ok");
  return 0;
}
