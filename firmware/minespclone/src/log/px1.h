#pragma once
// PX1 compression for flash session logs and /files transfers. V63do: format version 3 (PX1-K layout, owner's opcode
// design, docs/PX1_SPEC.md) with two op layouts picked by the stream's window. Older versions are refused.
//
// File layout (.px1):  "PX1L" | version 3 | log2(window) 8..11 (256..2048 B; V63dg) | blocks...
// Block:               24-bit header, MSB-first: 0xA (4 bits) | raw length - 1 (9 bits, 1..512) | payload bytes (11 bits)
//                      followed by the payload. Every op is a whole number of bytes, so no padding is needed.
// Encoder and decoder state (window, LRU cache, last distance, pair list) carries over from block to block, so a
// block is only decodable after the ones before it. A torn last block (power loss) simply ends the stream.
//
// Ops (first bits of a byte; "count" = c xxxx, then c xxxxxxx per extra group, stored value count - 1):
//   000 d8 count     relative LZ: copy count at lastDist + d (signed, -128..127, not 0); becomes lastDist
//   001 count bytes  RAW
//   010 count nibs   fixed LRU stream: count 4-bit indexes into the absolute cache (encoder: even counts)
//   011 s5           pair slot: copy pair s (0..31) of the most recent (distance, length) pairs
//   10 + 14 bits     short LZ: distance - 1 in D bits, length - 4 in 14 - D bits; becomes lastDist
//   110 ...          window <= 1024 B ("near" layout): 110 s5 = pair slot 32..63
//                    window 2048 B ("far" layout):     110 count VLQ = long LZ: distance (count form), length
//   111 count        continue: copy count at lastDist
// Near layout: D = log2(window) (8 / 9 / 10), 64 pairs. Far layout: D = 9, 32 pairs. (V63do: no RLE op; a run is a
// literal and LZ at distance 1.) Every LZ op moves its (distance, length) pair to the front of the pair list.
// Neither side allocates; the owner places the structs. V63dg: the window is chosen per stream (256..2048 B). An
// EncoderCore works on history storage the owner provides (window + CHUNK bytes); Encoder is the fixed 1024 B one
// with its storage inside (about 2.6 KB). The decoder keeps a 2048 B ring (about 2.4 KB) and follows the header.
#include <stdint.h>
#include <stddef.h>
#include <string.h>

namespace px1 {

static const uint32_t WINDOW = 1024;        // default window (the page's JS encoder, downloads, bundles)
static const uint32_t MIN_WINDOW = 256, MAX_WINDOW = 2048;   // V63dg: what a header may announce
// Encoder history for the fixed Encoder. Files record their window, so any decoder reads them.
#ifndef PX1_ENC_WINDOW
#define PX1_ENC_WINDOW 1024
#endif
static const uint32_t ENC_WINDOW = PX1_ENC_WINDOW;
// PX1_LZ 0: no back-references; the encoder keeps no history and no hash table (RAW, RLE and LRU runs only).
#ifndef PX1_LZ
#define PX1_LZ 1
#endif
static const uint32_t ENC_HIST = PX1_LZ ? ENC_WINDOW : 0;
static_assert(PX1_ENC_WINDOW >= 64 && PX1_ENC_WINDOW <= MAX_WINDOW, "PX1_ENC_WINDOW must be 64..MAX_WINDOW");
#ifndef PX1_CHUNK
#define PX1_CHUNK 256
#endif
static const uint32_t CHUNK = PX1_CHUNK;   // raw bytes per block (encoder side), at most 512
static const uint32_t MAX_BLOCK_RAW = 512;  // what the header can describe
static const uint8_t VERSION = 3;
static const uint8_t FILE_MAGIC[6] = {'P', 'X', '1', 'L', VERSION, 10};   // the 1024 B default
static inline uint8_t windowLog2(uint32_t w) { uint8_t b = 0; while ((1UL << (b + 1)) <= w) ++b; return b; }
// Header for a stream encoded with this window (rounded down to a power of two; below 256 it announces 256).
static inline void fileHeader(uint8_t out[6], uint32_t window) {
  memcpy(out, FILE_MAGIC, 6); const uint8_t b = windowLog2(window < MIN_WINDOW ? MIN_WINDOW : window); out[5] = b;
}
static const uint32_t BLOCK_HEADER = 3;
#ifndef PX1_HASH_SETS
#define PX1_HASH_SETS 128
#endif
#ifndef PX1_HASH_WAYS
#define PX1_HASH_WAYS 4
#endif
static_assert((PX1_HASH_SETS & (PX1_HASH_SETS - 1)) == 0, "PX1_HASH_SETS must be a power of two");
#ifndef PX1_LAZY
#define PX1_LAZY 1
#endif
// A match must save more than this many bits over plain bytes (it may split a RAW run, costing a second header).
#ifndef PX1_MIN_GAIN
#define PX1_MIN_GAIN 8
#endif
static const int32_t MIN_GAIN = PX1_MIN_GAIN;
// The encoder tries relative distances -REL_SEARCH..REL_SEARCH (the format allows -128..127). V63cr lab: +-8 keeps
// 14.77% of 14.65% at about half the encode time of a full search.
#ifndef PX1_REL_SEARCH
#define PX1_REL_SEARCH 8
#endif
static const int32_t REL_SEARCH = PX1_REL_SEARCH;
static const uint32_t PAIRS = 64;          // V63do: storage; the far layout (2048 B window) uses 32 of them
// V63do: what the stream's window selects (encoder and decoder agree through the header).
struct Layout {
  uint8_t shortDistBits;   // short LZ: distance bits; length gets the other 14 - shortDistBits
  bool far;                // 110 = long LZ (and 32 pairs); otherwise 110 = pair slots 32..63
  uint8_t pairCap;         // 64 near, 32 far
  static Layout forWindow(uint32_t window) {
    Layout L; L.far = window >= 2048U;
    L.shortDistBits = L.far ? 9 : (window <= 256U ? 8 : window <= 512U ? 9 : 10);
    L.pairCap = L.far ? 32 : 64; return L;
  }
  uint32_t shortMaxDist() const { return 1UL << shortDistBits; }
  uint32_t shortMaxLen() const { return 3UL + (1UL << (14 - shortDistBits)); }
};
// Worst case payload for CHUNK raw bytes: one RAW op = 3 + count (13 bits) + 8 * CHUNK.
static const uint32_t MAX_BLOCK_BYTES = BLOCK_HEADER + 3 + CHUNK + 1;

struct Lru {
  uint8_t v[16]; uint8_t n;
  void reset() { n = 0; for (uint8_t i = 0; i < 16; ++i) v[i] = i; }
  // V63dp: 4 entries per 32-bit word (exact SWAR byte test); the first hit is the lowest index, valid only below n.
  int find(uint8_t x) const {
    const uint32_t rep = 0x01010101U * x;
    for (int w = 0; w < 4; ++w) {
      uint32_t t; memcpy(&t, v + 4 * w, 4); t ^= rep;
      const uint32_t m = ~(((t & 0x7F7F7F7FU) + 0x7F7F7F7FU) | t | 0x7F7F7F7FU);
      if (!m) continue;
      for (int b = 0; b < 4; ++b)
        if ((m >> (8 * b + 7)) & 1U) { const int i = 4 * w + b; return i < n ? i : -1; }   // little-endian: byte b = v[4w+b]
    }
    return -1;
  }
  void touch(uint8_t x) {
    int i = find(x);
    if (i < 0) { i = n < 16 ? n++ : 15; }
    for (; i > 0; --i) v[i] = v[i - 1];
    v[0] = x;
  }
};

// Most-recent-first list of (distance, length) pairs; identical in encoder and decoder.
// V63dp: each pair packed in one word (distance << 16 | length): one compare per entry to find it, one memmove to
// bring it to the front. Same list, same order as before.
struct PairList {
  uint32_t kv[PAIRS]; uint8_t n, cap;
  uint32_t d(int k) const { return kv[k] >> 16; }
  uint32_t l(int k) const { return kv[k] & 0xFFFFU; }
  void reset(uint8_t capacity = PAIRS) { n = 0; cap = capacity; }
  void touch(uint32_t dist, uint32_t len) {
    const uint32_t key = dist << 16 | (len & 0xFFFFU);
    int at = -1;
    for (int k = 0; k < n; ++k) if (kv[k] == key) { at = k; break; }
    if (at < 0) at = n < (int)cap ? n++ : (int)cap - 1;
    if (at > 0) memmove(kv + 1, kv, (size_t)at * sizeof kv[0]);
    kv[0] = key;
  }
};

// Bits used by a count (stored = count - 1): 1 + 4 bits, then 1 + 7 bits per extra group.
static inline uint32_t countBits(uint32_t c) { const uint32_t v = c - 1; uint32_t g = 0; while (v >> (4 + 7 * g)) ++g; return 5 + 8 * g; }
static inline uint32_t vlqGroups(uint32_t x) { uint32_t v = x - 1, g = 1; while (v >>= 7) ++g; return g; }

struct BitWriter {
  uint8_t* p; uint32_t cap, bytes; uint8_t acc, nacc; bool overflow;
  void begin(uint8_t* dst, uint32_t c) { p = dst; cap = c; bytes = 0; acc = 0; nacc = 0; overflow = false; }
  void put(uint32_t value, uint32_t bits) {
    while (bits) {
      --bits;
      acc = (uint8_t)((acc << 1) | ((value >> bits) & 1U));
      if (++nacc == 8) { if (bytes < cap) p[bytes] = acc; else overflow = true; ++bytes; acc = 0; nacc = 0; }
    }
  }
  void align() { if (nacc) put(0, 8 - nacc); }
  void count(uint32_t c) {
    const uint32_t v = c - 1;
    uint32_t groups = 0; while (v >> (4 + 7 * groups)) ++groups;
    put(groups ? 1 : 0, 1); put((v >> (7 * groups)) & 0xF, 4);
    for (uint32_t g = groups; g > 0; --g) { put(g > 1 ? 1 : 0, 1); put((v >> (7 * (g - 1))) & 0x7F, 7); }
  }
  void vlq(uint32_t x) {
    const uint32_t v = x - 1, g = vlqGroups(x);
    for (uint32_t i = g; i > 0; --i) { put(i > 1 ? 1 : 0, 1); put((v >> (7 * (i - 1))) & 0x7F, 7); }
  }
};

// ---------------------------------------------------------------------------------------------------------------
struct EncoderCore {
  uint8_t* buf;                  // history (up to win bytes) followed by pending input: win + CHUNK bytes (attach)
  uint16_t win;                  // history kept and longest distance used (0 with PX1_LZ 0)
  // V63dh: match-finder table, sets x ways entries (attach). Each entry is the low 16 bits of the stream position of a
  // recent 3-byte prefix, newest first. sets is a power of two. Its size changes the output, never the format.
  // V63dj: sets 0 = no table: findMatch scans every distance in the window (smaller output, more CPU).
  // V63dl: with sets 0, ways 1 selects the word scan: the same candidates in the same order (identical output), but
  // the first byte is tested 4 distances per aligned 32-bit load. Faster or not on the ESP is what the on-device
  // benchmark is for (Experimental > Benchmark PX1-K, "scan-w" rows).
  uint16_t* head;
  uint16_t sets; uint8_t ways;
  uint16_t hist, pend;           // bytes of history / pending in buf
  uint16_t ins;                  // next buf index to insert into head[]
  uint32_t base;                 // stream position of buf[0]
  Lru abs;                       // absolute cache, mirrors the decoder
  uint32_t lastDist;             // distance of the last LZ op (0 = none yet)
  PairList pairs;
  Layout lay;                    // V63do: from the window (attach)
  uint32_t rawIn, packedOut;     // totals, for the log line

  static constexpr uint32_t tableBytes(uint32_t sets, uint32_t ways) { return PX1_LZ ? 2U * sets * ways : 0U; }
  // Storage for attach: the table (2-byte aligned storage), then window + CHUNK bytes of history and input.
  static constexpr uint32_t storageBytes(uint32_t window, uint32_t sets = PX1_HASH_SETS, uint32_t ways = PX1_HASH_WAYS) {
    return tableBytes(sets, ways) + (PX1_LZ ? window : 0) + CHUNK;
  }
  void attach(uint8_t* storage, uint32_t window, uint32_t hashSets = PX1_HASH_SETS, uint32_t hashWays = PX1_HASH_WAYS) {
    head = (uint16_t*)(void*)storage; sets = (uint16_t)hashSets; ways = (uint8_t)hashWays;
    buf = storage + tableBytes(hashSets, hashWays); win = (uint16_t)(PX1_LZ ? window : 0);
    lay = Layout::forWindow(window);
  }
  void reset() {
    memset(head, 0, tableBytes(sets, ways)); hist = pend = ins = 0; base = 0; abs.reset(); lastDist = 0; pairs.reset(lay.pairCap);
    rawIn = packedOut = 0;
  }
  uint32_t space() const { return CHUNK - pend; }
  uint32_t append(const uint8_t* s, uint32_t n) {
    if (n > space()) n = space();
    memcpy(buf + hist + pend, s, n); pend = (uint16_t)(pend + n); return n;
  }
  inline uint16_t* setFor(const uint8_t* p) const {
    const uint32_t h = ((uint32_t)p[0] << 16 | (uint32_t)p[1] << 8 | p[2]) * 2654435761U;
    return head + ((h >> 20) & (sets - 1U)) * ways;
  }
  void insertUpTo(uint32_t limit, uint32_t end) {
    if (!PX1_LZ) return;
    if (!sets) { if (limit > ins) ins = (uint16_t)limit; return; }   // scan mode keeps no table
    for (; ins < limit && ins + 2U < end; ++ins) {
      uint16_t* set = setFor(buf + ins);
      for (int w = ways - 1; w > 0; --w) set[w] = set[w - 1];
      set[0] = (uint16_t)(base + ins);
    }
  }
  // Matching bytes at buf index i against distance d (0 if d is not usable here).
  uint32_t lenAt(uint32_t i, uint32_t end, uint32_t d) const {
    if (!PX1_LZ || !d || d > win || d > i) return 0;
    uint32_t len = 0; while (i + len < end && buf[i + len] == buf[i + len - d]) ++len;
    return len;
  }
  // V63dl word scan: positions p = i - d from i - 1 down to i - maxD (nearest first, as the byte scan). Bytes of an
  // aligned word equal to c0 are found exactly with a SWAR test, then only those are checked further.
  uint32_t scanWords(uint32_t i, uint32_t end, uint32_t maxD, uint32_t& bestDist) const {
    const uint8_t c0 = buf[i], c1 = buf[i + 1], c2 = buf[i + 2];
    const uint32_t rep = 0x01010101U * c0;
    const uint8_t* const lo = buf + i - maxD;
    const uint8_t* p = buf + i - 1;
    uint32_t best = 0;
    // One candidate p (its first byte already equals c0, or is checked here). Returns true to stop: a match to the end.
    auto tryAt = [&](const uint8_t* q) -> bool {
      if (q[0] != c0 || q[1] != c1 || q[2] != c2) return false;
      const uint32_t d = (uint32_t)(buf + i - q);
      uint32_t len = 3; while (i + len < end && buf[i + len] == buf[i + len - d]) ++len;
      if (len > best) { best = len; bestDist = d; if (i + len == end) return true; }
      return false;
    };
    while (p >= lo && ((uintptr_t)(p + 1) & 3U)) { if (tryAt(p)) return best >= 4 ? best : 0; --p; }   // to a word end
    while (p >= lo + 3) {                                   // whole aligned words b[0..3], p == b + 3
      const uint8_t* b = p - 3;
      uint32_t x; memcpy(&x, __builtin_assume_aligned(b, 4), 4); x ^= rep;
      // Exact zero-byte mask (no false hits): bit 7 of each byte set where that byte of x is 0.
      const uint32_t m = ~(((x & 0x7F7F7F7FU) + 0x7F7F7F7FU) | x | 0x7F7F7F7FU);
      if (m) {
        // Little-endian: byte 3 is the highest address, i.e. the nearest distance; check it first.
        for (int k = 3; k >= 0; --k)
          if (((m >> (8 * k + 7)) & 1U) && tryAt(b + k)) return best >= 4 ? best : 0;
      }
      p -= 4;
    }
    for (; p >= lo; --p) if (tryAt(p)) break;               // last bytes below the final whole word
    return best >= 4 ? best : 0;
  }
  // Longest match for position i among the hash set's candidates (0 if none of at least 4 bytes).
  uint32_t findMatch(uint32_t i, uint32_t end, uint32_t& bestDist) const {
    if (!PX1_LZ || i + 3 > end) return 0;
    uint32_t best = 0;
    if (!sets) {
      // Every distance, nearest first (ties keep the nearest). Host bench, 21 captures: 30.15 / 17.56 / 14.33 / 12.73% at
      // 256 / 512 / 1024 / 2048 B, about 70-180 3-byte compares per byte of log text.
      const uint32_t maxD = i < win ? i : win;
      const uint8_t c0 = buf[i], c1 = buf[i + 1], c2 = buf[i + 2];
      if (ways == 1) return scanWords(i, end, maxD, bestDist);
      for (uint32_t d = 1; d <= maxD; ++d) {
        const uint8_t* q = buf + i - d;
        if (q[0] != c0 || q[1] != c1 || q[2] != c2) continue;
        uint32_t len = 3; while (i + len < end && buf[i + len] == buf[i + len - d]) ++len;
        if (len > best) { best = len; bestDist = d; if (i + len == end) break; }   // cannot get longer
      }
      return best >= 4 ? best : 0;
    }
    const uint16_t* set = setFor(buf + i);
    for (int w = 0; w < ways; ++w) {
      const uint32_t dist = (uint16_t)((uint16_t)(base + i) - set[w]);
      const uint32_t len = lenAt(i, end, dist);
      if (len > best || (len && len == best && dist < bestDist)) { best = len; bestDist = dist; }
    }
    return best >= 4 ? best : 0;
  }
  inline bool shortOk(uint32_t len, uint32_t dist) const { return dist <= lay.shortMaxDist() && len >= 4 && len <= lay.shortMaxLen(); }
  // V63do far layout: long LZ = 110 + count(distance) + VLQ(length): 2 bytes up to distance 16, 3 up to 2048.
  static inline uint32_t longCost(uint32_t len, uint32_t dist) { return 3 + countBits(dist) + 8 * vlqGroups(len); }
  // Near layout has no long LZ: a match is cut to the short op's longest length (continue picks up the rest), and
  // one out of reach (cannot happen: the window is the short op's reach) is dropped.
  inline uint32_t usableLen(uint32_t len, uint32_t dist) const {
    if (lay.far) return len;
    if (dist > lay.shortMaxDist()) return 0;
    return len > lay.shortMaxLen() ? lay.shortMaxLen() : len;
  }
  inline uint32_t lzCost(uint32_t len, uint32_t dist) const {
    if (!lay.far) return 16;
    const uint32_t l = longCost(len, dist); return shortOk(len, dist) && 16 < l ? 16 : l;
  }
  inline int32_t lzGain(uint32_t len, uint32_t dist) const { return (int32_t)(8 * len) - (int32_t)lzCost(len, dist) - MIN_GAIN; }
  void emitRaw(BitWriter& w, uint32_t from, uint32_t to) {
    if (from >= to) return;
    w.put(0x1, 3); w.count(to - from);
    for (uint32_t k = from; k < to; ++k) w.put(buf[k], 8);
  }
  // Literals: RAW, except runs of 4+ bytes (even) that are all in the absolute cache go out as a 4-bit LRU stream.
  void emitLiterals(BitWriter& w, uint32_t from, uint32_t to) {
    uint32_t rawFrom = from, j = from;
    while (j < to) {
      Lru sim = abs; uint32_t k = 0;
      while (j + k < to && sim.find(buf[j + k]) >= 0) { sim.touch(buf[j + k]); ++k; }
      k &= ~1U;
      if (k >= 4 && 3 + countBits(k) + 4 * k < 8 * k) {
        emitRaw(w, rawFrom, j);
        w.put(0x2, 3); w.count(k);
        for (uint32_t q = 0; q < k; ++q) { w.put((uint32_t)abs.find(buf[j + q]), 4); abs.touch(buf[j + q]); }
        j += k; rawFrom = j;
      } else { abs.touch(buf[j]); ++j; }
    }
    emitRaw(w, rawFrom, to);
  }
  // Encode everything pending as one block into dst (>= MAX_BLOCK_BYTES). Returns bytes written (0 if nothing).
  uint32_t encodeBlock(uint8_t* dst) {
    if (!pend) return 0;
    const Lru absBefore = abs; const uint32_t lastBefore = lastDist; const PairList pairsBefore = pairs;
    BitWriter w; w.begin(dst + BLOCK_HEADER, MAX_BLOCK_BYTES - BLOCK_HEADER);
    const uint32_t start = hist, end = (uint32_t)hist + pend;
    uint32_t i = start, lit = start;
    while (i < end) {
      insertUpTo(i, end);
      // Kinds: 2 LZ (short or long), 3 continue, 4 relative, 5 pair slot. (V63do: no RLE; runs are LZ at distance 1.)
      int kind = 0; uint32_t bestLen = 0, bestDist = 0; int32_t bestGain = 0, relDelta = 0, slot = 0;
      {
        uint32_t dist = 0; const uint32_t len = usableLen(findMatch(i, end, dist), dist);
        if (len) { const int32_t g = lzGain(len, dist); if (g > bestGain) { kind = 2; bestLen = len; bestDist = dist; bestGain = g; } }
      }
      if (lastDist) {
        const uint32_t len = lenAt(i, end, lastDist);
        if (len) { const int32_t g = (int32_t)(8 * len) - (int32_t)(3 + countBits(len)) - MIN_GAIN; if (g > bestGain) { kind = 3; bestLen = len; bestDist = lastDist; bestGain = g; } }
        for (int32_t dd = -REL_SEARCH; dd <= REL_SEARCH; ++dd) {
          if (!dd || dd < -128 || dd > 127 || (int32_t)lastDist + dd < 1) continue;
          const uint32_t d = (uint32_t)((int32_t)lastDist + dd);
          if (d > win || d > i || buf[i] != buf[i - d]) continue;   // V63dp: first byte before the full measure
          const uint32_t l = lenAt(i, end, d);
          if (!l) continue;
          const int32_t g = (int32_t)(8 * l) - (int32_t)(11 + countBits(l)) - MIN_GAIN;
          if (g > bestGain) { kind = 4; bestLen = l; bestDist = d; bestGain = g; relDelta = dd; }
        }
      }
      // V63dp: same choice as before, less work: a pair that cannot beat the best so far is not compared, the first
      // byte is tested first, and only the pair's own length is compared (lenAt measured the whole match).
      for (int k = 0; k < pairs.n; ++k) {
        const uint32_t len = pairs.l(k), d = pairs.d(k);
        const int32_t g = (int32_t)(8 * len) - 8 - MIN_GAIN;
        if (g <= bestGain || i + len > end || !d || d > win || d > i) continue;
        const uint8_t* a = buf + i; const uint8_t* b = a - d;
        if (a[0] != b[0]) continue;
        uint32_t m = 1; while (m < len && a[m] == b[m]) ++m;
        if (m < len) continue;
        kind = 5; bestLen = len; bestDist = d; bestGain = g; slot = k;
      }
      if (!kind) { ++i; continue; }
#if PX1_LAZY
      if (kind >= 2 && i + 1 < end) {
        // Lazy match: if the next position starts a clearly better match, emit this byte as a literal instead.
        insertUpTo(i + 1, end);
        uint32_t d2 = 0; const uint32_t l2 = usableLen(findMatch(i + 1, end, d2), d2);
        if (l2 && lzGain(l2, d2) > bestGain + 8) { ++i; continue; }
      }
#endif
      emitLiterals(w, lit, i);
      {
        if (kind == 3) { w.put(0x7, 3); w.count(bestLen); }
        else if (kind == 4) { w.put(0x0, 3); w.put((uint32_t)relDelta & 0xFFU, 8); w.count(bestLen); }
        else if (kind == 5) { w.put(slot < 32 ? 0x3 : 0x6, 3); w.put((uint32_t)slot & 31U, 5); }   // 110: slots 32..63 (near)
        else if (shortOk(bestLen, bestDist) && (!lay.far || 16 < longCost(bestLen, bestDist))) {
          w.put(0x2, 2); w.put(bestDist - 1, lay.shortDistBits); w.put(bestLen - 4, 14U - lay.shortDistBits);
        } else { w.put(0x6, 3); w.count(bestDist); w.vlq(bestLen); }                               // long LZ (far)
        lastDist = bestDist; pairs.touch(bestDist, bestLen);
      }
#ifdef PX1_TEST_ALIGN
      if (w.nacc) ++PX1_TEST_ALIGN;   // tests: every op must end on a byte boundary
#endif
      for (uint32_t k = 0; k < bestLen; ++k) abs.touch(buf[i + k]);
      i += bestLen; lit = i;
    }
    emitLiterals(w, lit, end);
    insertUpTo(end, end);
    w.align();   // a no-op: every op is a whole number of bytes
    if (w.overflow) {
      // Splitting literals around matches can, in rare cases, cost more than plain bytes. Re-emit as one RAW op,
      // which always fits, with the encoder state rolled back to the block start.
      abs = absBefore; lastDist = lastBefore; pairs = pairsBefore;
      w.begin(dst + BLOCK_HEADER, MAX_BLOCK_BYTES - BLOCK_HEADER);
      emitRaw(w, start, end); for (uint32_t k = start; k < end; ++k) abs.touch(buf[k]);
      w.align();
    }
    const uint32_t payload = w.bytes;
    const uint32_t hdr = (0xAUL << 20) | ((uint32_t)(pend - 1) << 11) | payload;
    dst[0] = (uint8_t)(hdr >> 16); dst[1] = (uint8_t)(hdr >> 8); dst[2] = (uint8_t)hdr;
    rawIn += pend; packedOut += BLOCK_HEADER + payload;
    // Slide: keep the last win bytes as history.
    uint32_t total = end;
    if (total > win) {
      const uint32_t shift = total - win;
      if (win) memmove(buf, buf + shift, win);
      base += shift; ins = (uint16_t)(ins > shift ? ins - shift : 0); total = win;
    }
    hist = (uint16_t)total; pend = 0;
    return BLOCK_HEADER + payload;
  }
};

// The fixed-window encoder (PX1_ENC_WINDOW, default 1024 B) with its storage inside; reset() attaches it, so a
// malloc'ed or static Encoder needs nothing else.
struct Encoder : EncoderCore {
  uint16_t table[PX1_LZ ? PX1_HASH_SETS * PX1_HASH_WAYS : 1];   // the match-finder table (reset attaches it)
  uint8_t store[ENC_HIST + CHUNK];
  void reset() {
    EncoderCore::attach((uint8_t*)(void*)table, ENC_WINDOW);
    buf = store; EncoderCore::reset();
  }
};

// ---------------------------------------------------------------------------------------------------------------
// Streaming decoder: get() returns the next byte or -1 at the end (or at a torn/invalid block). A stream that is
// not version 2 (for example a pre-V63cr log) ends at once with error and badVersion set.
using ReadFn = int (*)(void* ctx);   // next file byte or -1

struct Decoder {
  uint8_t ring[MAX_WINDOW]; uint32_t outCount; uint32_t win;   // win: the stream's window, from its header
  Lru abs; PairList pairs; uint32_t lastDist;
  Layout lay;            // V63do: from the header's window
  ReadFn rd; void* ctx;
  // block
  uint32_t blockRaw, blockBytes, bitBuf; uint8_t bitCount; bool ended, error, badVersion;
  // op in progress
  uint8_t op;            // 0 none, 1 raw, 2 lru stream, 5 lz
  uint32_t remaining, dist;

  void begin(ReadFn r, void* c) {
    rd = r; ctx = c; outCount = 0; abs.reset(); pairs.reset(); lastDist = 0;
    blockRaw = blockBytes = bitBuf = 0; bitCount = 0; ended = error = badVersion = false; op = 0; remaining = 0;
    win = WINDOW;
    for (unsigned i = 0; i < sizeof FILE_MAGIC; ++i) {
      const int b = rd(ctx);
      if (i == 5 && b >= 8 && b <= 11) { win = 1UL << b; continue; }        // V63dg: 256..2048
      if (b != FILE_MAGIC[i]) { ended = true; error = true; badVersion = i == 4 && b >= 0; return; }
    }
    lay = Layout::forWindow(win); pairs.reset(lay.pairCap);   // V63do: the layout follows the window
  }
  int readBit() {
    if (!bitCount) {
      if (!blockBytes) { error = true; return 0; }
      const int b = rd(ctx); if (b < 0) { error = true; return 0; }
      --blockBytes; bitBuf = (uint32_t)b; bitCount = 8;
    }
    --bitCount; return (int)((bitBuf >> bitCount) & 1U);
  }
  uint32_t bits(uint32_t n) { uint32_t v = 0; while (n--) v = (v << 1) | (uint32_t)readBit(); return v; }
  uint32_t readCount() { uint32_t q = (uint32_t)readBit(), v = bits(4); while (q && !error) { q = (uint32_t)readBit(); v = (v << 7) | bits(7); } return v + 1; }
  uint32_t readVlq() { uint32_t v = 0; for (int g = 0; g < 5; ++g) { const uint32_t p = (uint32_t)readBit(); v = (v << 7) | bits(7); if (!p) return v + 1; } error = true; return 1; }
  uint8_t emit(uint8_t x) {
    abs.touch(x);
    ring[outCount % MAX_WINDOW] = x; ++outCount; --blockRaw; return x;
  }
  bool nextBlock() {
    while (blockBytes) { if (rd(ctx) < 0) return false; --blockBytes; }   // skip padding (none in version 2)
    const int a = rd(ctx); if (a < 0) return false;
    const int b = rd(ctx), c = rd(ctx); if (b < 0 || c < 0) return false;
    const uint32_t h = ((uint32_t)a << 16) | ((uint32_t)b << 8) | (uint32_t)c;
    if ((h >> 20) != 0xA) { error = true; return false; }
    blockRaw = ((h >> 11) & 0x1FF) + 1; blockBytes = h & 0x7FF; bitCount = 0;
    return true;
  }
  // Starts an LZ op at distance d; false (error) if d is not in the decoded history.
  bool startLz(uint32_t d, uint32_t len) {
    if (!d || d > outCount || d > win) { error = true; return false; }
    dist = lastDist = d; remaining = len; op = 5; pairs.touch(d, len); return !error;
  }
  bool startOp() {
    const uint32_t o = bits(3);
    if (error) return false;
    switch (o) {
      case 0: {                                                     // relative LZ
        const uint32_t s = bits(8); const int32_t dd = s & 0x80U ? (int32_t)s - 256 : (int32_t)s;
        const uint32_t len = readCount();
        if (error || !lastDist || !dd || (int32_t)lastDist + dd < 1) { error = true; return false; }
        return startLz((uint32_t)((int32_t)lastDist + dd), len);
      }
      case 1: op = 1; remaining = readCount(); return !error;
      case 2: op = 2; remaining = readCount(); return !error;
      case 3: {                                                     // pair slot
        const uint32_t k = bits(5);
        if (error || k >= pairs.n) { error = true; return false; }
        return startLz(pairs.d(k), pairs.l(k));
      }
      case 4: case 5: {                                             // short LZ: 14 bits after "10" (o holds the first)
        const uint32_t v = ((o & 1U) << 13) | bits(13), lb = 14U - lay.shortDistBits;
        const uint32_t d = (v >> lb) + 1, len = (v & ((1UL << lb) - 1UL)) + 4;
        return !error && startLz(d, len);
      }
      case 6: {
        if (lay.far) { const uint32_t d = readCount(), len = readVlq(); return !error && startLz(d, len); }   // long LZ
        const uint32_t k = bits(5) + 32;                                                                     // pair 32..63
        if (error || k >= pairs.n) { error = true; return false; }
        return startLz(pairs.d(k), pairs.l(k));
      }
      default: {                                                    // continue
        const uint32_t len = readCount();
        return !error && startLz(lastDist, len);
      }
    }
  }
  int get() {
    for (;;) {
      if (ended) return -1;
      if (remaining == 0) {
        op = 0;
        if (blockRaw == 0) { if (!nextBlock()) { ended = true; return -1; } }
        if (!startOp()) { ended = true; return -1; }
        continue;
      }
      if (blockRaw == 0) { error = true; ended = true; return -1; }   // op longer than its block
      uint8_t x = 0;
      switch (op) {
        case 1: x = (uint8_t)bits(8); break;
        case 2: {
          const uint32_t idx = bits(4);
          if (idx >= abs.n) { error = true; ended = true; return -1; }
          x = abs.v[idx]; break;
        }
        case 5: x = ring[(outCount - dist) % MAX_WINDOW]; break;
        default: ended = true; return -1;
      }
      if (error) { ended = true; return -1; }
      --remaining;
      return emit(x);
    }
  }
};

}  // namespace px1
