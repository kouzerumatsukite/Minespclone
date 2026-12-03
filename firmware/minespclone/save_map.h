#pragma once
#include <stdint.h>
#include <stddef.h>

// Shutdown map: 3-bit status per pixel keeps five lifecycle states in 3456 bytes.
static constexpr unsigned SAVE_MAP_MAX = 96;
static constexpr uint8_t SAVE_MAP_BLACK = 0;
// Orange -> yellow -> green is the normal lifecycle. Red has the highest
// priority so outstanding RAM data is never hidden by another subchunk that
// shares the same coarsened map pixel.
static constexpr uint8_t SAVE_MAP_ORANGE = 1;
static constexpr uint8_t SAVE_MAP_YELLOW = 2;
static constexpr uint8_t SAVE_MAP_GREEN = 3;
static constexpr uint8_t SAVE_MAP_RED = 4;
static constexpr unsigned SAVE_MAP_BITS = 3;
static constexpr unsigned SAVE_MAP_PIXELS = SAVE_MAP_MAX * SAVE_MAP_MAX;
static constexpr unsigned SAVE_MAP_BYTES = (SAVE_MAP_PIXELS * SAVE_MAP_BITS + 7U) / 8U;

struct SaveMapLayout {
  int32_t min_rx, min_rz, max_rx, max_rz;
  uint32_t scale;
  uint8_t side, used_w, used_h, offset_x, offset_z;
};

static inline uint64_t saveMapCeilDiv(uint64_t a, uint64_t b) {
  return (a + b - 1U) / b;
}

static inline SaveMapLayout saveMapLayout(int32_t min_rx, int32_t min_rz,
                                          int32_t max_rx, int32_t max_rz) {
  const uint64_t regions_w = uint64_t(int64_t(max_rx) - min_rx + 1);
  const uint64_t regions_h = uint64_t(int64_t(max_rz) - min_rz + 1);
  const uint64_t vox_w = regions_w * 32U, vox_h = regions_h * 32U;
  uint64_t scale = 1;
  while (saveMapCeilDiv(vox_w > vox_h ? vox_w : vox_h, scale) > SAVE_MAP_MAX)
    scale <<= 1;
  const unsigned used_w = (unsigned)saveMapCeilDiv(vox_w, scale);
  const unsigned used_h = (unsigned)saveMapCeilDiv(vox_h, scale);
  const unsigned side = used_w > used_h ? used_w : used_h;
  SaveMapLayout out = {min_rx, min_rz, max_rx, max_rz, (uint32_t)scale, (uint8_t)side,
    (uint8_t)used_w, (uint8_t)used_h,
    (uint8_t)((side - used_w) / 2U), (uint8_t)((side - used_h) / 2U)};
  return out;
}

static inline void saveMapClear(uint8_t* packed) {
  for (unsigned i = 0; i < SAVE_MAP_BYTES; ++i) packed[i] = 0;
}

static inline uint8_t saveMapGet(const uint8_t* packed, unsigned x, unsigned y) {
  const unsigned bit = (y * SAVE_MAP_MAX + x) * SAVE_MAP_BITS;
  const unsigned byte = bit >> 3;
  const unsigned shift = bit & 7U;
  uint16_t pair = packed[byte];
  if (shift > 5U) pair |= uint16_t(packed[byte + 1U]) << 8;
  return uint8_t((pair >> shift) & 7U);
}

static inline void saveMapSet(uint8_t* packed, unsigned x, unsigned y, uint8_t status) {
  const unsigned bit = (y * SAVE_MAP_MAX + x) * SAVE_MAP_BITS;
  const unsigned byte = bit >> 3;
  const unsigned shift = bit & 7U;
  uint16_t pair = packed[byte];
  if (shift > 5U) pair |= uint16_t(packed[byte + 1U]) << 8;
  const uint8_t old = uint8_t((pair >> shift) & 7U);
  if (status <= old) return;
  const uint16_t mask = uint16_t(7U << shift);
  pair = uint16_t((pair & ~mask) | (uint16_t(status & 7U) << shift));
  packed[byte] = uint8_t(pair);
  if (shift > 5U) packed[byte + 1U] = uint8_t(pair >> 8);
}


// Return the next horizontal run whose status differs from the previous map.
// cursor is advanced past the returned run; unchanged pixels are skipped.
struct SaveMapDiffRun { unsigned x, length; uint8_t status; };
static inline bool saveMapNextDiffRun(const uint8_t* previous, const uint8_t* current,
                                      unsigned side, unsigned y, unsigned& cursor,
                                      SaveMapDiffRun& run) {
  while (cursor < side && saveMapGet(previous, cursor, y) == saveMapGet(current, cursor, y))
    ++cursor;
  if (cursor >= side) return false;
  run.x = cursor;
  run.status = saveMapGet(current, cursor, y);
  ++cursor;
  while (cursor < side &&
         saveMapGet(previous, cursor, y) != saveMapGet(current, cursor, y) &&
         saveMapGet(current, cursor, y) == run.status)
    ++cursor;
  run.length = cursor - run.x;
  return true;
}

// Geometry for one horizontal 8x8-voxel chunk column. This lets the device
// renderer paint directly without allocating a packed 96x96 status map.
struct SaveMapRect { unsigned x, y, w, h; bool visible; };
static inline SaveMapRect saveMapChunkColumnRect(const SaveMapLayout& m,
                                                 int32_t gx, int32_t gz) {
  const int32_t rx = gx >= 0 ? gx / 4 : -1 - (-(gx + 1)) / 4;
  const int32_t rz = gz >= 0 ? gz / 4 : -1 - (-(gz + 1)) / 4;
  if (rx < m.min_rx || rx > m.max_rx || rz < m.min_rz || rz > m.max_rz)
    return {0, 0, 0, 0, false};
  const int64_t voxel_x = int64_t(gx) * 8 - int64_t(m.min_rx) * 32;
  const int64_t voxel_z = int64_t(gz) * 8 - int64_t(m.min_rz) * 32;
  if (voxel_x < 0 || voxel_z < 0) return {0, 0, 0, 0, false};
  const unsigned x = m.offset_x + (unsigned)(uint64_t(voxel_x) / m.scale);
  const unsigned y = m.offset_z + (unsigned)(uint64_t(voxel_z) / m.scale);
  const unsigned extent = m.scale < 8 ? 8U / m.scale : 1U;
  if (x >= m.side || y >= m.side) return {0, 0, 0, 0, false};
  const unsigned w = x + extent > m.side ? m.side - x : extent;
  const unsigned h = y + extent > m.side ? m.side - y : extent;
  return {x, y, w, h, w != 0 && h != 0};
}

// Paint one horizontal 8x8-voxel chunk column. Vertical subchunk records
// sharing this XZ coordinate are folded together by status priority.
static inline void saveMapPaintChunkColumn(uint8_t* packed, const SaveMapLayout& m,
                                           int32_t gx, int32_t gz, uint8_t status) {
  const SaveMapRect r = saveMapChunkColumnRect(m, gx, gz);
  if (!r.visible) return;
  for (unsigned y = r.y; y < r.y + r.h; ++y)
    for (unsigned x = r.x; x < r.x + r.w; ++x)
      saveMapSet(packed, x, y, status);
}
