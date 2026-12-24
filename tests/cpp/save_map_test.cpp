#include <cassert>
#include <stdint.h>
#include <stdio.h>
#include "../../firmware/minespclone/src/world/save_map.h"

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
    assert(m.scale > 32);
  }
  {
    SaveMapLayout m = saveMapLayout(INT32_MIN, INT32_MIN, INT32_MAX, INT32_MAX);
    assert(m.side <= SAVE_MAP_MAX && m.scale > 65535U);
  }
  {
    // At native resolution, one 8x8 voxel chunk column paints an 8x8 pixel cell.
    uint8_t pixels[SAVE_MAP_BYTES] = {};
    SaveMapLayout m = saveMapLayout(0, 0, 0, 0);
    const SaveMapRect rect = saveMapChunkColumnRect(m, 0, 0);
    assert(rect.visible && rect.x == 0 && rect.y == 0 && rect.w == 8 && rect.h == 8);
    assert(!saveMapChunkColumnRect(m, 4, 0).visible);
    saveMapPaintChunkColumn(pixels, m, 0, 0, SAVE_MAP_GREEN);
    for (unsigned y = 0; y < 8; ++y)
      for (unsigned x = 0; x < 8; ++x)
        assert(saveMapGet(pixels, x, y) == SAVE_MAP_GREEN);
    assert(saveMapGet(pixels, 8, 0) == SAVE_MAP_BLACK);
    assert(saveMapGet(pixels, 0, 8) == SAVE_MAP_BLACK);
    saveMapPaintChunkColumn(pixels, m, 1, 0, SAVE_MAP_RED);
    for (unsigned y = 0; y < 8; ++y)
      for (unsigned x = 8; x < 16; ++x)
        assert(saveMapGet(pixels, x, y) == SAVE_MAP_RED);
  }
  {
    // Negative chunk coordinates map to the correct local column in a negative region.
    uint8_t pixels[SAVE_MAP_BYTES] = {};
    SaveMapLayout m = saveMapLayout(-1, -1, 0, 0);
    saveMapPaintChunkColumn(pixels, m, -1, -1, SAVE_MAP_RED);
    const unsigned x0 = m.offset_x + 3U * 8U;
    const unsigned y0 = m.offset_z + 3U * 8U;
    assert(saveMapGet(pixels, x0, y0) == SAVE_MAP_RED);
    assert(saveMapGet(pixels, m.offset_x, m.offset_z) == SAVE_MAP_BLACK);
  }
  {
    // At coarse scales, unsaved RAM data stays visible over completed cells.
    uint8_t pixels[SAVE_MAP_BYTES] = {};
    SaveMapLayout m = saveMapLayout(0, 0, 99, 0);
    assert(m.scale > 32 && m.side <= SAVE_MAP_MAX);
    saveMapPaintChunkColumn(pixels, m, 0, 0, SAVE_MAP_GREEN);
    saveMapPaintChunkColumn(pixels, m, 4, 0, SAVE_MAP_RED);
    assert(saveMapGet(pixels, m.offset_x, m.offset_z) == SAVE_MAP_RED);
    saveMapPaintChunkColumn(pixels, m, 4, 0, SAVE_MAP_ORANGE);
    assert(saveMapGet(pixels, m.offset_x, m.offset_z) == SAVE_MAP_RED);
    saveMapPaintChunkColumn(pixels, m, 4, 0, SAVE_MAP_YELLOW);
    assert(saveMapGet(pixels, m.offset_x, m.offset_z) == SAVE_MAP_RED);
  }
  {
    // Lifecycle promotion is Green > Yellow > Orange > Black; RAM red
    // overrides all other stages so unsaved edits remain visible in coarse cells.
    uint8_t pixels[SAVE_MAP_BYTES] = {};
    SaveMapLayout m = saveMapLayout(-1, -1, 1, 1);
    const unsigned x = m.offset_x + 32U + 4U;
    const unsigned y = m.offset_z + 32U + 4U;
    saveMapPaintChunkColumn(pixels, m, 0, 0, SAVE_MAP_ORANGE);
    assert(saveMapGet(pixels, x, y) == SAVE_MAP_ORANGE);
    saveMapPaintChunkColumn(pixels, m, 0, 0, SAVE_MAP_YELLOW);
    assert(saveMapGet(pixels, x, y) == SAVE_MAP_YELLOW);
    saveMapPaintChunkColumn(pixels, m, 0, 0, SAVE_MAP_GREEN);
    assert(saveMapGet(pixels, x, y) == SAVE_MAP_GREEN);
    saveMapPaintChunkColumn(pixels, m, 0, 0, SAVE_MAP_RED);
    assert(saveMapGet(pixels, x, y) == SAVE_MAP_RED);
    saveMapPaintChunkColumn(pixels, m, 0, 0, SAVE_MAP_BLACK);
    assert(saveMapGet(pixels, x, y) == SAVE_MAP_RED);
  }
  {
    uint8_t before[SAVE_MAP_BYTES] = {};
    uint8_t after[SAVE_MAP_BYTES] = {};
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
    cursor = 0;
    assert(!saveMapNextDiffRun(before, after, 8, 3, cursor, run));
  }
  {
    // Three-bit packing crosses byte boundaries without corrupting neighbors.
    uint8_t pixels[SAVE_MAP_BYTES] = {};
    saveMapSet(pixels, 2, 0, SAVE_MAP_ORANGE); // bit offset 6, spans bytes 0 and 1
    saveMapSet(pixels, 3, 0, SAVE_MAP_YELLOW); // bit offset 9
    saveMapSet(pixels, 4, 0, SAVE_MAP_GREEN);  // bit offset 12
    assert(saveMapGet(pixels, 2, 0) == SAVE_MAP_ORANGE);
    assert(saveMapGet(pixels, 3, 0) == SAVE_MAP_YELLOW);
    assert(saveMapGet(pixels, 4, 0) == SAVE_MAP_GREEN);
    assert(saveMapGet(pixels, 1, 0) == SAVE_MAP_BLACK);
  }
  puts("save_map_test: ok");
  return 0;
}
