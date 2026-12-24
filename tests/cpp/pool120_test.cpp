/* Host-only experiment using the real paired pool. Run in a scratch directory. */
#define MINESPCLONE_TEST_HOOKS 1
#include "../../desktop/native_platform.h"
#include "../../firmware/minespclone/src/core/engine.h"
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
// Independently reconstruct ownership from references and compare every bitmap.
static void audit(const std::vector<pool120::Handle> &handles, const pool120::Handle *extra = nullptr) {
  std::vector<unsigned> used((size_t)active_pool_slots * 2, 0);
  int binary = 0, packed = 0, extended = 0;
  auto mark = [&](unsigned unit, unsigned tag) {
    CHECK(unit < used.size());
    if (unit >= used.size()) return;
    CHECK(!used[unit]); used[unit] = tag;
  };
  auto visit = [&](const pool120::Handle &h) {
    if (h.kind == pool120::Kind::Binary) {
      CHECK(h.half > 0); if (h.half) mark(h.half - 1U, 1);
      ++binary;
    } else if (h.kind == pool120::Kind::Full) {
      CHECK(h.slot < active_pool_slots);
      if (h.slot >= active_pool_slots) return;
      mark(2U * h.slot, 2); mark(2U * h.slot + 1, 2);
      const uint16_t hi = subchunk_pool[h.slot].hi;
      if (hi) { mark(hi - 1U, 1); ++extended; } else ++packed;
    } else { CHECK(!h.half && h.slot == INVALID_SLOT); }
  };
  for (const auto &h : handles) visit(h);
  if (extra) visit(*extra);
  int whole = 0, splitUnits = 0;
  for (int slot = 0; slot < active_pool_slots; ++slot) {
    const unsigned word = (unsigned)slot >> 5; const uint32_t bit = 1U << (slot & 31);
    const bool free = pool_free_words[word] & bit, split = pool_split_words[word] & bit;
    const bool a = pool_half_used_words[0][word] & bit, b = pool_half_used_words[1][word] & bit;
    const unsigned x = used[2 * slot], y = used[2 * slot + 1];
    if (free) { ++whole; CHECK(!split && !a && !b && !x && !y); }
    else if (split) {
      CHECK(a == (x == 1) && b == (y == 1) && (a || b));
      CHECK(x != 2 && y != 2); splitUnits += (int)a + (int)b;
    } else CHECK(!a && !b && x == 2 && y == 2);
  }
  CHECK(whole == poolFreeCount() && splitUnits == pool_halves_used);
  CHECK(binary + 2 * packed + 3 * extended + poolFreeHalves() == 2 * active_pool_slots);
}
static void fill(std::vector<pool120::Handle> &handles, const RawSubChunk &r) {
  handles.resize((size_t)active_pool_slots * 2);
  for (auto &h : handles) { CHECK(pool120::allocate(h, r.voxels)); audit(handles); }
  CHECK(poolFreeCount() == 0 && poolFreeHalves() == 0);
}
static void clear(std::vector<pool120::Handle> &handles) {
  for (auto &h : handles) { pool120::release(h); audit(handles); }
  CHECK(poolFreeCount() == active_pool_slots && poolFreeHalves() == 2 * active_pool_slots);
}
static void airChecks() {
  const RawSubChunk solid = pattern(BLOCK_AIR, BLOCK_STONE);
  RawSubChunk empty = {};
  std::vector<pool120::Handle> h(2);
  CHECK(pool120::allocate(h[0], solid.voxels)); CHECK(pool120::allocate(h[1], solid.voxels));
  CHECK(((h[0].half - 1) >> 1) == ((h[1].half - 1) >> 1)); audit(h);
  CHECK(pool120::replace(h[0], empty.voxels, true)); audit(h);
  CHECK(h[0].kind == pool120::Kind::Air && h[0].dirty && matches(h[1], solid));
  CHECK(poolFreeHalves() == 2 * active_pool_slots - 1 && poolFreeCount() == active_pool_slots - 1);
  CHECK(evict(h[0], 3, 81, true)); audit(h);
  uint8_t saved[256]; CHECK(loadRaw(81, 0, 0, saved)); CHECK(!memcmp(saved, empty.voxels, 256));
  CHECK(pool120::replace(h[1], empty.voxels, true)); audit(h);
  CHECK(h[1].kind == pool120::Kind::Air && h[1].dirty);
  CHECK(poolFreeCount() == active_pool_slots && poolFreeHalves() == 2 * active_pool_slots);
  CHECK(!matches(h[0], solid) && h[0].kind == pool120::Kind::Empty);
  clear(h);
  std::fprintf(stderr, "[P120] all-air: half released, sibling intact, dirty removal saved; pair recovered\n");
}
static void transitionChecks() {
  std::vector<pool120::Handle> h(1);
  RawSubChunk raw = {};
  CHECK(pool120::allocate(h[0], raw.voxels)); audit(h);
  const int sequence[] = {1, 2, 3, 4, 5, 4, 2, 1, 0};
  for (int kinds : sequence) {
    raw = RawSubChunk{};
    if (kinds) for (int i = 0; i < 512; ++i)
      subchunkSetVoxelRaw(&raw, i & 7, i >> 6, (i >> 3) & 7, (uint8_t)(1 + i % kinds));
    CHECK(pool120::replace(h[0], raw.voxels, true)); audit(h);
    CHECK(matches(h[0], raw) && h[0].dirty);
    const auto expected = !kinds ? pool120::Kind::Air : kinds <= 2 ? pool120::Kind::Binary : pool120::Kind::Full;
    CHECK(h[0].kind == expected);
  }
  clear(h);
  std::fprintf(stderr, "[P120] transitions: air, binary, packed, extended and back verified\n");
}
static void reserveChecks() {
  const RawSubChunk binary = pattern(BLOCK_AIR, BLOCK_STONE);
  RawSubChunk packed = binary, extended = binary;
  subchunkSetVoxelRaw(&packed, 0, 0, 0, BLOCK_WOOD);
  extended = packed;
  subchunkSetVoxelRaw(&extended, 1, 0, 0, BLOCK_DIRT);
  subchunkSetVoxelRaw(&extended, 2, 0, 0, BLOCK_GRASS);
  std::vector<pool120::Handle> h; fill(h, binary);
  for (size_t i = 0; i < 8; ++i) pool120::release(h[i]);
  audit(h);
  pool120::Handle next;
  for (const RawSubChunk *r : {&binary, (const RawSubChunk *)&packed, (const RawSubChunk *)&extended}) {
    CHECK(!pool120::allocate(next, r->voxels, 4));
    CHECK(pool120::refusal(r->voxels, 4) == pool120::Refusal::Reserve); audit(h);
  }
  pool120::release(h[8]); // one split half, four whole pairs
  CHECK(pool120::allocate(next, binary.voxels, 4)); audit(h, &next);
  pool120::release(next);
  pool120::release(h[9]); // five whole pairs
  CHECK(pool120::allocate(next, packed.voxels, 4)); audit(h, &next); pool120::release(next);
  CHECK(!pool120::allocate(next, extended.voxels, 4)); audit(h);
  pool120::release(h[10]); // spare half for overflow
  CHECK(pool120::allocate(next, extended.voxels, 4)); audit(h, &next);
  CHECK(poolFreeCount() == 4 && matches(next, extended));
  pool120::release(next); clear(h);
  std::fprintf(stderr, "[P120] reserve: binary, packed and extended boundaries verified\n");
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
  pool120::release(h[1]); audit(h); CHECK(pool120::allocate(h[1], surrogate.voxels)); audit(h);
  const RawSubChunk binaryEdit = pattern(BLOCK_AIR, BLOCK_DIRT);
  CHECK(pool120::replace(h[2], binaryEdit.voxels, true)); audit(h);
  CHECK(matches(h[2], binaryEdit) && matches(h[3], filler) && h[2].dirty);
  CHECK(pool120::replace(h[2], filler.voxels, false)); audit(h);
  CHECK(h[2].dirty && matches(h[2], filler));
  h[1].dirty = true; h[5].dirty = true;
  const uint16_t oldHalf = h[1].half;
  unsigned pendingFaces = exposed ? 1U : 0U; // +X only, as a renderer gate model
  CHECK(!pool120::replace(h[1], restored.voxels, true)); audit(h);
  CHECK(pendingFaces == 1U); // neighbour loaded, restoration still pending
  CHECK(h[1].half == oldHalf && h[1].dirty && matches(h[1], surrogate));
  CHECK(!evict(h[0], 1, 10, true)); audit(h);
  CHECK(evict(h[4], 3, 14, true)); audit(h);
  CHECK(poolFreeHalves() == 1 && poolFreeCount() == 0);
  CHECK(!pool120::replace(h[1], restored.voxels, true)); audit(h);
  CHECK(!evict(h[5], 3, 15, false)); audit(h);
  CHECK(h[5].dirty && matches(h[5], filler));
  CHECK(evict(h[5], 3, 15, true)); audit(h);
  uint8_t saved[256]; CHECK(loadRaw(15, 0, 0, saved)); CHECK(!memcmp(saved, filler.voxels, 256));
  CHECK(poolFreeCount() == 1);
  RawSubChunk five = restored;
  for (int i = 0; i < 5; ++i) subchunkSetVoxelRaw(&five, i, 2, 2, (uint8_t)i);
  CHECK(!pool120::replace(h[1], five.voxels, true)); audit(h); // one pair cannot also supply overflow
  CHECK(h[1].half == oldHalf && matches(h[1], surrogate));
  CHECK(pool120::replace(h[1], restored.voxels, true)); audit(h);
  CHECK(h[1].kind == pool120::Kind::Full && h[1].dirty && matches(h[1], restored));
  if (matches(h[1], restored)) pendingFaces &= ~1U;
  CHECK(pendingFaces == 0);
  CHECK(matches(h[0], filler) && matches(h[2], filler) && matches(h[3], filler));
  std::fprintf(stderr, "[P120] full: promotion refused; one free half refused; two far siblings saved/evicted, promotion succeeded\n");
  clear(h);

  fill(h, filler);
  for (size_t i = 4; i < h.size(); i += 2) { CHECK(evict(h[i], 3, (int)i + 30, true)); audit(h); }
  CHECK(poolFreeHalves() == active_pool_slots - 2 && poolFreeCount() == 0);
  CHECK(!pool120::replace(h[1], restored.voxels, false)); audit(h);
  CHECK(matches(h[1], filler));
  std::fprintf(stderr, "[P120] fragmentation: %d free halves, zero whole pairs, occupied sibling blocks promotion\n", poolFreeHalves());
  pool120::release(h[0]); audit(h); // own sibling is now free, as in a separate test case
  CHECK(poolFreeCount() == 0);
  CHECK(pool120::replace(h[1], restored.voxels, false)); audit(h);
  CHECK(h[1].kind == pool120::Kind::Full && matches(h[1], restored));
  CHECK(matches(h[3], filler));
  std::fprintf(stderr, "[P120] free own sibling: in-place promotion succeeded without a whole free pair\n");
  clear(h);

  fill(h, filler);
  for (size_t i = 0; i < 8; ++i) { pool120::release(h[i]); audit(h); }
  pool120::Handle stream;
  CHECK(!pool120::allocate(stream, filler.voxels, 4)); audit(h);
  CHECK(pool120::allocate(stream, filler.voxels, 0)); audit(h, &stream);
  pool120::release(stream); clear(h);

  fill(h, filler);
  for (size_t i = 0; i < 8; ++i) { pool120::release(h[i]); audit(h); } // four reserved pairs
  CHECK(pool120::replace(h[9], restored.voxels, true)); audit(h);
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
  int rejected = 0, capacity = 0, fragmentation = 0, reserve = 0;
  pool120::peakUnits = 0;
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
      else {
        ++rejected;
        switch (pool120::refusal(raw.voxels, 0)) {
          case pool120::Refusal::Capacity: ++capacity; break;
          case pool120::Refusal::Fragmentation: ++fragmentation; break;
          case pool120::Refusal::Reserve: ++reserve; break;
        }
      }
    }
    if (handles[index].kind != pool120::Kind::Empty) CHECK(matches(handles[index], expected[index]));
    audit(handles);
    if (step % 25 == 0) for (size_t i = 0; i < count; ++i)
      if (handles[i].kind != pool120::Kind::Empty) CHECK(matches(handles[i], expected[i]));
  }
  for (size_t i = 0; i < count; ++i)
    if (handles[i].kind != pool120::Kind::Empty) CHECK(matches(handles[i], expected[i]));
  clear(handles);
  std::fprintf(stderr, "[P120] mixed stress seed=0x120abcd: 1200 operations, %d rejections "
               "(capacity=%d fragmentation=%d reserve=%d), peak=%d units, all owners preserved\n",
               rejected, capacity, fragmentation, reserve, pool120::peakUnits);
}
static std::vector<pool120::Owner> ownersFor(std::vector<pool120::Handle> &h, int movable = -1) {
  std::vector<pool120::Owner> owners;
  for (size_t i = 0; i < h.size(); ++i) owners.push_back({&h[i], (int)i != movable});
  return owners;
}
static bool rejectMove(uint16_t, uint16_t, void *) { return false; }
static bool checkPublication(uint16_t oldHalf, uint16_t newHalf, void *context) {
  CHECK(oldHalf != newHalf);
  CHECK(!memcmp(poolHalfBytes(oldHalf), poolHalfBytes(newHalf), POOL_HALF_BYTES));
  *static_cast<bool *>(context) = true; // stand-in for cache invalidation
  return true;
}
static void relocationChecks() {
  const RawSubChunk binary = pattern(BLOCK_AIR, BLOCK_STONE);
  RawSubChunk packed = binary, extended = binary;
  subchunkSetVoxelRaw(&packed, 0, 0, 0, BLOCK_WOOD);
  extended = packed;
  subchunkSetVoxelRaw(&extended, 1, 0, 0, BLOCK_DIRT);
  subchunkSetVoxelRaw(&extended, 2, 0, 0, BLOCK_GRASS);
  for (const RawSubChunk *request : {&packed, &extended}) {
    std::vector<pool120::Handle> h; fill(h, binary);
    for (size_t i = 0; i < 8; ++i) pool120::release(h[i]);
    for (size_t i = 8; i < h.size(); i += 2) pool120::release(h[i]);
    h[9].dirty = true; audit(h);
    auto owners = ownersFor(h, 9);
    const uint16_t original = h[9].half;
    pool120::Handle result;
    CHECK(!pool120::allocate(result, request->voxels, 4));
    CHECK(pool120::refusal(request->voxels, 4) == pool120::Refusal::Fragmentation);
    CHECK(!pool120::allocateWithRelocation(result, request->voxels, 4, owners.data(), owners.size(), rejectMove));
    CHECK(h[9].half == original && h[9].dirty && matches(h[9], binary)); audit(h);
    auto pinned = ownersFor(h);
    CHECK(!pool120::allocateWithRelocation(result, request->voxels, 4, pinned.data(), pinned.size()));
    const uint64_t before = pool120::relocationMoves;
    bool invalidated = false;
    CHECK(pool120::allocateWithRelocation(result, request->voxels, 4, owners.data(), owners.size(), checkPublication, &invalidated));
    CHECK(invalidated);
    CHECK(pool120::relocationMoves == before + 1 && h[9].half != original && h[9].dirty);
    CHECK(poolFreeCount() == 4 && matches(result, *request) && matches(h[9], binary));
    audit(h, &result);
    pool120::release(result); clear(h);
  }
  // A promotion retries with one move while the old owner remains live.
  for (const RawSubChunk *request : {&packed, &extended}) {
    std::vector<pool120::Handle> h; fill(h, binary);
    for (size_t i = 4; i < h.size(); i += 2) pool120::release(h[i]);
    h[1].dirty = true;
    auto owners = ownersFor(h, 1); // target must still be excluded by the transaction
    owners[5].pinned = false;
    const uint64_t before = pool120::relocationMoves;
    CHECK(!pool120::replace(h[1], request->voxels, false)); audit(h);
    CHECK(!pool120::replaceWithRelocation(h[1], request->voxels, false, owners.data(), owners.size(), rejectMove));
    CHECK(h[1].dirty && matches(h[1], binary)); audit(h);
    CHECK(pool120::replaceWithRelocation(h[1], request->voxels, false, owners.data(), owners.size()));
    CHECK(pool120::relocationMoves == before + 1 && h[1].dirty && matches(h[1], *request));
    audit(h); clear(h);
  }
  // The destination may be the other half of an extended overflow.
  std::vector<pool120::Handle> h(3);
  CHECK(pool120::allocate(h[0], extended.voxels));
  CHECK(pool120::allocate(h[1], binary.voxels));
  CHECK(pool120::allocate(h[2], binary.voxels));
  pool120::release(h[1]); audit(h);
  auto owners = ownersFor(h, 2);
  const uint16_t overflow = subchunk_pool[h[0].slot].hi;
  CHECK(pool120::relocateOne(owners.data(), owners.size()));
  CHECK(((h[2].half - 1) >> 1) == ((overflow - 1) >> 1));
  CHECK(matches(h[0], extended) && matches(h[2], binary)); audit(h); clear(h);
  std::fprintf(stderr, "[P120] relocation: packed and extended retries passed; pinned, rejected publication and overflow sibling checked\n");
}
struct RouteResult {
  int success = 0, capacity = 0, fragmentation = 0, reserve = 0, released = 0, peak = 0;
  uint64_t moves = 0, copies = 0, owners = 0, slots = 0;
  double p95us = 0;
};
static RouteResult route(bool relocate) {
  const RawSubChunk binary = pattern(BLOCK_AIR, BLOCK_STONE);
  RawSubChunk packed = binary, extended = binary;
  subchunkSetVoxelRaw(&packed, 0, 0, 0, BLOCK_WOOD);
  extended = packed; subchunkSetVoxelRaw(&extended, 1, 0, 0, BLOCK_DIRT);
  subchunkSetVoxelRaw(&extended, 2, 0, 0, BLOCK_GRASS);
  std::vector<pool120::Handle> h; fill(h, binary); h.resize(h.size() + 32);
  for (size_t i = 0; i < 8; ++i) pool120::release(h[i]);
  for (size_t i = 8; i < h.size() - 32; i += 2) pool120::release(h[i]);
  auto owners = ownersFor(h);
  for (size_t i = 0; i < owners.size(); ++i) owners[i].pinned = i % 11 == 1;
  pool120::peakUnits = 2 * active_pool_slots - poolFreeHalves();
  const auto m0 = pool120::relocationMoves, c0 = pool120::relocationCopies;
  const auto o0 = pool120::ownerProbes, s0 = pool120::slotProbes;
  RouteResult result; std::vector<double> times;
  uint32_t seed = 0x120abcdU;
  auto random = [&]() -> uint32_t { seed ^= seed << 13; seed ^= seed >> 17; seed ^= seed << 5; return seed; };
  for (int step = 0; step < 500; ++step) {
    const size_t index = random() % h.size(); const unsigned kind = random() % 10;
    if (owners[index].pinned) continue;
    if (h[index].kind != pool120::Kind::Empty) { pool120::release(h[index]); ++result.released; }
    const RawSubChunk &raw = kind < 5 ? binary : kind < 9 ? packed : extended;
    const uint64_t priorMoves = pool120::relocationMoves;
    const auto start = std::chrono::steady_clock::now();
    const bool ok = relocate ? pool120::allocateWithRelocation(h[index], raw.voxels, 4, owners.data(), owners.size())
                             : pool120::allocate(h[index], raw.voxels, 4);
    const auto end = std::chrono::steady_clock::now();
    CHECK(pool120::relocationMoves - priorMoves <= 1);
    times.push_back(std::chrono::duration<double, std::micro>(end - start).count());
    if (ok) { ++result.success; CHECK(matches(h[index], raw)); }
    else {
      switch (pool120::refusal(raw.voxels, 4)) {
        case pool120::Refusal::Capacity: ++result.capacity; break;
        case pool120::Refusal::Fragmentation: ++result.fragmentation; break;
        case pool120::Refusal::Reserve: ++result.reserve; break;
      }
    }
    audit(h);
  }
  std::sort(times.begin(), times.end());
  result.p95us = times[(times.size() * 95 + 99) / 100 - 1];
  result.peak = pool120::peakUnits; result.moves = pool120::relocationMoves - m0;
  result.copies = pool120::relocationCopies - c0; result.owners = pool120::ownerProbes - o0;
  result.slots = pool120::slotProbes - s0;
  std::fprintf(stderr, "[P120] route %s: success=%d refused capacity=%d fragmentation=%d reserve=%d released=%d peak=%d units "
               "moves=%llu copied=%llu B owner probes=%llu slot probes=%llu p95=%.2f us\n",
               relocate ? "one-move" : "baseline", result.success, result.capacity, result.fragmentation, result.reserve,
               result.released, result.peak, (unsigned long long)result.moves, (unsigned long long)(result.copies * 120),
               (unsigned long long)result.owners, (unsigned long long)result.slots, result.p95us);
  clear(h); return result;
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
  codecChecks(); airChecks(); transitionChecks(); reserveChecks(); promotionChecks(); mixedChecks(); stressChecks();
  relocationChecks(); route(false); route(true);
  if (argc > 1 && !std::strcmp(argv[1], "bench")) benchmark();
  std::fprintf(stderr, "[P120] %s (%d failures)\n", failures ? "FAIL" : "PASS", failures);
  return failures ? 1 : 0;
}
