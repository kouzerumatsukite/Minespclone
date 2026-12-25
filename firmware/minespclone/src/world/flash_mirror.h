#pragma once
// Part of world.h, included from pool.h after BinarySubChunk. PROTOTYPE, off by default (MINESPCLONE_FLASH_CACHE=0).
// Speed experiment for the flash chunk cache (docs/FLASH_CHUNK_CACHE.md): `/set chunks flash snap` copies every
// binary half record of the live pool into flash, one 128-byte entry per pool half (entry = half index, no hash),
// and from then on chunkVoxel / chunkYMask / chunkVertical / chunkCoarse read those records through the flash window
// with 32-bit loads. The RAM pool stays authoritative and is not freed, so this measures the READ cost of
// flash-resident chunks and saves no RAM. Any write to a half (take, release, store) drops its mirror bit and that
// half reads from RAM again. Direct renderer calls to chunkBinary() (HDDA, Horizontal Sweep) keep reading RAM.
//
// Flash tier (the same option, flash_tier.h): `/set chunks flash free` (and `auto`) MOVES clean binary halves to flash and
// releases their pool half, so the freed RAM can hold more chunks. A moved chunk is tagged like an inline slab
// (binary tag 3) with bit 7 of its slot byte set and the entry number (0..127) in the low bits; no inline reference has
// bit 7 (materials are 0..15), and every site that skips inline slabs for pool bookkeeping skips these too. Reads go
// through the window; an edit unpacks the record and the normal replace path puts it back in RAM. Entries are written
// once; the ring is FIFO by sector, and recycling a sector unloads the chunks still in it (they reload through the
// streamer, nothing is lost because only clean chunks are moved).
#ifndef MINESPCLONE_FLASH_CACHE
#define MINESPCLONE_FLASH_CACHE 0
#endif
#if MINESPCLONE_FLASH_CACHE
#if !defined(MINESPCLONE_NOSDK8266)
// Only the bare-metal build knows its image end and owns the whole flash map. On Arduino the sketch partition,
// OTA slot and EEPROM sit around the free space, so there is no safe default region there.
#error "MINESPCLONE_FLASH_CACHE is only supported on nosdk8266"
#endif
#include "flash_cache.h"
#ifndef MINESPCLONE_FLASH_MIRROR_MAX_HALVES
#define MINESPCLONE_FLASH_MIRROR_MAX_HALVES 512   // 64 KiB of flash, 64 B of RAM bitmap
#endif
struct FlashMirror {
  bool active;                  // at least one half is mirrored
  uint32_t base;                // flash offset of the first entry (sector aligned, after the program image)
  uint16_t halves;              // entries programmed (2 * active_pool_slots at snapshot time)
  uint32_t valid[(MINESPCLONE_FLASH_MIRROR_MAX_HALVES + 31) / 32];
  uint32_t mirrored, invalidated, verifyFail, snapMs, eraseMs, reads;   // reads: accessor calls answered from flash
};
static FlashMirror g_fm = {};
// First sector after the flash-mapped image, i.e. never inside the app. The window ends at 1 MiB, so the region can
// not reach LittleFS (0x200000) or the EEPROM / RF calibration sectors (0x3FB000) either; regionFits() checks it.
static uint32_t flashMirrorBase() {
  const uint32_t imageEnd = (uint32_t)(uintptr_t)&_irom0_text_end - flashcache::Nosdk8266::WINDOW;
  return (imageEnd + flashcache::SECTOR_BYTES - 1U) & ~(flashcache::SECTOR_BYTES - 1U);
}
static inline void flashMirrorInvalidate(uint16_t hi) {   // hi = 1 + pool unit, as chunkHalf()
  if (!g_fm.active || !hi || hi > g_fm.halves) return;
  uint32_t &w = g_fm.valid[(hi - 1U) >> 5]; const uint32_t bit = 1U << ((hi - 1U) & 31U);
  if (w & bit) { w &= ~bit; ++g_fm.invalidated; }
}
static inline const uint32_t *flashMirrorRec(uint16_t hi) {
  if (!g_fm.active || hi > g_fm.halves) return nullptr;
  if (!((g_fm.valid[(hi - 1U) >> 5] >> ((hi - 1U) & 31U)) & 1U)) return nullptr;
  ++g_fm.reads;
  return flashcache::Nosdk8266::map(g_fm.base + (uint32_t)(hi - 1U) * flashcache::ENTRY_BYTES) + 2;
}
static void flashMirrorOff() { g_fm.active = false; memset(g_fm.valid, 0, sizeof g_fm.valid); }
// Mirror every used binary half. Erases the region (a few ms per sector, flash code stalls meanwhile).
static void flashMirrorSnapshot() {
  using namespace flashcache;
  flashMirrorOff();
  const uint32_t halves = 2U * (uint32_t)active_pool_slots;
  if (halves > MINESPCLONE_FLASH_MIRROR_MAX_HALVES) { platformLog("[FCACHE] pool too big: %u halves, max %u\n", (unsigned)halves, (unsigned)MINESPCLONE_FLASH_MIRROR_MAX_HALVES); return; }
  const uint32_t base = flashMirrorBase(), sectors = (halves * ENTRY_BYTES + SECTOR_BYTES - 1U) / SECTOR_BYTES;
  if (!Nosdk8266::regionFits(base, sectors)) { platformLog("[FCACHE] region 0x%X +%u sectors does not fit the window\n", (unsigned)base, (unsigned)sectors); return; }
  const uint32_t t0 = millis();
  for (uint32_t s = 0; s < sectors; ++s) if (!Nosdk8266::erase(base / SECTOR_BYTES + s)) { platformLog("[FCACHE] erase failed\n"); return; }
  const uint32_t t1 = millis();
  g_fm.base = base; g_fm.halves = (uint16_t)halves; g_fm.mirrored = g_fm.invalidated = g_fm.verifyFail = 0;
  for (uint32_t hi = 1; hi <= halves; ++hi) {
    const uint32_t unit = hi - 1U, slot = unit >> 1, h = unit & 1U, bit = 1U << (slot & 31);
    if (!(pool_split_words[slot >> 5] & bit) || !(pool_half_used_words[h][slot >> 5] & bit)) continue;   // not a live half record
    uint32_t e[ENTRY_WORDS];
    memcpy(e + 2, poolHalfBytes((uint16_t)hi), PAYLOAD_BYTES);
    e[1] = sumWords(e + 2, PAYLOAD_WORDS); e[0] = hi;
    const uint32_t off = base + unit * ENTRY_BYTES;
    if (!Nosdk8266::program(off + 4, e + 1, ENTRY_WORDS - 1) || !Nosdk8266::program(off, e, 1)) { ++g_fm.verifyFail; continue; }
    const uint32_t *m = Nosdk8266::map(off);
    if (m[0] != hi || m[1] != e[1] || sumWords(m + 2, PAYLOAD_WORDS) != e[1]) { ++g_fm.verifyFail; continue; }
    g_fm.valid[unit >> 5] |= 1U << (unit & 31U); ++g_fm.mirrored;
  }
  g_fm.active = g_fm.mirrored != 0;
  g_fm.eraseMs = t1 - t0; g_fm.snapMs = millis() - t1;
  platformLog("[FCACHE] snapshot base=0x%X sectors=%u mirrored=%u verifyFail=%u erase=%ums program=%ums\n", (unsigned)base, (unsigned)sectors,
    (unsigned)g_fm.mirrored, (unsigned)g_fm.verifyFail, (unsigned)g_fm.eraseMs, (unsigned)g_fm.snapMs);
}
static void flashMirrorStatus() {
  platformLog("[FCACHE] active=%d base=0x%X halves=%u mirrored=%u invalidated=%u verifyFail=%u reads=%u\n", (int)g_fm.active, (unsigned)g_fm.base,
    (unsigned)g_fm.halves, (unsigned)g_fm.mirrored, (unsigned)g_fm.invalidated, (unsigned)g_fm.verifyFail, (unsigned)g_fm.reads);
}
// Boot-style self test of the ring cache (flash_cache.h) on the real flash window: fill 4 sectors three times over
// (wrap-around + eviction), then read every surviving key back through the window. Uses the 64 KiB after the mirror region.
static void flashCacheSelfTest() {
  using namespace flashcache;
  static Cache<Nosdk8266, 4> cache;
  const uint32_t base = flashMirrorBase() + (uint32_t)MINESPCLONE_FLASH_MIRROR_MAX_HALVES * ENTRY_BYTES;
  if (!Nosdk8266::regionFits(base, 4)) { platformLog("[FCACHE] test: region 0x%X does not fit\n", (unsigned)base); return; }
  cache.begin(base);
  const uint32_t t0 = millis(); uint32_t rec[PAYLOAD_WORDS], fail = 0;
  const unsigned N = 400;
  for (uint32_t k = 1; k <= N; ++k) {
    for (unsigned i = 0; i < PAYLOAD_WORDS; ++i) rec[i] = k * 2654435761u + i * 40503u;
    if (!cache.insert(k, rec)) ++fail;
  }
  const uint32_t t1 = millis(); unsigned live = 0, bad = 0, newestOk = 0;
  for (uint32_t k = 1; k <= N; ++k) {
    const uint32_t *p = cache.find(k, true);
    if (!p) continue;
    ++live;
    for (unsigned i = 0; i < PAYLOAD_WORDS; ++i) if (p[i] != k * 2654435761u + i * 40503u + 0u) { ++bad; break; }
  }
  for (uint32_t k = N - 95; k <= N; ++k) if (cache.find(k)) ++newestOk;
  const bool pass = !fail && !bad && live == cache.used() && newestOk == 96 && cache.stats.erases >= 12 && !cache.stats.verifyFail;
  platformLog("[FCACHE] test %s inserts=%u insertFail=%u live=%u used=%u badData=%u newest96=%u erases=%u evicted=%u verifyFail=%u insert=%ums\n",
    pass ? "PASS" : "FAIL", (unsigned)cache.stats.inserts, (unsigned)fail, live, (unsigned)cache.used(), bad, newestOk,
    (unsigned)cache.stats.erases, (unsigned)cache.stats.evicted, (unsigned)cache.stats.verifyFail, (unsigned)(t1 - t0));
}

// ---- flash tier state (see flash_tier.h for the move / recycle code) ----
static constexpr unsigned FLASH_TIER_ENTRIES = 128;             // 7-bit entry number in the slot byte
static_assert(sizeof(PoolSlot) == 1, "flash tier packs its entry number into the 8-bit slot of a tag-3 record");
struct FlashTier {
  bool on, autoMove;
  uint32_t base;                                                // flash offset of entry 0 (sector aligned)
  uint8_t wp;                                                   // next entry to program (FIFO)
  uint32_t live[FLASH_TIER_ENTRIES / 32];
  ChunkColumn *ownCol[FLASH_TIER_ENTRIES]; uint8_t ownSy[FLASH_TIER_ENTRIES];
  uint32_t moved, freed, recycled, unloaded, erases, eraseUs, programFail, reads, windowStart, windowErases, verified, mismatch, promoted, forwarded;
};
#ifndef MINESPCLONE_FLASH_TIER_RECYCLE
#define MINESPCLONE_FLASH_TIER_RECYCLE 1   // 1: save still-live entries before a sector is erased; 0: unload them (first prototype)
#endif
#ifndef MINESPCLONE_FLASH_TIER_PROMOTE_FREE_HALVES
#define MINESPCLONE_FLASH_TIER_PROMOTE_FREE_HALVES 24   // promote to RAM only while this many pool halves stay free
#endif
#ifndef MINESPCLONE_FLASH_TIER_FORWARD_MAX
#define MINESPCLONE_FLASH_TIER_FORWARD_MAX 8   // entries held in RAM across an erase (128 B each), then rewritten into the new sector
#endif
static FlashTier g_ft = {};
static inline bool chunkFlashRef(const ChunkColumn &c, int sy) { return chunkBinaryTag(c, sy) == 3 && (chunkSlot(c, sy) & 0x80U); }
static inline const uint32_t *flashTierRec(uint8_t ref) {
  return flashcache::Nosdk8266::map(g_ft.base + (uint32_t)(ref & 0x7FU) * flashcache::ENTRY_BYTES) + 2;
}
// Entry no longer used by a chunk. Its flash bytes stay until the sector is recycled.
static inline void flashTierFree(uint8_t ref) {
  const unsigned e = ref & 0x7FU; const uint32_t bit = 1U << (e & 31);
  if (!(g_ft.live[e >> 5] & bit)) return;
  g_ft.live[e >> 5] &= ~bit; g_ft.ownCol[e] = nullptr; ++g_ft.freed;
  hsInvalidateAll();   // the Horizontal Sweep edge history names records by this number
}
// A new world (pool reset) forgets the mirror and the tier: their columns are gone.
static void flashCacheWorldReset() { flashMirrorOff(); memset(&g_ft, 0, sizeof g_ft); }
// Word-load versions of binaryVoxel / binaryVertical / chunkCoarse / y_summary for a mirrored record.
static inline uint8_t flashMirrorVoxel(const uint32_t *p, int x, int y, int z) {
  uint8_t v; if (flashBinaryVoxel(p, x, y, z, v)) return v;
  uint32_t copy[flashcache::PAYLOAD_WORDS]; flashcache::copyOut(p, copy, flashcache::PAYLOAD_WORDS);
  return binaryVoxel(*(const BinarySubChunk *)copy, x, y, z);
}
static inline uint8_t flashMirrorVertical(const uint32_t *p, int x, int z) {
  using flashcache::mappedByte;
  if (mappedByte(p, 119) & 128U) return mappedByte(p, (unsigned)(z * 8 + x));
  const uint8_t p0 = mappedByte(p, 86), p1 = mappedByte(p, 87);
  if (p0 && p1) return 255;
  const uint8_t bits = mappedByte(p, (unsigned)(z * 8 + x));
  return p0 ? (uint8_t)~bits : bits;
}
static inline uint8_t flashMirrorCoarse(const uint32_t *p, int size, int x, int z) {
  using flashcache::mappedByte;
  return size == 8 ? mappedByte(p, 84) : size == 4 ? mappedByte(p, 64U + (unsigned)((z >> 2) * 2 + (x >> 2))) : mappedByte(p, 68U + (unsigned)((z >> 1) * 4 + (x >> 1)));
}
#else
static inline constexpr bool chunkFlashRef(const ChunkColumn &, int) { return false; }
#endif
