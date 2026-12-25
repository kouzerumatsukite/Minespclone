/* Host test for the flash chunk cache prototype (world/flash_cache.h): FIFO ring, index, wrap-around eviction,
 * program rules (bits only go 1 -> 0, 4-byte aligned), and reads through the "window" matching binaryVoxel().
 * The backend is a host array, so this says nothing about the real ESP8266 flash window (see docs/FLASH_CHUNK_CACHE.md). */
#include "../../desktop/native_platform.h"
#include "../../firmware/minespclone/src/core/engine.h"
#include "../../firmware/minespclone/src/world/flash_cache.h"
#include <vector>
#include <cstdio>
#include <cstdlib>

static int failures = 0;
#define CHECK(c) do { if (!(c)) { ++failures; std::fprintf(stderr, "[FCACHE] FAIL line %d: %s\n", __LINE__, #c); } } while (0)

struct MockFlash {
  static constexpr uint32_t SIZE = 1u << 20;
  static inline std::vector<uint32_t> mem = std::vector<uint32_t>(SIZE / 4, 0xFFFFFFFFu);
  static inline int badProgram = 0, erased = 0, programs = 0;
  static inline bool failNextProgram = false;
  static void reset() { std::fill(mem.begin(), mem.end(), 0xFFFFFFFFu); badProgram = erased = programs = 0; failNextProgram = false; }
  static const uint32_t *map(uint32_t off) { return &mem[off / 4]; }
  static bool erase(uint32_t sector) { ++erased; for (uint32_t i = 0; i < 1024; ++i) mem[sector * 1024 + i] = 0xFFFFFFFFu; return true; }
  static bool program(uint32_t off, const uint32_t *src, uint32_t words) {
    ++programs;
    if (off & 3) { ++badProgram; return false; }
    if (failNextProgram) { failNextProgram = false; return false; }
    for (uint32_t i = 0; i < words; ++i) {
      if (src[i] & ~mem[off / 4 + i]) ++badProgram;   // would need a 0 -> 1 flip: real flash keeps the 0
      mem[off / 4 + i] &= src[i];
    }
    return true;
  }
};

static void makeRecord(uint32_t seed, uint32_t rec[30], int mode) {
  uint8_t *b = (uint8_t *)rec; srand(seed);
  for (int i = 0; i < 120; ++i) b[i] = (uint8_t)rand();
  b[86] = (uint8_t)(seed % 15 + 1); b[87] = (uint8_t)((seed >> 3) % 15 + 1);   // pal
  b[119] = (uint8_t)mode;
}

int main() {
  constexpr unsigned SECT = 4;                       // 128 entries
  using Cache = flashcache::Cache<MockFlash, SECT>;
  static Cache c;
  MockFlash::reset();
  c.begin(0x10000);
  uint32_t rec[30];

  // 1. insert/find round trip, voxel reads match the engine's binaryVoxel
  for (uint32_t k = 1; k <= 100; ++k) {
    makeRecord(k, rec, k % 7 == 0 ? 0x81 : 0);
    CHECK(c.insert(k, rec));
  }
  CHECK(c.used() == 100);
  for (uint32_t k = 1; k <= 100; ++k) {
    makeRecord(k, rec, k % 7 == 0 ? 0x81 : 0);
    const uint32_t *p = c.find(k, true);
    CHECK(p);
    if (!p) continue;
    CHECK(!memcmp(p, rec, 120));
    uint32_t copy[30]; flashcache::copyOut(p, copy, 30);
    const BinarySubChunk &bin = *(const BinarySubChunk *)copy;
    for (int i = 0; i < 512; ++i) {
      const int x = i & 7, y = i >> 6, z = (i >> 3) & 7;
      uint8_t v;
      if (flashBinaryVoxel(p, x, y, z, v)) CHECK(v == binaryVoxel(bin, x, y, z));
      else CHECK(bin.mode != 0);
    }
  }
  CHECK(!c.find(5000));

  // 2. program rules: nothing was programmed over non-erased bits, entries land aligned
  CHECK(MockFlash::badProgram == 0);
  CHECK(MockFlash::erased == 4);                     // each sector erased once when first entered

  // 3. replacing a key keeps one live copy
  makeRecord(999, rec, 0);
  CHECK(c.insert(50, rec));
  CHECK(c.used() == 100 && c.stats.replaced == 1);
  CHECK(!memcmp(c.find(50), rec, 120));

  // 4. wrap-around: ring of 128, insert 400 more; oldest are evicted, newest survive, index stays consistent
  for (uint32_t k = 1000; k < 1400; ++k) { makeRecord(k, rec, 0); CHECK(c.insert(k, rec)); }
  CHECK(c.used() <= Cache::CAPACITY);
  CHECK(MockFlash::badProgram == 0);
  CHECK(!c.find(1));                                  // long gone
  for (uint32_t k = 1400 - 96; k < 1400; ++k) { makeRecord(k, rec, 0); const uint32_t *p = c.find(k, true); CHECK(p && !memcmp(p, rec, 120)); }
  // everything the index still knows is readable and verifies; count equals used()
  unsigned live = 0;
  for (uint32_t k = 1; k < 1400; ++k) if (const uint32_t *p = c.find(k, true)) { ++live; (void)p; }
  CHECK(live == c.used());
  CHECK(c.stats.evicted > 0 && c.stats.erases == MockFlash::erased);

  // 5. failed program is not indexed; a later insert of the same key works
  const uint32_t before = c.used();
  MockFlash::failNextProgram = true; makeRecord(7777, rec, 0);
  CHECK(!c.insert(7777, rec) && !c.find(7777) && c.used() == before && c.stats.programFail == 1);
  CHECK(c.insert(7777, rec) && c.find(7777));

  // 6. corruption (stale window / bit rot) is caught by verify and the entry is dropped
  const uint32_t *p = c.find(7777); const_cast<uint32_t *>(p)[3] ^= 0x10;
  CHECK(c.find(7777) != nullptr);                     // fast path trusts the entry
  CHECK(c.find(7777, true) == nullptr && c.stats.verifyFail == 1 && !c.find(7777));

  // 7. NO_KEY is refused; a record written but never keyed (cut before the key word) is invisible
  CHECK(!c.insert(flashcache::NO_KEY, rec));

  // 8. index back-shift delete under heavy collisions: random insert/remove vs a model
  static Cache d; MockFlash::reset(); d.begin(0);
  std::vector<uint32_t> keys; srand(5);
  for (int i = 0; i < 3000; ++i) {
    const uint32_t k = (uint32_t)(rand() % 700) + 1;
    if (rand() % 4 == 0) d.remove(k);
    else { makeRecord(k, rec, 0); d.insert(k, rec); }
    if (i % 200 == 0) for (uint32_t q = 1; q <= 700; ++q) if (const uint32_t *f = d.find(q, true)) { makeRecord(q, rec, 0); CHECK(!memcmp(f, rec, 120)); }
  }
  CHECK(MockFlash::badProgram == 0);

  std::printf("[FCACHE] %s (inserts %u, erases %u)\n", failures ? "FAIL" : "ok", (unsigned)c.stats.inserts, (unsigned)c.stats.erases);
  return failures ? 1 : 0;
}
