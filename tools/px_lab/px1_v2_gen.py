#!/usr/bin/env python3
"""Generate tools/px_lab/px1v2lab.h: tools/px_lab/px1_v1.h (frozen PX1 v1) plus candidate v2 LZ tokens (V63co experiment).
SIZE-ONLY: the new tokens are written with their exact bit lengths but there is no decoder for them yet.
Switches (compile with -D):
  V2_SHORT=1   short LZ: op 011 + dist-1 (10 bits) + len-4 (5 bits), for dist <= 1024 and len 4..35
  V2_REP=0|1|2 repeat-distance slots: op 111 + slot (0 or 1 bit) + len-2 (5 bits); the encoder tries every slot at
               every position; a used slot moves to the front, a new distance is pushed in front
  V2_SEQ=0|1   sequence tokens: every LZ token carries a 2-bit literal count (0..3); up to 3 literals before a match
               ride inside it as RAW bytes when that is cheaper than the normal literal ops"""
src = open('tools/px_lab/px1_v1.h').read()
def rep(a, b):
    global src
    assert src.count(a) == 1, a[:70]
    src = src.replace(a, b)
rep('namespace px1 {', '''namespace px1v2 {
#ifndef V2_SHORT
#define V2_SHORT 0
#endif
#ifndef V2_REP
#define V2_REP 0
#endif
#ifndef V2_SEQ
#define V2_SEQ 0
#endif
static const uint32_t SEQ_BITS = V2_SEQ ? 2 : 0, SEQ_MAX = V2_SEQ ? 3 : 0;
struct V2Stats { unsigned long long longN, shortN, repN[2], seqLits, matches; };
static V2Stats v2stats = {};''')
rep('''  uint32_t rawIn, packedOut;     // totals, for the log line''', '''  uint32_t rawIn, packedOut;     // totals, for the log line
  uint32_t repd[2];              // lab: remembered distances, [0] most recent''')
rep('void reset() { memset(head, 0, sizeof head);', 'void reset() { repd[0] = repd[1] = 0; memset(head, 0, sizeof head);')
rep('''  static inline int32_t lzGain(uint32_t len, uint32_t dist) {
    return (int32_t)(8 * len) - (int32_t)(8 + 8 * vlqGroups(dist) + 8 * vlqGroups(len)) - MIN_GAIN;
  }''', '''  static inline uint32_t longCost(uint32_t len, uint32_t dist) { return 8 + 8 * vlqGroups(dist) + 8 * vlqGroups(len) + SEQ_BITS; }
  static inline uint32_t shortCost(uint32_t len, uint32_t dist) { return (V2_SHORT && dist <= 1024 && len >= 4 && len <= 35) ? 3 + 10 + 5 + SEQ_BITS : 0; }
  static inline uint32_t lzCost(uint32_t len, uint32_t dist) { const uint32_t s = shortCost(len, dist), l = longCost(len, dist); return s && s < l ? s : l; }
  static inline uint32_t repCost() { return 3 + (V2_REP == 2 ? 1 : 0) + 5 + SEQ_BITS; }
  static inline int32_t lzGain(uint32_t len, uint32_t dist) { return (int32_t)(8 * len) - (int32_t)lzCost(len, dist) - MIN_GAIN; }
  void pushDist(uint32_t d, int slot) {        // slot >= 0: a repeat slot was used (move to front); -1: new distance
    if (slot == 1) { const uint32_t t = repd[1]; repd[1] = repd[0]; repd[0] = t; }
    else if (slot < 0) { if (repd[0] != d) { repd[1] = repd[0]; repd[0] = d; } }
  }
  // Bits the normal literal ops would use for [from, to), without changing any state.
  uint32_t literalBits(uint32_t from, uint32_t to) {
    if (from >= to) return 0;
    const Lru save = abs; uint8_t tmp[MAX_BLOCK_BYTES + 64]; BitWriter t; t.begin(tmp, sizeof tmp);
    emitLiterals(t, from, to); abs = save; return t.bytes * 8 + t.nacc;
  }''')
# repeat candidates before the "no match" check
rep('''      if (!bestKind) { ++i; continue; }''', '''      int bestSlot = -1;
      for (int s = 0; s < V2_REP; ++s) {
        const uint32_t d = repd[s];
        if (!d || d > ENC_WINDOW || d > i) continue;
        uint32_t len = 0; while (i + len < end && len < 33 && buf[i + len] == buf[i + len - d]) ++len;
        if (len < 2) continue;
        const int32_t g = (int32_t)(8 * len) - (int32_t)repCost() - MIN_GAIN;
        if (g > bestGain) { bestKind = 3; bestLen = len; bestDist = d; bestGain = g; bestSlot = s; }
      }
      if (!bestKind) { ++i; continue; }''')
rep('''      emitLiterals(w, lit, i);
      if (bestKind == 1) { w.put(0x6, 3); w.count(bestLen); w.put(buf[i], 8); }
      else { w.put(0x6, 3); w.put(0, 5); w.vlq(bestDist); w.vlq(bestLen); }''', '''      bool inlineLits = false;
      if (bestKind != 1 && SEQ_MAX && i > lit && i - lit <= SEQ_MAX && 8 * (i - lit) < literalBits(lit, i)) inlineLits = true;
      if (inlineLits) { for (uint32_t k = lit; k < i; ++k) { w.put(buf[k], 8); abs.touch(buf[k]); } v2stats.seqLits += i - lit; }
      else emitLiterals(w, lit, i);
      if (bestKind == 1) { w.put(0x6, 3); w.count(bestLen); w.put(buf[i], 8); }
      else {
        ++v2stats.matches;
        if (bestKind == 3) { w.put(0x7, 3); w.put(0, repCost() - 3); ++v2stats.repN[bestSlot]; pushDist(bestDist, bestSlot); }
        else {
          const uint32_t s = shortCost(bestLen, bestDist), l = longCost(bestLen, bestDist);
          if (s && s < l) { w.put(0x3, 3); w.put(0, s - 3); ++v2stats.shortN; }
          else { w.put(0x6, 3); w.put(0, 5); w.vlq(bestDist); w.vlq(bestLen); if (SEQ_BITS) w.put(0, SEQ_BITS); ++v2stats.longN; }
          pushDist(bestDist, -1);
        }
      }''')
rep('}  // namespace px1', '}  // namespace px1v2')
src = src.replace('#pragma once', '#pragma once\n// GENERATED by tools/px_lab/px1_v2_gen.py from tools/px_lab/px1_v1.h (frozen PX1 v1) (V63co, size-only experiment). Do not edit.', 1)
open('tools/px_lab/px1v2lab.h', 'w').write(src)
print('[GEN] tools/px_lab/px1v2lab.h')
