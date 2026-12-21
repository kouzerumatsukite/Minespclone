/* Host-only experiment using the real paired pool. Run in a scratch directory. */
#define MINESPCLONE_TEST_HOOKS 1
#include "../../desktop/native_platform.h"
#include "../../firmware/minespclone/engine.h"
#include "pool120_prototype.h"
#include <filesystem>
#include <vector>
#include <cstdio>
#include <chrono>
#include <cstring>

static int failures = 0;
#define CHECK(c) do { if (!(c)) { ++failures; std::fprintf(stderr, "[P120] FAIL line %d: %s\n", __LINE__, #c); } } while (0)

static RawSubChunk pattern(int a, int b) {
  RawSubChunk r = {};
  for (int i = 0; i < 512; ++i)
    subchunkSetVoxelRaw(&r, i & 7, i >> 6, (i >> 3) & 7, (uint8_t)(((i * 37 + i / 7) % 11) < 5 ? a : b));
  return r;
}
static bool matches(const pool120::Handle &h, const RawSubChunk &r) {
  uint8_t raw[256]; pool120::read(h, raw); return !memcmp(raw, r.voxels, 256);
}
static void codecChecks() {
  for (int a = 0; a < BLOCK_COUNT; ++a) for (int b = 0; b < BLOCK_COUNT; ++b) {
    const RawSubChunk r = pattern(a, b);
    pool120::Binary bin; CHECK(pool120::encode(bin, r.voxels));
    uint8_t raw[256]; pool120::decode(bin, raw); CHECK(!memcmp(raw, r.voxels, 256));
    SubChunk full = {}; subchunkRebuildPyramidRaw(&full, r.voxels);
    CHECK(!memcmp(bin.y4, full.y4, sizeof bin.y4));
    CHECK(!memcmp(bin.y2, full.y2, sizeof bin.y2));
    CHECK(bin.l3 == full.l3 && bin.ySummary == full.y_summary);
    for (int z = 0; z < 8; ++z) for (int x = 0; x < 8; ++x)
      CHECK(pool120::verticalMask(bin, x, z) == full.vertical_mask[z * 8 + x]);
  }
  RawSubChunk three = pattern(BLOCK_AIR, BLOCK_STONE);
  subchunkSetVoxelRaw(&three, 0, 0, 0, BLOCK_WOOD);
  pool120::Binary b; CHECK(!pool120::encode(b, three.voxels));
  pool120::Handle air; RawSubChunk empty = {};
  const int free = poolFreeCount();
  CHECK(pool120::allocate(air, empty.voxels)); CHECK(air.kind == pool120::Kind::Air);
  CHECK(poolFreeCount() == free); pool120::release(air);
}
static bool saveRaw(int gx, int sy, int gz, const uint8_t raw[256]) {
  char path[64]; regionstore::path(path, sizeof path, cfg.world_slot, gx, gz);
  return regionstore::append(path, regionstore::key(gx, sy, gz), raw);
}
static bool loadRaw(int gx, int sy, int gz, uint8_t raw[256]) {
  char path[64]; regionstore::path(path, sizeof path, cfg.world_slot, gx, gz);
  return regionstore::scan(path, regionstore::key(gx, sy, gz), raw) == 1;
}
// A protected neighbour cannot be evicted. Failed persistence retains the owner.
static bool evict(pool120::Handle &h, int distance, int gx, bool saveOK) {
  if (distance <= 1) return false;
  if (h.dirty) {
    uint8_t raw[256]; pool120::read(h, raw);
    if (!saveOK || !saveRaw(gx, 0, 0, raw)) return false;
  }
  pool120::release(h); return true;
}
static void fill(std::vector<pool120::Handle> &handles, const RawSubChunk &r) {
  handles.resize((size_t)active_pool_slots * 2);
  for (auto &h : handles) CHECK(pool120::allocate(h, r.voxels));
  CHECK(poolFreeCount() == 0 && poolFreeHalves() == 0);
}
static void clear(std::vector<pool120::Handle> &handles) {
  for (auto &h : handles) pool120::release(h);
  CHECK(poolFreeCount() == active_pool_slots && poolFreeHalves() == 2 * active_pool_slots);
}
static void promotionChecks() {
  // The saved source contains hidden wood. A saved adjacent tunnel exposes it.
  RawSubChunk source = {}, neighbour = {};
  for (int i = 0; i < 512; ++i) {
    subchunkSetVoxelRaw(&source, i & 7, i >> 6, (i >> 3) & 7, BLOCK_STONE);
    subchunkSetVoxelRaw(&neighbour, i & 7, i >> 6, (i >> 3) & 7, BLOCK_STONE);
  }
  subchunkSetVoxelRaw(&source, 0, 0, 0, BLOCK_AIR);
  subchunkSetVoxelRaw(&source, 7, 3, 3, BLOCK_WOOD);
  subchunkSetVoxelRaw(&neighbour, 0, 3, 3, BLOCK_AIR);
  CHECK(saveRaw(0, 0, 0, source.voxels)); CHECK(saveRaw(1, 0, 0, neighbour.voxels));
  RawSubChunk restored = {}, tunnel = {};
  CHECK(loadRaw(0, 0, 0, restored.voxels)); CHECK(loadRaw(1, 0, 0, tunnel.voxels));
  CHECK(subchunkGetVoxel(&tunnel, 0, 3, 3) == BLOCK_AIR);
  CHECK(subchunkGetVoxel(&restored, 7, 3, 3) == BLOCK_WOOD);
  const bool exposed = subchunkGetVoxel(&tunnel, 0, 3, 3) == BLOCK_AIR &&
                       subchunkGetVoxel(&restored, 7, 3, 3) == BLOCK_WOOD;
  CHECK(exposed);
  RawSubChunk surrogate = restored;
  subchunkSetVoxelRaw(&surrogate, 7, 3, 3, BLOCK_STONE);
  const RawSubChunk filler = pattern(BLOCK_AIR, BLOCK_STONE);
  std::vector<pool120::Handle> h; fill(h, filler);
  pool120::release(h[1]); CHECK(pool120::allocate(h[1], surrogate.voxels));
  const RawSubChunk binaryEdit = pattern(BLOCK_AIR, BLOCK_DIRT);
  CHECK(pool120::replace(h[2], binaryEdit.voxels, true));
  CHECK(matches(h[2], binaryEdit) && matches(h[3], filler) && h[2].dirty);
  CHECK(pool120::replace(h[2], filler.voxels, false));
  CHECK(h[2].dirty && matches(h[2], filler));
  h[1].dirty = true; h[5].dirty = true;
  const uint16_t oldHalf = h[1].half;
  unsigned pendingFaces = exposed ? 1U : 0U; // +X only, as a renderer gate model
  CHECK(!pool120::replace(h[1], restored.voxels, true));
  CHECK(pendingFaces == 1U); // neighbour loaded, restoration still pending
  CHECK(h[1].half == oldHalf && h[1].dirty && matches(h[1], surrogate));
  CHECK(!evict(h[0], 1, 10, true));
  CHECK(evict(h[4], 3, 14, true));
  CHECK(poolFreeHalves() == 1 && poolFreeCount() == 0);
  CHECK(!pool120::replace(h[1], restored.voxels, true));
  CHECK(!evict(h[5], 3, 15, false));
  CHECK(h[5].dirty && matches(h[5], filler));
  CHECK(evict(h[5], 3, 15, true));
  uint8_t saved[256]; CHECK(loadRaw(15, 0, 0, saved)); CHECK(!memcmp(saved, filler.voxels, 256));
  CHECK(poolFreeCount() == 1);
  RawSubChunk five = restored;
  for (int i = 0; i < 5; ++i) subchunkSetVoxelRaw(&five, i, 2, 2, (uint8_t)i);
  CHECK(!pool120::replace(h[1], five.voxels, true)); // one pair cannot also supply overflow
  CHECK(h[1].half == oldHalf && matches(h[1], surrogate));
  CHECK(pool120::replace(h[1], restored.voxels, true));
  CHECK(h[1].kind == pool120::Kind::Full && h[1].dirty && matches(h[1], restored));
  if (matches(h[1], restored)) pendingFaces &= ~1U;
  CHECK(pendingFaces == 0);
  CHECK(matches(h[0], filler) && matches(h[2], filler) && matches(h[3], filler));
  std::fprintf(stderr, "[P120] full: promotion refused; one free half refused; two far siblings saved/evicted, promotion succeeded\n");
  clear(h);

  fill(h, filler);
  for (size_t i = 4; i < h.size(); i += 2) CHECK(evict(h[i], 3, (int)i + 30, true));
  CHECK(poolFreeHalves() == active_pool_slots - 2 && poolFreeCount() == 0);
  CHECK(!pool120::replace(h[1], restored.voxels, false));
  CHECK(matches(h[1], filler));
  std::fprintf(stderr, "[P120] fragmentation: %d free halves, zero whole pairs, occupied sibling blocks promotion\n", poolFreeHalves());
  pool120::release(h[0]); // own sibling is now free, as in a separate test case
  CHECK(poolFreeCount() == 0);
  CHECK(pool120::replace(h[1], restored.voxels, false));
  CHECK(h[1].kind == pool120::Kind::Full && matches(h[1], restored));
  CHECK(matches(h[3], filler));
  std::fprintf(stderr, "[P120] free own sibling: in-place promotion succeeded without a whole free pair\n");
  clear(h);

  fill(h, filler);
  for (size_t i = 0; i < 8; ++i) pool120::release(h[i]);
  pool120::Handle stream;
  CHECK(!pool120::allocate(stream, filler.voxels, 4));
  CHECK(pool120::allocate(stream, filler.voxels, 0));
  pool120::release(stream); clear(h);

  fill(h, filler);
  for (size_t i = 0; i < 8; ++i) pool120::release(h[i]); // four reserved pairs
  CHECK(pool120::replace(h[9], restored.voxels, true));
  CHECK(poolFreeCount() == 3 && matches(h[8], filler) && matches(h[9], restored));
  std::fprintf(stderr, "[P120] edit reserve: promotion succeeded without evicting residents\n");
  clear(h);
}
static void mixedChecks() {
  RawSubChunk extended = {};
  for (int i = 0; i < 512; ++i)
    subchunkSetVoxelRaw(&extended, i & 7, i >> 6, (i >> 3) & 7, (uint8_t)(i % 5));
  const RawSubChunk binary = pattern(BLOCK_AIR, BLOCK_WOOD);
  pool120::Handle full, sibling;
  CHECK(pool120::allocate(full, extended.voxels));
  CHECK(full.kind == pool120::Kind::Full && subchunk_pool[full.slot].hi != 0);
  const uint16_t overflow = subchunk_pool[full.slot].hi;
  CHECK(pool120::allocate(sibling, binary.voxels));
  CHECK(sibling.half != overflow && ((sibling.half - 1) >> 1) == ((overflow - 1) >> 1));
  CHECK(matches(full, extended) && matches(sibling, binary));
  pool120::release(full);
  CHECK(matches(sibling, binary));
  pool120::release(sibling);
  CHECK(poolFreeCount() == active_pool_slots);
  std::fprintf(stderr, "[P120] extended overflow shared with binary; sibling survived release\n");
}
static void stressChecks() {
  uint32_t seed = 0x120abcdU;
  auto next = [&]() -> uint32_t { seed ^= seed << 13; seed ^= seed >> 17; seed ^= seed << 5; return seed; };
  const size_t count = (size_t)active_pool_slots * 2;
  std::vector<pool120::Handle> handles(count);
  std::vector<RawSubChunk> expected(count);
  int rejected = 0;
  for (int step = 0; step < 1200; ++step) {
    const size_t index = next() % count;
    auto &h = handles[index];
    if ((next() % 5) == 0) { pool120::release(h); expected[index] = RawSubChunk{}; }
    else {
      RawSubChunk raw = {};
      const unsigned kinds = 1 + next() % 7, salt = next() % 16;
      for (int i = 0; i < 512; ++i)
        subchunkSetVoxelRaw(&raw, i & 7, i >> 6, (i >> 3) & 7, (uint8_t)((salt + (unsigned)i % kinds) % 16));
      const bool ok = h.kind == pool120::Kind::Empty ? pool120::allocate(h, raw.voxels) : pool120::replace(h, raw.voxels, true);
      if (ok) expected[index] = raw;
      else ++rejected;
    }
    if (step % 25 == 0) for (size_t i = 0; i < count; ++i)
      if (handles[i].kind != pool120::Kind::Empty) CHECK(matches(handles[i], expected[i]));
  }
  for (size_t i = 0; i < count; ++i)
    if (handles[i].kind != pool120::Kind::Empty) CHECK(matches(handles[i], expected[i]));
  clear(handles);
  std::fprintf(stderr, "[P120] mixed stress: 1200 operations, %d allocation rejections, all owners preserved\n", rejected);
}
static void benchmark() {
  const RawSubChunk binary = pattern(BLOCK_AIR, BLOCK_STONE);
  RawSubChunk three = binary; subchunkSetVoxelRaw(&three, 0, 0, 0, BLOCK_WOOD);
  constexpr int iterations = 5000;
  const auto start = std::chrono::steady_clock::now();
  for (int i = 0; i < iterations; ++i) {
    pool120::Handle h;
    CHECK(pool120::allocate(h, binary.voxels));
    CHECK(pool120::replace(h, three.voxels, true));
    CHECK(pool120::replace(h, binary.voxels, false));
    pool120::release(h);
  }
  const double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count();
  std::fprintf(stderr, "[P120] host codec+allocation cycle: %d iterations, %.2f ms (%.2f us/cycle)\n",
               iterations, ms, ms * 1000 / iterations);
}
int main(int argc, char **argv) {
  std::filesystem::remove_all("saves"); std::filesystem::create_directories("saves");
  setDefaultConfig(); cfg.max_pool_slots = 40; cfg.play_mode = 1;
  initTexturesAndPalette(); fs_ready = true;
  if (!initNewWorld()) return 1;
  world_chunks_frozen = true;
  for (int z = 0; z < active_cols_xz; ++z) for (int x = 0; x < active_cols_xz; ++x)
    for (int y = 0; y < active_sub_y; ++y) CHECK(unloadSubChunk(x, y, z));
  CHECK(poolFreeCount() == active_pool_slots);
  std::fprintf(stderr, "[P120] pool %d pairs, %u B per half, handle %u B (host)\n", active_pool_slots,
               POOL_HALF_BYTES, (unsigned)sizeof(pool120::Handle));
  codecChecks(); promotionChecks(); mixedChecks(); stressChecks();
  if (argc > 1 && !std::strcmp(argv[1], "bench")) benchmark();
  std::fprintf(stderr, "[P120] %s (%d failures)\n", failures ? "FAIL" : "PASS", failures);
  return failures ? 1 : 0;
}
