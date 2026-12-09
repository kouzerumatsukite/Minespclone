#!/usr/bin/env python3
"""Generate tools/px_lab/px1k.h: tools/px_lab/px1_v1.h (frozen PX1 v1) with the owner's 2026-12-10 opcode layout ("PX1-K").
Encoder AND decoder are patched, so round trips are checked (unlike px1_v2_gen.py, which is size-only).
  10 + (dist-1):9 + (len-4):5   short LZ, 16 bits, dist 1..512, len 4..35   (was 100/101 adaptive streams)
  111 + count                   continue: copy count symbols at the last LZ distance   (was delta RLE / delta LZ)
  000 + delta:6 (signed) + count  copy at last distance + delta (-32..31, not 0); it becomes the last distance
                                                                              (was single LRU)
  001 RAW, 010 fixed LRU stream, 110 RLE / long LZ: unchanged. 011 (delta stream) is still free.
  011 + slot:K_SLOT_BITS          copy one of the 2^K_SLOT_BITS most recent (dist, len) pairs exactly (K_SLOT_BITS=0: off, up to 5)
Every LZ op (long, short, continue, relative, slot) sets the last distance and moves its (dist, len) pair to the front
of the slot list. Switches: K_SHORT, K_CONT, K_REL (default 1), K_SLOT_BITS (default 0), K_REL_SEARCH (encoder tries deltas
-N..N only; default: the whole field).
K_ALIGN=1: every op is a whole number of bytes (checked): count extension groups are 1 + 7 bits, the relative op is
000 + delta:8 (-128..127) + count = 16 bits, LRU streams use even counts, slot tokens should be 011 + 5 bits."""
# The count field and its readers are patched first (they live outside the encoder and decoder bodies).
ALIGN_PRE = r'''#ifndef K_ALIGN
#define K_ALIGN 0
#endif
static const uint32_t CGRP = K_ALIGN ? 7 : 6;      // bits per count extension group (plus its flag bit)
static const int32_t REL_BITS = K_ALIGN ? 8 : 6;
'''
src = open('tools/px_lab/px1_v1.h').read()
def rep(a, b):
    global src
    assert src.count(a) == 1, a[:80]
    src = src.replace(a, b)
rep('namespace px1 {', '''namespace px1k {
''' + ALIGN_PRE + '''
#ifndef K_SHORT
#define K_SHORT 1
#endif
#ifndef K_CONT
#define K_CONT 1
#endif
#ifndef K_REL
#define K_REL 1
#endif
#ifndef K_SLOT_BITS
#define K_SLOT_BITS 0
#endif
static const uint32_t K_SLOTS = K_SLOT_BITS ? (1U << K_SLOT_BITS) : 0;
struct KStats { unsigned long long longN, shortN, contN, relN, rleN, slotN, ops, misaligned; };
// Most-recent-first list of (dist, len) pairs, identical in encoder and decoder.
struct PairList {
  uint16_t d[32], l[32]; uint8_t n;
  void reset() { n = 0; }
  void touch(uint32_t dist, uint32_t len) {
    if (!K_SLOTS) return;
    int at = -1; for (int k = 0; k < n; ++k) if (d[k] == dist && l[k] == len) { at = k; break; }
    if (at < 0) { at = n < (int)K_SLOTS ? n++ : (int)K_SLOTS - 1; }
    for (int k = at; k > 0; --k) { d[k] = d[k - 1]; l[k] = l[k - 1]; }
    d[0] = (uint16_t)dist; l[0] = (uint16_t)len;
  }
};
static KStats kstats = {};''')
# ---------- encoder ----------
rep('''  uint32_t rawIn, packedOut;     // totals, for the log line''', '''  uint32_t rawIn, packedOut;     // totals, for the log line
  uint32_t lastDist;             // PX1-K: distance of the last LZ op (0 = none)
  PairList pairs;''')
rep('void reset() { memset(head, 0, sizeof head);', 'void reset() { lastDist = 0; pairs.reset(); memset(head, 0, sizeof head);')
rep('''  static inline int32_t lzGain(uint32_t len, uint32_t dist) {
    return (int32_t)(8 * len) - (int32_t)(8 + 8 * vlqGroups(dist) + 8 * vlqGroups(len)) - MIN_GAIN;
  }''', '''  static inline uint32_t longCost(uint32_t len, uint32_t dist) { return 8 + 8 * vlqGroups(dist) + 8 * vlqGroups(len); }
  static inline bool shortOk(uint32_t len, uint32_t dist) { return K_SHORT && dist <= 512 && len >= 4 && len <= 35; }
  static inline uint32_t lzCost(uint32_t len, uint32_t dist) { const uint32_t l = longCost(len, dist); return shortOk(len, dist) && 16 < l ? 16 : l; }
  static inline int32_t lzGain(uint32_t len, uint32_t dist) { return (int32_t)(8 * len) - (int32_t)lzCost(len, dist) - MIN_GAIN; }
  uint32_t lenAt(uint32_t i, uint32_t end, uint32_t d) const {
    if (!d || d > ENC_WINDOW || d > i) return 0;
    uint32_t len = 0; while (i + len < end && buf[i + len] == buf[i + len - d]) ++len; return len;
  }''')
rep('''      if (!bestKind) { ++i; continue; }''', '''      int32_t relDelta = 0;
      if (K_CONT && lastDist) {
        const uint32_t len = lenAt(i, end, lastDist);
        if (len >= 1) { const int32_t g = (int32_t)(8 * len) - (int32_t)(3 + countBits(len)) - MIN_GAIN; if (g > bestGain) { bestKind = 3; bestLen = len; bestDist = lastDist; bestGain = g; } }
      }
      if (K_REL && lastDist) {
        const int32_t half = 1 << (REL_BITS - 1);
#ifdef K_REL_SEARCH
        const int32_t lo = -(K_REL_SEARCH) < -half ? -half : -(K_REL_SEARCH), hi = K_REL_SEARCH > half - 1 ? half - 1 : K_REL_SEARCH;
#else
        const int32_t lo = -half, hi = half - 1;
#endif
        for (int32_t dd = lo; dd <= hi; ++dd) {
          if (!dd || (int32_t)lastDist + dd < 1) continue;
          const uint32_t d = (uint32_t)((int32_t)lastDist + dd), len = lenAt(i, end, d);
          if (len < 1) continue;
          const int32_t g = (int32_t)(8 * len) - (int32_t)(3 + REL_BITS + countBits(len)) - MIN_GAIN;
          if (g > bestGain) { bestKind = 4; bestLen = len; bestDist = d; bestGain = g; relDelta = dd; }
        }
      }
      int slotIdx = -1;
      for (int k = 0; k < pairs.n; ++k) {
        const uint32_t len = pairs.l[k];
        if (i + len > end || lenAt(i, end, pairs.d[k]) < len) continue;
        const int32_t g = (int32_t)(8 * len) - (int32_t)(3 + K_SLOT_BITS) - MIN_GAIN;
        if (g > bestGain) { bestKind = 5; bestLen = len; bestDist = pairs.d[k]; bestGain = g; slotIdx = k; }
      }
      if (!bestKind) { ++i; continue; }''')
rep('''      for (uint32_t k = 0; k < bestLen; ++k) abs.touch(buf[i + k]);''', '''      if (bestKind >= 2) pairs.touch(bestDist, bestLen);
      ++kstats.ops; if (K_ALIGN && w.nacc) ++kstats.misaligned;
      for (uint32_t k = 0; k < bestLen; ++k) abs.touch(buf[i + k]);''')
rep('''      if (bestKind == 2 && i + 1 < end) {''', '''      if (bestKind >= 2 && i + 1 < end) {''')
rep('''      if (bestKind == 1) { w.put(0x6, 3); w.count(bestLen); w.put(buf[i], 8); }
      else { w.put(0x6, 3); w.put(0, 5); w.vlq(bestDist); w.vlq(bestLen); }''', '''      if (bestKind == 1) { w.put(0x6, 3); w.count(bestLen); w.put(buf[i], 8); ++kstats.rleN; }
      else if (bestKind == 5) { w.put(0x3, 3); w.put((uint32_t)slotIdx, K_SLOT_BITS); lastDist = bestDist; ++kstats.slotN; }
      else if (bestKind == 3) { w.put(0x7, 3); w.count(bestLen); ++kstats.contN; }
      else if (bestKind == 4) { w.put(0x0, 3); w.put((uint32_t)relDelta & ((1U << REL_BITS) - 1U), REL_BITS); w.count(bestLen); lastDist = bestDist; ++kstats.relN; }
      else if (shortOk(bestLen, bestDist) && 16 < longCost(bestLen, bestDist)) {
        w.put(0x2, 2); w.put(bestDist - 1, 9); w.put(bestLen - 4, 5); lastDist = bestDist; ++kstats.shortN; }
      else { w.put(0x6, 3); w.put(0, 5); w.vlq(bestDist); w.vlq(bestLen); lastDist = bestDist; ++kstats.longN; }''')
# overflow fallback must also roll back lastDist
rep('''    const Lru absBefore = abs;''', '''    const Lru absBefore = abs; const uint32_t lastDistBefore = lastDist; const PairList pairsBefore = pairs;''')
assert src.count('abs = absBefore;') == 1
src = src.replace('abs = absBefore;', 'abs = absBefore; lastDist = lastDistBefore; pairs = pairsBefore;')
# ---------- decoder ----------
rep('''  bool delta; uint32_t remaining, groupsLeft, dist; uint8_t value, gWidth;''',
    '''  bool delta; uint32_t remaining, groupsLeft, dist, lastDist; uint8_t value, gWidth;
  PairList pairs;''')
rep('''op = 0; remaining = groupsLeft = 0;
    for''', '''op = 0; remaining = groupsLeft = 0; lastDist = 0; pairs.reset();
    for''')
rep('''      case 0: { delta = readBit() != 0; op = 2; remaining = 1; return true; }          // single LRU = 1-element stream
      case 1: op = 1; remaining = readCount(); return !error;
      case 2: case 3: delta = o == 3; op = 2; remaining = readCount(); return !error;
      case 4: case 5: delta = o == 5; op = 3; groupsLeft = readCount(); remaining = 0; return !error;
      default: {
        delta = o == 7; const uint32_t c = readCount();''', '''      case 0: {                                                                       // relative distance
        uint32_t s = bits(REL_BITS); const int32_t dd = s & (1U << (REL_BITS - 1)) ? (int32_t)s - (1 << REL_BITS) : (int32_t)s;
        remaining = readCount(); delta = false; op = 5;
        if (!lastDist || (int32_t)lastDist + dd < 1) { error = true; return false; }
        dist = lastDist = (uint32_t)((int32_t)lastDist + dd);
        if (dist > outCount || dist > WINDOW) { error = true; return false; } return !error; }
      case 1: op = 1; remaining = readCount(); return !error;
      case 2: delta = false; op = 2; remaining = readCount(); return !error;
      case 3: {                                                                       // pair slot
        if (!K_SLOTS) { error = true; return false; }
        const uint32_t k = bits(K_SLOT_BITS); if (k >= pairs.n) { error = true; return false; }
        dist = lastDist = pairs.d[k]; remaining = pairs.l[k]; delta = false; op = 5;
        if (dist > outCount) { error = true; return false; } return !error; }
      case 4: case 5: {                                                               // short LZ: 10 + 9 + 5
        dist = (((o & 1U) << 8) | bits(8)) + 1; remaining = bits(5) + 4; delta = false; op = 5; lastDist = dist;
        if (dist > outCount) { error = true; return false; } return !error; }
      case 7: {                                                                       // continue
        remaining = readCount(); delta = false; op = 5; dist = lastDist;
        if (!dist || dist > outCount) { error = true; return false; } return !error; }
      default: {
        delta = false; const uint32_t c = readCount();''')
rep('''        if (c == 1) { dist = readVlq(); remaining = readVlq(); op = 5;''', '''        if (c == 1) { dist = lastDist = readVlq(); remaining = readVlq(); op = 5;''')
rep('''        if (!startOp()) { ended = true; return -1; }
        continue;''', '''        if (!startOp()) { ended = true; return -1; }
        if (op == 5) pairs.touch(dist, remaining);
        continue;''')
rep('''static inline uint32_t countBits(uint32_t c) { const uint32_t v = c - 1; uint32_t g = 0; while (v >> (4 + 6 * g)) ++g; return 5 + 7 * g; }''',
    '''static inline uint32_t countBits(uint32_t c) { const uint32_t v = c - 1; uint32_t g = 0; while (v >> (4 + CGRP * g)) ++g; return 5 + (CGRP + 1) * g; }''')
rep('''    uint32_t groups = 0; while (v >> (4 + 6 * groups)) ++groups;
    put(groups ? 1 : 0, 1); put((v >> (6 * groups)) & 0xF, 4);
    for (uint32_t g = groups; g > 0; --g) { put(g > 1 ? 1 : 0, 1); put((v >> (6 * (g - 1))) & 0x3F, 6); }''',
    '''    uint32_t groups = 0; while (v >> (4 + CGRP * groups)) ++groups;
    put(groups ? 1 : 0, 1); put((v >> (CGRP * groups)) & 0xF, 4);
    for (uint32_t g = groups; g > 0; --g) { put(g > 1 ? 1 : 0, 1); put((v >> (CGRP * (g - 1))) & ((1U << CGRP) - 1U), CGRP); }''')
rep('''while (q && !error) { q = (uint32_t)readBit(); v = (v << 6) | bits(6); }''', '''while (q && !error) { q = (uint32_t)readBit(); v = (v << CGRP) | bits(CGRP); }''')
rep('''      if (k >= 4 && 3 + countBits(k) + 4 * k < 8 * k) {''', '''      if (K_ALIGN) k &= ~1U;
      if (k >= 4 && 3 + countBits(k) + 4 * k < 8 * k) {''')
rep('}  // namespace px1', '}  // namespace px1k')
src = src.replace('#pragma once', '#pragma once\n// GENERATED by tools/px_lab/px1_k_gen.py from tools/px_lab/px1_v1.h (frozen PX1 v1) (V63cp lab, PX1-K layout). Do not edit.', 1)
open('tools/px_lab/px1k.h', 'w').write(src)
print('[GEN] tools/px_lab/px1k.h')
