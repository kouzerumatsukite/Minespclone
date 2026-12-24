// V64at: packed pool slots. Every voxel reads back as stored for 1..16 block kinds (packed up to 4, a slot and a
// half above), half slots are shared two to a slot and given back, edits move a subchunk between the two forms,
// and a full pool refuses a 5th kind instead of losing an edit. Also counts how many generated subchunks pack.
//   g++ -std=gnu++17 -O1 tests/cpp/packed_subchunk_test.cpp -o packed_subchunk_test -lm && ./packed_subchunk_test
#define MINESPCLONE_TEST_HOOKS 1
#include "../../desktop/native_platform.h"
#include "../../firmware/minespclone/src/core/engine.h"
#include <filesystem>

static int g_fail = 0;
#define CHECK(c) do { if (!(c)) { ++g_fail; std::fprintf(stderr, "[PACK] FAIL line %d: %s\n", __LINE__, #c); } } while (0)

static uint32_t rng = 12345;
static uint32_t rnd() { rng ^= rng << 13; rng ^= rng >> 17; rng ^= rng << 5; return rng; }

static void fillKinds(RawSubChunk &r, int kinds) {
  memset(&r, 0, sizeof r);
  uint8_t ids[16]; for (int i = 0; i < 16; ++i) ids[i] = (uint8_t)i;
  for (int i = 15; i > 0; --i) { const int j = (int)(rnd() % (unsigned)(i + 1)); const uint8_t t = ids[i]; ids[i] = ids[j]; ids[j] = t; }
  for (int i = 0; i < 512; ++i) subchunkSetVoxelRaw(&r, i & 7, i >> 6, (i >> 3) & 7, ids[i < kinds ? i : rnd() % (unsigned)kinds]);
}
static bool sameAsRaw(const SubChunk *sc, const RawSubChunk &r) {
  for (int i = 0; i < 512; ++i)
    if (subchunkGetVoxel(sc, i & 7, i >> 6, (i >> 3) & 7) != subchunkGetVoxel(&r, i & 7, i >> 6, (i >> 3) & 7)) return false;
  uint8_t back[256]; subchunkUnpack(sc, back);
  return memcmp(back, r.voxels, 256) == 0 && subchunkMatchesRaw(sc, r.voxels);
}

static void roundTrips() {
  const int free0 = poolFreeCount();
  PoolSlot slots[16];
  for (int k = 1; k <= 16; ++k) {
    RawSubChunk r; fillKinds(r, k);
    slots[k - 1] = poolTakeFor(r.voxels, 0);
    CHECK(slots[k - 1] != INVALID_SLOT);
    const SubChunk *sc = &subchunk_pool[slots[k - 1]];
    CHECK((sc->hi != 0) == (k > 4));
    CHECK(sameAsRaw(sc, r));
    // the pyramid matches the raw voxels
    bool pyramid = true;
    for (int i = 0; i < 512; ++i) {
      const bool solid = subchunkGetVoxel(&r, i & 7, i >> 6, (i >> 3) & 7) != 0;
      if (solid != (((sc->vertical_mask[((i >> 3) & 7) * 8 + (i & 7)] >> (i >> 6)) & 1U) != 0)) pyramid = false;
    }
    CHECK(pyramid);
  }
  // 12 full subchunks: 12 slots + 6 split slots for their halves
  std::fprintf(stderr, "[PACK] 1..16 kinds round-trip; 16 subchunks use %d slots, halves %u\n", free0 - poolFreeCount(), (unsigned)pool_halves_used);
  CHECK(free0 - poolFreeCount() == 16 + 6);
  CHECK(pool_halves_used == 12);
  for (int k = 0; k < 16; ++k) poolReleaseSub(slots[k]);
  CHECK(poolFreeCount() == free0);
  CHECK(pool_halves_used == 0);
}

static void editsChangeForm() {
  const int free0 = poolFreeCount();
  RawSubChunk r; memset(&r, 0, sizeof r);
  for (int i = 0; i < 64; ++i) subchunkSetVoxelRaw(&r, i & 7, 0, (i >> 3) & 7, BLOCK_STONE);
  const PoolSlot s = poolTakeFor(r.voxels, 0);
  CHECK(s != INVALID_SLOT);
  SubChunk *sc = &subchunk_pool[s];
  CHECK(sc->hi == 0);
  // add kinds one by one through the same path worldSetVoxel uses
  const uint8_t add[] = { BLOCK_DIRT, BLOCK_GRASS, BLOCK_SAND, BLOCK_WATER };
  for (int k = 0; k < 4; ++k) {
    RawSubChunk e; subchunkUnpack(sc, e.voxels); subchunkSetVoxelRaw(&e, k, 3, 3, add[k]);
    CHECK(subchunkStore(sc, e.voxels));
    CHECK(sameAsRaw(sc, e));
    CHECK((sc->hi != 0) == (k >= 2));   // air, stone + 3 more = 5 kinds at k = 2
  }
  CHECK(poolFreeCount() == free0 - 2);
  // take them out again: back to packed, the half goes back
  for (int k = 0; k < 4; ++k) {
    RawSubChunk e; subchunkUnpack(sc, e.voxels); subchunkSetVoxelRaw(&e, k, 3, 3, BLOCK_AIR);
    CHECK(subchunkStore(sc, e.voxels));
    CHECK(sameAsRaw(sc, e));
  }
  CHECK(sc->hi == 0);
  CHECK(poolFreeCount() == free0 - 1);
  poolReleaseSub(s);
  CHECK(poolFreeCount() == free0);
}

static void fullPoolRefusesAFifthKind() {
  const int free0 = poolFreeCount();
  std::vector<PoolSlot> held;
  RawSubChunk r; fillKinds(r, 3);
  for (;;) { const PoolSlot s = poolTakeFor(r.voxels, 0); if (s == INVALID_SLOT) break; held.push_back(s); }
  CHECK(poolFreeCount() == 0);
  SubChunk *sc = &subchunk_pool[held[0]];
  RawSubChunk before; subchunkUnpack(sc, before.voxels);
  RawSubChunk e = before;
  for (int k = 0; k < 16; ++k) subchunkSetVoxelRaw(&e, k & 7, 7, k >> 3, (uint8_t)k);
  CHECK(!subchunkStore(sc, e.voxels));     // no half slot anywhere
  CHECK(sameAsRaw(sc, before));            // and the slot kept its blocks
  RawSubChunk five; fillKinds(five, 5);
  poolReleaseSub(held.back()); held.pop_back();
  CHECK(poolTakeFor(five.voxels, 0) == INVALID_SLOT);   // needs a slot and a half, only one slot free
  for (PoolSlot s : held) poolReleaseSub(s);
  CHECK(poolFreeCount() == free0);
}

static void generatedShare() {
  unsigned data = 0, packed = 0;
  for (unsigned preset = 0; preset < PRESET_COUNT; ++preset) {
    unsigned ver = CURRENT_GENERATOR; while (ver > 0 && !validPresetVersion(preset, ver)) --ver;
    applyWorldPreset((uint8_t)preset); generatorVersion = (uint8_t)ver; worldSeed = 1;
    for (int cz = 0; cz < 6; ++cz) for (int cx = 0; cx < 6; ++cx) for (int sy = 0; sy < 4; ++sy) {
      RawSubChunk st = {};
      generateSubchunk(cx * 8, cz * 8, sy, 32,
        [&](int x, int y, int z, uint8_t b) { subchunkSetVoxelRaw(&st, x, y & 7, z, b); return true; },
        [&](int x, int y, int z) { return subchunkGetVoxel(&st, x, y & 7, z); });
      subchunkRebuildPyramid(&st);
      if (!st.l3) continue;
      ++data; uint8_t pal[4]; if (rawKinds(st.voxels, pal) <= 4) ++packed;
      const PoolSlot s = poolTakeFor(st.voxels, 0);
      CHECK(s != INVALID_SLOT);
      if (s != INVALID_SLOT) { CHECK(sameAsRaw(&subchunk_pool[s], st)); poolReleaseSub(s); }
    }
  }
  std::fprintf(stderr, "[PACK] generated: %u of %u data subchunks packed (%u %%); RAM per subchunk %u B average vs 344 B\n",
               packed, data, data ? packed * 100 / data : 0,
               data ? (unsigned)((packed * sizeof(SubChunk) + (data - packed) * (sizeof(SubChunk) + POOL_HALF_BYTES)) / data) : 0);
  CHECK(data > 0 && packed * 2 > data);
}

int main() {
  std::filesystem::remove_all("saves"); std::filesystem::create_directories("saves");
  setDefaultConfig(); cfg.max_pool_slots = 40; cfg.play_mode = 1;
  initTexturesAndPalette(); fs_ready = true;
  if (!initNewWorld()) { std::fprintf(stderr, "[PACK] new world failed\n"); return 1; }
  world_chunks_frozen = true;
  // drop everything the spawn preload loaded, so the tests own the pool
  for (int cz = 0; cz < active_cols_xz; ++cz) for (int cx = 0; cx < active_cols_xz; ++cx)
    for (int sy = 0; sy < active_sub_y; ++sy) unloadSubChunk(cx, sy, cz);
  CHECK(poolFreeCount() == active_pool_slots);
  std::fprintf(stderr, "[PACK] slot %u B, half slot %u B, pool %d slots\n", (unsigned)sizeof(SubChunk), POOL_HALF_BYTES, active_pool_slots);
  roundTrips();
  editsChangeForm();
  fullPoolRefusesAFifthKind();
  generatedShare();
  std::fprintf(stderr, "[PACK] %s (%d failed checks)\n", g_fail ? "FAIL" : "PASS", g_fail);
  return g_fail ? 1 : 0;
}
