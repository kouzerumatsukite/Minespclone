#pragma once
// Part of world.h, included at the end of pool.h (after chunkReplaceRecord). PROTOTYPE, MINESPCLONE_FLASH_CACHE only.
// Moves clean binary half records out of the RAM pool into flash entries (see flash_mirror.h for the encoding).
#if MINESPCLONE_FLASH_CACHE
#ifndef MINESPCLONE_FLASH_TIER_OFFSET
#define MINESPCLONE_FLASH_TIER_OFFSET 0x20000U   // bytes after the sector that follows the app image; mirror + self test use the first 80 KiB
#endif
static bool flashTierBegin() {
  using namespace flashcache;
  const uint32_t base = flashMirrorBase() + MINESPCLONE_FLASH_TIER_OFFSET;
  if (!Nosdk8266::regionFits(base, FLASH_TIER_ENTRIES * ENTRY_BYTES / SECTOR_BYTES)) { platformLog("[FCACHE] tier region 0x%X does not fit the window\n", (unsigned)base); return false; }
  memset(&g_ft, 0, sizeof g_ft); g_ft.base = base; g_ft.on = true; g_ft.windowStart = millis();
  return true;
}
// Sector about to be erased. Entries still in use are saved when they can be, otherwise their chunk is unloaded (only
// clean chunks are ever moved, so the streamer reloads it when it is wanted again). In order of preference:
//   1. promote: unpack the record and put it back in the RAM pool while the pool keeps PROMOTE_FREE_HALVES halves free;
//   2. forward: hold the entry in RAM across the erase and program it again into the first entries of the fresh sector.
//      The erase happens anyway, so this costs no extra erase, but those entries are not available for new moves, so the
//      next erase comes sooner (FORWARD_MAX of 32 entries at most);
//   3. unload.
struct FlashTierForward { ChunkColumn *col; uint8_t sy, oldE; uint32_t w[flashcache::ENTRY_WORDS]; };
static FlashTierForward g_ftForward[MINESPCLONE_FLASH_TIER_FORWARD_MAX];
static unsigned g_ftForwardCount = 0;
static void flashTierDrop(ChunkColumn &col, int sy) {
  chunkReleaseRecord(col, sy);   // frees the entry
  chunkSetNonempty(col, sy, false);
  chunkSetSubChunkResidency(col, sy, SUBCHUNK_UNLOADED);
  ++g_ft.unloaded;
}
// A forwarded chunk whose rewrite failed: its old entry number may now belong to another chunk, so do not free by number.
static void flashTierDropForwarded(ChunkColumn &col, int sy) {
  chunkSlot(col, sy) = INVALID_SLOT; chunkSetBinaryTag(col, sy, 0);
  chunkSetNonempty(col, sy, false); chunkSetSubChunkResidency(col, sy, SUBCHUNK_UNLOADED); ++g_ft.unloaded;
}
static void flashTierEvictSector(unsigned sector) {
  g_ftForwardCount = 0;
  for (unsigned e = sector * flashcache::ENTRIES_PER_SECTOR; e < (sector + 1) * flashcache::ENTRIES_PER_SECTOR; ++e) {
    if (!(g_ft.live[e >> 5] & (1U << (e & 31)))) continue;
    ChunkColumn *col = g_ft.ownCol[e]; const int sy = g_ft.ownSy[e];
    if (!(col && chunkFlashRef(*col, sy) && (chunkSlot(*col, sy) & 0x7FU) == e)) { flashTierFree((uint8_t)e); continue; }
#if MINESPCLONE_FLASH_TIER_RECYCLE
    if (poolFreeHalves() > MINESPCLONE_FLASH_TIER_PROMOTE_FREE_HALVES) {
      RawSubChunk raw = {}; chunkUnpack(*col, sy, raw.voxels);
      const uint8_t old = (uint8_t)chunkSlot(*col, sy);
      if (chunkTakeRecord(*col, sy, raw.voxels, RESERVED_EDIT_SLOTS)) { flashTierFree(old); ++g_ft.promoted; continue; }
    }
    if (g_ftForwardCount < MINESPCLONE_FLASH_TIER_FORWARD_MAX) {
      FlashTierForward &f = g_ftForward[g_ftForwardCount++];
      f.col = col; f.sy = (uint8_t)sy; f.oldE = (uint8_t)e;
      const uint32_t *src = flashcache::Nosdk8266::map(g_ft.base + e * flashcache::ENTRY_BYTES);
      for (unsigned i = 0; i < flashcache::ENTRY_WORDS; ++i) f.w[i] = src[i];
      continue;   // the entry stays live until it has been rewritten; the erase below invalidates the old copy
    }
#endif
    flashTierDrop(*col, sy);
  }
}
// After the erase: program the held entries into the first entries of the sector and repoint their chunks.
static void flashTierRestoreForwarded(unsigned sector) {
  using namespace flashcache;
  unsigned n = 0;
  // The old copies are gone with the erase. Clear them all first: a new entry number can equal another chunk's old one.
  for (unsigned i = 0; i < g_ftForwardCount; ++i) { const unsigned o = g_ftForward[i].oldE; g_ft.live[o >> 5] &= ~(1U << (o & 31)); g_ft.ownCol[o] = nullptr; }
  for (unsigned i = 0; i < g_ftForwardCount; ++i) {
    FlashTierForward &f = g_ftForward[i];
    const unsigned e = sector * ENTRIES_PER_SECTOR + n;
    f.w[0] = e + 1U;
    const uint32_t off = g_ft.base + e * ENTRY_BYTES;
    if (!Nosdk8266::program(off + 4, f.w + 1, ENTRY_WORDS - 1) || !Nosdk8266::program(off, f.w, 1)) { ++g_ft.programFail; flashTierDropForwarded(*f.col, f.sy); continue; }
    const uint32_t *m = Nosdk8266::map(off);
    if (m[0] != f.w[0] || sumWords(m + 2, PAYLOAD_WORDS) != f.w[1]) { ++g_ft.programFail; flashTierDropForwarded(*f.col, f.sy); continue; }
    chunkSlot(*f.col, f.sy) = (PoolSlot)(0x80U | e);
    g_ft.live[e >> 5] |= 1U << (e & 31); g_ft.ownCol[e] = f.col; g_ft.ownSy[e] = f.sy;
    ++n; ++g_ft.forwarded;
  }
  g_ft.wp = (uint8_t)(sector * ENTRIES_PER_SECTOR + n);
  g_ftForwardCount = 0;
  hsInvalidateAll();   // the entry numbers of the forwarded chunks changed
}
static bool flashTierMove(ChunkColumn &col, int sy) {
  using namespace flashcache;
  if (!g_ft.on) return false;
  const uint8_t tag = chunkBinaryTag(col, sy);
  if ((tag != 1 && tag != 2) || chunkDirty(col, sy) || chunkSubChunkResidency(col, sy) != SUBCHUNK_RESIDENT_DATA) return false;
  if (g_ft.wp % ENTRIES_PER_SECTOR == 0) {
    const unsigned sector = g_ft.wp / ENTRIES_PER_SECTOR;
    flashTierEvictSector(sector);
    const uint32_t t0 = micros();
    const bool ok = Nosdk8266::erase((g_ft.base + sector * SECTOR_BYTES) / SECTOR_BYTES);
    g_ft.eraseUs += micros() - t0; ++g_ft.erases; ++g_ft.windowErases; ++g_ft.recycled;
    if (!ok) { ++g_ft.programFail; g_ftForwardCount = 0; return false; }
    flashTierRestoreForwarded(sector);   // moves g_ft.wp past the entries it rewrote
  }
  const unsigned e = g_ft.wp;
  const uint16_t half = chunkHalf(col, sy); const PoolSlot slot = chunkSlot(col, sy);
  uint32_t buf[ENTRY_WORDS];
  memcpy(buf + 2, poolHalfBytes(half), PAYLOAD_BYTES);
  buf[1] = sumWords(buf + 2, PAYLOAD_WORDS); buf[0] = e + 1U;
  g_ft.wp = (uint8_t)((e + 1U) % FLASH_TIER_ENTRIES);   // advance even on failure: a half-programmed entry is never reused
  const uint32_t off = g_ft.base + e * ENTRY_BYTES;
  if (!Nosdk8266::program(off + 4, buf + 1, ENTRY_WORDS - 1) || !Nosdk8266::program(off, buf, 1)) { ++g_ft.programFail; return false; }
  const uint32_t *m = Nosdk8266::map(off);
  if (m[0] != buf[0] || m[1] != buf[1] || sumWords(m + 2, PAYLOAD_WORDS) != buf[1]) { ++g_ft.programFail; return false; }
  {  // every accessor must answer from the flash copy exactly as it does from the RAM half it replaces
    const BinarySubChunk &ram = *binaryHalf(half); const uint32_t *rec = m + 2;
    uint32_t bad = 0;
    for (int i = 0; i < 512; ++i) { const int x = i & 7, y = i >> 6, z = (i >> 3) & 7; bad += flashMirrorVoxel(rec, x, y, z) != binaryVoxel(ram, x, y, z); }
    for (int z = 0; z < 8; ++z) for (int x = 0; x < 8; ++x) {
      bad += flashMirrorVertical(rec, x, z) != binaryVertical(ram, x, z);
      bad += flashMirrorCoarse(rec, 4, x, z) != ram.y4[(z >> 2) * 2 + (x >> 2)];
      bad += flashMirrorCoarse(rec, 2, x, z) != ram.y2[(z >> 1) * 4 + (x >> 1)];
    }
    bad += flashMirrorCoarse(rec, 8, 0, 0) != ram.y_summary;
    ++g_ft.verified; g_ft.mismatch += bad;
  }
  poolHalfRelease(half); chunkBumpRevision(slot);
  chunkSlot(col, sy) = (PoolSlot)(0x80U | e); chunkSetBinaryTag(col, sy, 3);
  g_ft.live[e >> 5] |= 1U << (e & 31); g_ft.ownCol[e] = &col; g_ft.ownSy[e] = (uint8_t)sy; ++g_ft.moved;
  return true;
}
static inline void flashTierAfterLoad(ChunkColumn &col, int sy) { if (g_ft.on && g_ft.autoMove) flashTierMove(col, sy); }
// Move every eligible chunk now (clean binary halves of the live ring). Returns how many moved.
static unsigned flashTierMoveAll() {
  unsigned n = 0;
  for (int cz = 0; cz < active_cols_xz; ++cz) for (int cx = 0; cx < active_cols_xz; ++cx) {
    ChunkColumn &col = getRingColumn(cx, cz);
    for (int sy = 0; sy < active_sub_y; ++sy) if (flashTierMove(col, sy)) ++n;
  }
  return n;
}
static unsigned flashTierLive() { unsigned n = 0; for (unsigned i = 0; i < FLASH_TIER_ENTRIES / 32; ++i) n += __builtin_popcount(g_ft.live[i]); return n; }
static void flashTierStatus() {
  const uint32_t ms = millis() - g_ft.windowStart;
  platformLog("[FCACHE] tier on=%d auto=%d base=0x%X live=%u moved=%u freed=%u promoted=%u forwarded=%u unloaded=%u erases=%u eraseMs=%u fail=%u poolHalvesUsed=%u freeSlots=%d freeHalves=%d verified=%u mismatch=%u window=%ums\n",
    (int)g_ft.on, (int)g_ft.autoMove, (unsigned)g_ft.base, flashTierLive(), (unsigned)g_ft.moved, (unsigned)g_ft.freed, (unsigned)g_ft.promoted, (unsigned)g_ft.forwarded, (unsigned)g_ft.unloaded,
    (unsigned)g_ft.erases, (unsigned)(g_ft.eraseUs / 1000U), (unsigned)g_ft.programFail, (unsigned)pool_halves_used, poolFreeCount(), poolFreeHalves(), (unsigned)g_ft.verified, (unsigned)g_ft.mismatch, (unsigned)ms);
}
// Consistency check: every flash-resident chunk must point at a live entry that names it and whose check word is right,
// and every live entry must be named by a chunk. Prints the number of problems.
static void flashTierCheck() {
  using namespace flashcache;
  unsigned refs = 0, bad = 0;
  for (int cz = 0; cz < active_cols_xz; ++cz) for (int cx = 0; cx < active_cols_xz; ++cx) {
    ChunkColumn &col = getRingColumn(cx, cz);
    for (int sy = 0; sy < active_sub_y; ++sy) {
      if (!chunkFlashRef(col, sy)) continue;
      ++refs; const unsigned e = chunkSlot(col, sy) & 0x7FU;
      const uint32_t *m = Nosdk8266::map(g_ft.base + e * ENTRY_BYTES);
      if (!(g_ft.live[e >> 5] & (1U << (e & 31))) || g_ft.ownCol[e] != &col || g_ft.ownSy[e] != sy || m[0] != e + 1U || m[1] != sumWords(m + 2, PAYLOAD_WORDS)) ++bad;
    }
  }
  const unsigned live = flashTierLive();
  platformLog("[FCACHE] check refs=%u live=%u bad=%u %s\n", refs, live, bad, (bad || refs != live) ? "FAIL" : "ok");
}
// Put every moved chunk back into the pool (or leave it in flash when the pool has no room).
static unsigned flashTierPromoteAll() {
  unsigned n = 0;
  for (int cz = 0; cz < active_cols_xz; ++cz) for (int cx = 0; cx < active_cols_xz; ++cx) {
    ChunkColumn &col = getRingColumn(cx, cz);
    for (int sy = 0; sy < active_sub_y; ++sy) {
      if (!chunkFlashRef(col, sy)) continue;
      RawSubChunk raw = {}; chunkUnpack(col, sy, raw.voxels);
      uint8_t old = chunkSlot(col, sy);
      if (chunkTakeRecord(col, sy, raw.voxels, RESERVED_EDIT_SLOTS)) { flashTierFree(old); ++n; }
    }
  }
  return n;
}
#endif
