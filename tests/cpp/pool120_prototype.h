#pragma once
// Host experiment using the engine's existing paired pool. Include after engine.h.
// Handles are owned by the caller. Copying a live handle does not transfer ownership.
namespace pool120 {
struct alignas(4) Binary {
  uint8_t bits[64], y4[4], y2[16], l3, ySummary, pal[2], padding[32];
};
static_assert(sizeof(Binary) == POOL_HALF_BYTES, "binary record occupies one half");

static bool encode(Binary &b, const uint8_t raw[256]) {
  Binary candidate = {};
  bool seen[16] = {};
  unsigned count = 0;
  for (int i = 0; i < 512; ++i) {
    const uint8_t id = rawVoxelAt(raw, i);
    if (!seen[id]) {
      if (count == 2) return false;
      seen[id] = true; candidate.pal[count++] = id;
    }
  }
  if (count == 1) candidate.pal[1] = candidate.pal[0];
  for (int i = 0; i < 512; ++i) {
    const int x = i & 7, z = (i >> 3) & 7, y = i >> 6;
    const uint8_t id = rawVoxelAt(raw, i);
    if (id == candidate.pal[1] && candidate.pal[0] != candidate.pal[1])
      candidate.bits[z * 8 + x] |= (uint8_t)(1U << y);
    if (id) {
      candidate.y4[(z >> 2) * 2 + (x >> 2)] |= (uint8_t)(1U << y);
      candidate.y2[(z >> 1) * 4 + (x >> 1)] |= (uint8_t)(1U << y);
      candidate.l3 = 1; candidate.ySummary |= (uint8_t)(1U << y);
    }
  }
  b = candidate; return true;
}
static uint8_t voxel(const Binary &b, int x, int y, int z) {
  return b.pal[(b.bits[z * 8 + x] >> y) & 1U];
}
static uint8_t verticalMask(const Binary &b, int x, int z) {
  if (b.pal[0] && b.pal[1]) return 255;
  const uint8_t bits = b.bits[z * 8 + x];
  return b.pal[0] ? (uint8_t)~bits : bits;
}
static void decode(const Binary &b, uint8_t raw[256]) {
  memset(raw, 0, 256);
  for (int i = 0; i < 512; ++i)
    raw[i >> 1] |= (uint8_t)(voxel(b, i & 7, i >> 6, (i >> 3) & 7) << ((i & 1) * 4));
}
enum class Kind : uint8_t { Empty, Air, Binary, Full };
struct Handle {
  Kind kind = Kind::Empty;
  uint16_t half = 0;
  PoolSlot slot = INVALID_SLOT;
  bool dirty = false;
};
static void writeBinary(uint16_t half, const Binary &b) {
  memcpy(const_cast<uint8_t *>(poolHalfBytes(half)), &b, sizeof b);
}
static Binary readBinary(uint16_t half) {
  Binary b; memcpy(&b, poolHalfBytes(half), sizeof b); return b;
}
// Keep whole pairs free for edits during ordinary streaming.
static bool allocate(Handle &out, const uint8_t raw[256], int reservePairs = 0) {
  if (out.kind != Kind::Empty) return false;
  Binary b;
  if (encode(b, raw)) {
    if (!b.pal[0] && !b.pal[1]) { out.kind = Kind::Air; return true; }
    if (!poolHalfFree() && poolFreeCount() <= reservePairs) return false;
    const uint16_t half = poolHalfTake();
    if (!half) return false;
    writeBinary(half, b); out.kind = Kind::Binary; out.half = half;
    return true;
  }
  const PoolSlot slot = poolTakeFor(raw, reservePairs);
  if (slot == INVALID_SLOT) return false;
  out.kind = Kind::Full; out.slot = slot; return true;
}
static void read(const Handle &h, uint8_t raw[256]) {
  if (h.kind == Kind::Binary) { const Binary b = readBinary(h.half); decode(b, raw); }
  else if (h.kind == Kind::Full) subchunkUnpack(&subchunk_pool[h.slot], raw);
  else memset(raw, 0, 256);
}
static void release(Handle &h) {
  if (h.kind == Kind::Binary) poolHalfRelease(h.half);
  else if (h.kind == Kind::Full) poolReleaseSub(h.slot);
  h = Handle{};
}
// A binary owner can grow in its own pair when the sibling half is free.
// Stage and verify the packed record before changing any allocator bits.
static bool growInPlace(Handle &h, const uint8_t raw[256], bool dirty) {
  if (h.kind != Kind::Binary) return false;
  uint8_t pal[4] = {};
  const int kinds = rawKinds(raw, pal);
  if (kinds <= 2 || kinds > 4) return false;
  const unsigned unit = h.half - 1U, slot = unit >> 1, half = unit & 1U;
  const unsigned word = slot >> 5; const uint32_t bit = 1U << (slot & 31);
  if (!(pool_split_words[word] & bit) || (pool_half_used_words[1 - half][word] & bit)) return false;
  SubChunk staged = {};
  memcpy(staged.pal, pal, sizeof pal);
  for (int i = 0; i < 512; ++i) {
    const uint8_t id = rawVoxelAt(raw, i);
    unsigned k = 0; while (pal[k] != id) ++k;
    staged.plane[i >> 2] |= (uint8_t)(k << ((i & 3) << 1));
  }
  subchunkRebuildPyramidRaw(&staged, raw);
  uint8_t check[256]; subchunkUnpack(&staged, check);
  if (memcmp(check, raw, 256)) return false;
  // The physical slot remains allocated throughout the ownership transition.
  pool_half_used_words[half][word] &= ~bit;
  pool_split_words[word] &= ~bit; --pool_halves_used;
  subchunk_pool[slot] = staged;
#if defined(ENGINE_BROWSER_LIMITS)
  planeSlotRevision[slot] = ++planeNextSlotRevision;
#endif
  h.kind = Kind::Full; h.slot = (PoolSlot)slot; h.half = 0; h.dirty = dirty;
  return true;
}
// Allocate and verify before changing ownership. The authoritative reconstruction
// is supplied by the caller, including saved edits. On failure h remains live.
static bool replace(Handle &h, const uint8_t raw[256], bool dirty) {
  dirty = dirty || h.dirty; // only a successful save may clear an existing dirty flag
  if (h.kind == Kind::Binary) {
    Binary staged;
    if (encode(staged, raw)) {
      writeBinary(h.half, staged); h.dirty = dirty; return true;
    }
  }
  if (growInPlace(h, raw, dirty)) return true;
  Handle next;
  if (!allocate(next, raw)) return false;
  uint8_t check[256]; read(next, check);
  if (memcmp(check, raw, 256)) { release(next); return false; }
  next.dirty = dirty;
  release(h); h = next; return true;
}
}
