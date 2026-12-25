#pragma once
// PROTOTYPE (V64fh): decoded half records parked in spare SPI flash and read back through the memory-mapped flash
// window (0x40200000..0x402FFFFF on ESP8266), the way PROGMEM is read. Not wired into the engine yet: nothing in
// the firmware includes this file. See docs/FLASH_CHUNK_CACHE.md for the plan and the open hardware questions.
//
// What it is: a FIFO ring of 128-byte entries in a reserved range of whole 4 KiB sectors.
//   entry = key word | check word | 120-byte record (a BinarySubChunk, POOL_HALF_BYTES)
// Programming never needs a RAM sector buffer: flash bits only go 1 -> 0, so each entry is programmed into an
// erased sector on its own. A sector is erased only when the ring comes back round to it (1 erase per 32 inserts),
// and every entry in it is dropped from the RAM index first. It is a cache, so a dropped chunk is simply
// regenerated or reloaded; nothing here is a save.
//
// Reading: find() returns a pointer INTO THE FLASH WINDOW. It must be read with 32-bit loads only. On the real chip
// a byte load from the window raises LoadStoreError (EXCCAUSE 3); the Arduino core emulates it slowly, nosdk8266
// has a handler, but neither is acceptable in a ray loop. mappedByte() and flashBinaryVoxel() below read whole words.
#include <stdint.h>
#include <string.h>

namespace flashcache {
constexpr uint32_t ENTRY_BYTES = 128, ENTRY_WORDS = 32;
constexpr uint32_t PAYLOAD_BYTES = 120, PAYLOAD_WORDS = 30;   // == POOL_HALF_BYTES
constexpr uint32_t SECTOR_BYTES = 4096, ENTRIES_PER_SECTOR = SECTOR_BYTES / ENTRY_BYTES;   // 32
constexpr uint32_t NO_KEY = 0xFFFFFFFFu;                       // erased flash; callers may not use it as a key

struct Stats {
  uint32_t inserts, hits, misses, erases, evicted, replaced, verifyFail, programFail;
};

static inline uint32_t sumWords(const uint32_t *w, unsigned n) {   // FNV-1a over words
  uint32_t h = 2166136261u;
  for (unsigned i = 0; i < n; ++i) { h ^= w[i]; h *= 16777619u; }
  return h;
}
// One byte out of a flash-mapped record with a single aligned 32-bit load.
static inline uint8_t mappedByte(const uint32_t *p, unsigned byteOffset) {
  return (uint8_t)(p[byteOffset >> 2] >> ((byteOffset & 3U) << 3));
}
// Copy a mapped record into RAM with 32-bit loads (the PROGMEM-style read: memcpy would use byte loads).
static inline void copyOut(const uint32_t *mapped, uint32_t *dstWords, unsigned words) {
  for (unsigned i = 0; i < words; ++i) dstWords[i] = mapped[i];
}

// Backend: static functions, all offsets are flash byte offsets, all sizes in words.
//   static const uint32_t *map(uint32_t off);                       view of flash through the window
//   static bool erase(uint32_t sector);                              erase 4 KiB sector number `sector`
//   static bool program(uint32_t off, const uint32_t *src, uint32_t words);   src in RAM; flash must be erased there
// A backend must leave the window coherent (no stale cached lines) when program()/erase() return. insert() reads
// every entry back through the window and counts verifyFail, so a stale window shows up as a counter, not as bad voxels.
template <class Backend, unsigned SECTORS, unsigned TABLE_SIZE = (SECTORS * ENTRIES_PER_SECTOR * 2)>
class Cache {
  static_assert((TABLE_SIZE & (TABLE_SIZE - 1)) == 0, "TABLE_SIZE must be a power of two");
  static_assert(SECTORS * ENTRIES_PER_SECTOR < 0xFFFFu && TABLE_SIZE > SECTORS * ENTRIES_PER_SECTOR, "index sizes");
public:
  static constexpr uint32_t CAPACITY = SECTORS * ENTRIES_PER_SECTOR;
  Stats stats = {};

  // base = flash byte offset of the first sector (4 KiB aligned). Starts empty: whatever is in flash is ignored.
  void begin(uint32_t base) {
    base_ = base & ~(SECTOR_BYTES - 1U); next_ = 0; used_ = 0; stats = {};
    memset(table_, 0, sizeof table_);
  }
  uint32_t used() const { return used_; }          // live (indexed) entries
  uint32_t baseOffset() const { return base_; }

  // Pointer to the record's 30 mapped words, or nullptr. verify=true also checks the check word (30 extra loads).
  const uint32_t *find(uint32_t key, bool verify = false) {
    const uint32_t at = lookup(key);
    if (at == NONE) { ++stats.misses; return nullptr; }
    const uint32_t *e = entry(at);
    if (verify && e[1] != sumWords(e + 2, PAYLOAD_WORDS)) { ++stats.verifyFail; remove(key); ++stats.misses; return nullptr; }
    ++stats.hits;
    return e + 2;
  }
  // Store 30 words (RAM, 4-aligned) under key, replacing any old copy. Returns the mapped record, or nullptr when the
  // program or the read-back failed (the key is then not indexed).
  const uint32_t *insert(uint32_t key, const uint32_t *record) {
    if (key == NO_KEY) return nullptr;
    if (lookup(key) != NONE) { remove(key); ++stats.replaced; }
    if (next_ % ENTRIES_PER_SECTOR == 0 && !recycle(next_ / ENTRIES_PER_SECTOR)) return nullptr;
    const uint32_t at = next_;
    uint32_t buf[ENTRY_WORDS];
    buf[0] = key; buf[1] = sumWords(record, PAYLOAD_WORDS);
    memcpy(buf + 2, record, PAYLOAD_BYTES);
    next_ = (next_ + 1U) % CAPACITY;
    // Body first, key last: a cut in between leaves key == 0xFFFFFFFF, which no scan would accept.
    const uint32_t off = base_ + at * ENTRY_BYTES;
    if (!Backend::program(off + 4, buf + 1, ENTRY_WORDS - 1) || !Backend::program(off, buf, 1)) { ++stats.programFail; return nullptr; }
    const uint32_t *e = entry(at);
    if (e[0] != key || e[1] != buf[1] || sumWords(e + 2, PAYLOAD_WORDS) != buf[1]) { ++stats.verifyFail; return nullptr; }
    put(key, at);
    ++stats.inserts;
    return e + 2;
  }
  bool remove(uint32_t key) {
    for (unsigned p = home(key), n = 0; n < TABLE_SIZE; p = (p + 1) & (TABLE_SIZE - 1), ++n) {
      if (!table_[p]) return false;
      if (entry(table_[p] - 1U)[0] == key) { eraseSlot(p); --used_; return true; }
    }
    return false;
  }
private:
  static constexpr uint32_t NONE = 0xFFFFFFFFu;
  uint32_t base_ = 0, next_ = 0, used_ = 0;
  uint16_t table_[TABLE_SIZE];                       // 0 = empty, else entry index + 1 (linear probing, back-shift delete)
  const uint32_t *entry(uint32_t at) const { return Backend::map(base_ + at * ENTRY_BYTES); }
  static unsigned home(uint32_t key) { return (unsigned)((key * 2654435761u) >> 7) & (TABLE_SIZE - 1); }
  uint32_t lookup(uint32_t key) const {
    for (unsigned p = home(key), n = 0; n < TABLE_SIZE; p = (p + 1) & (TABLE_SIZE - 1), ++n) {
      if (!table_[p]) return NONE;
      if (entry(table_[p] - 1U)[0] == key) return table_[p] - 1U;
    }
    return NONE;
  }
  void put(uint32_t key, uint32_t at) {
    unsigned p = home(key);
    while (table_[p]) p = (p + 1) & (TABLE_SIZE - 1);
    table_[p] = (uint16_t)(at + 1U); ++used_;
  }
  void eraseSlot(unsigned i) {
    for (unsigned j = i;;) {
      j = (j + 1) & (TABLE_SIZE - 1);
      if (!table_[j]) break;
      const unsigned k = home(entry(table_[j] - 1U)[0]);
      if (i <= j ? (i < k && k <= j) : (i < k || k <= j)) continue;   // k lies cyclically in (i, j]: j stays put
      table_[i] = table_[j]; i = j;
    }
    table_[i] = 0;
  }
  // Ring reached sector s again: drop its entries from the index (headers are still readable), then erase it.
  bool recycle(uint32_t s) {
    const uint32_t lo = s * ENTRIES_PER_SECTOR + 1U, hi = lo + ENTRIES_PER_SECTOR;   // index values are entry + 1
    for (unsigned p = 0; p < TABLE_SIZE; ++p)
      while (table_[p] >= lo && table_[p] < hi) { eraseSlot(p); --used_; ++stats.evicted; }
    ++stats.erases;
    return Backend::erase(base_ / SECTOR_BYTES + s);
  }
};
}  // namespace flashcache

// ---- BinarySubChunk reads straight from the mapped record (include after pool.h / surface_pool.h) ----
// Layout offsets (pool.h static_asserts): bits[64] @0, y4 @64, y2 @68, y_summary @84, l3 @85, pal[2] @86, payload @88, mode @119.
#ifdef POOL_HALF_BYTES
static_assert(flashcache::PAYLOAD_BYTES == POOL_HALF_BYTES, "flash record is one half record");
#endif
// Plain records (mode 0, the common case) answer with two word loads and no copy. Returns false for a surface-exception
// record (mode != 0); the caller then copies the record out (flashcache::copyOut) and uses binaryVoxel().
static inline bool flashBinaryVoxel(const uint32_t *p, int x, int y, int z, uint8_t &out) {
  if (flashcache::mappedByte(p, 119)) return false;
  const uint8_t col = flashcache::mappedByte(p, (unsigned)(z * 8 + x));
  out = flashcache::mappedByte(p, 86U + ((col >> y) & 1U));
  return true;
}

// ---- ESP8266 bare-metal backend: flash offset == window offset, window is 1 MiB, LittleFS starts at 0x200000 ----
#if defined(MINESPCLONE_NOSDK8266)
extern "C" {
  int nosdk_flash_write(uint32_t addr, const void *src, uint32_t size);
  int nosdk_flash_erase_sector(uint32_t sector);
  extern uint32_t _irom0_text_end;   // linker script: end of flash-mapped code + PROGMEM (an address in the window)
}
namespace flashcache {
struct Nosdk8266 {
  static constexpr uint32_t WINDOW = 0x40200000u, WINDOW_BYTES = 0x100000u;
  static const uint32_t *map(uint32_t off) { return (const uint32_t *)(uintptr_t)(WINDOW + off); }
  static bool erase(uint32_t sector) { return nosdk_flash_erase_sector(sector) == 0; }
  static bool program(uint32_t off, const uint32_t *src, uint32_t words) { return nosdk_flash_write(off, src, words * 4U) == 0; }
  // True when [base, base + sectors * 4 KiB) is inside the window and clear of the program image.
  static bool regionFits(uint32_t base, unsigned sectors) {
    const uint32_t end = base + sectors * SECTOR_BYTES, imageEnd = (uint32_t)(uintptr_t)&_irom0_text_end - WINDOW;
    return (base & (SECTOR_BYTES - 1U)) == 0 && base >= imageEnd && end <= WINDOW_BYTES;
  }
};
}  // namespace flashcache
#endif
