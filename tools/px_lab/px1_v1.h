#pragma once
// FROZEN COPY (V63cr) of the PX1 v1 firmware codec, kept as the base the lab generators patch. Not used by firmware.
// V63bk: PX1 compression for flash session logs (spec: the owner's PX1 bitstream, MSB-first).
//
// File layout (.px1):  "PX1L" | version 1 | log2(window) = 10 | blocks...
// Block:               24-bit header, MSB-first: 0xA (4 bits) | raw length - 1 (9 bits, 1..512) | payload bytes (11 bits)
//                      followed by the PX1 payload, zero-padded to a byte.
// Encoder and decoder state (window, both LRU caches, previous byte) carries over from block to block, so a block
// is only decodable after the ones before it. A torn last block (power loss) simply ends the stream.
//
// The encoder emits only RAW, fixed 4-bit absolute LRU streams, absolute RLE and absolute LZ (window 1024 B, one
// hash candidate per position). The decoder implements every PX1 op, with LZ distances up to the 1024 B window.
// Neither allocates; the owner places the structs (encoder about 1.6 KB, decoder about 1.1 KB).
#include <stdint.h>
#include <stddef.h>
#include <string.h>

namespace px1 {

static const uint32_t WINDOW = 1024;        // LZ history (format: the decoder always keeps this much)
// Encoder history. May be smaller than WINDOW (less RAM, shorter matches); files stay readable by every decoder.
#ifndef PX1_ENC_WINDOW
#define PX1_ENC_WINDOW 1024
#endif
static const uint32_t ENC_WINDOW = PX1_ENC_WINDOW;
// PX1_LZ 0: no back-references; the encoder keeps no history and no hash table (RAW, RLE and LRU runs only).
#ifndef PX1_LZ
#define PX1_LZ 1
#endif
static const uint32_t ENC_HIST = PX1_LZ ? ENC_WINDOW : 0;
static_assert(PX1_ENC_WINDOW >= 64 && PX1_ENC_WINDOW <= 1024, "PX1_ENC_WINDOW must be 64..WINDOW");
#ifndef PX1_CHUNK
#define PX1_CHUNK 256
#endif
static const uint32_t CHUNK = PX1_CHUNK;   // raw bytes per block (encoder side), at most 512
static const uint32_t MAX_BLOCK_RAW = 512;  // what the header can describe
static const uint8_t FILE_MAGIC[6] = {'P', 'X', '1', 'L', 1, 10};
static const uint32_t BLOCK_HEADER = 3;
#ifndef PX1_HASH_SETS
#define PX1_HASH_SETS 128
#endif
#ifndef PX1_HASH_WAYS
#define PX1_HASH_WAYS 4
#endif
#ifndef PX1_LAZY
#define PX1_LAZY 1
#endif
// A match must save more than this many bits over plain bytes (it may split a RAW run, costing a second header).
#ifndef PX1_MIN_GAIN
#define PX1_MIN_GAIN 8
#endif
static const int32_t MIN_GAIN = PX1_MIN_GAIN;
// Worst case payload for CHUNK raw bytes: one RAW op = 3 + count (19 bits) + 8 * CHUNK, plus padding.
static const uint32_t MAX_BLOCK_BYTES = BLOCK_HEADER + 3 + CHUNK + 1;

struct Lru {
  uint8_t v[16]; uint8_t n;
  void reset(bool prefill) { n = prefill ? 16 : 0; for (uint8_t i = 0; i < 16; ++i) v[i] = i; }
  int find(uint8_t x) const { for (uint8_t i = 0; i < n; ++i) if (v[i] == x) return i; return -1; }
  void touch(uint8_t x) {
    int i = find(x);
    if (i < 0) { i = n < 16 ? n++ : 15; }
    for (; i > 0; --i) v[i] = v[i - 1];
    v[0] = x;
  }
};

// Bits used by a stream count (stored = count - 1): 1 + 4 bits, then 1 + 6 bits per extra group.
static inline uint32_t countBits(uint32_t c) { const uint32_t v = c - 1; uint32_t g = 0; while (v >> (4 + 6 * g)) ++g; return 5 + 7 * g; }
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
    uint32_t groups = 0; while (v >> (4 + 6 * groups)) ++groups;
    put(groups ? 1 : 0, 1); put((v >> (6 * groups)) & 0xF, 4);
    for (uint32_t g = groups; g > 0; --g) { put(g > 1 ? 1 : 0, 1); put((v >> (6 * (g - 1))) & 0x3F, 6); }
  }
  void vlq(uint32_t x) {
    const uint32_t v = x - 1, g = vlqGroups(x);
    for (uint32_t i = g; i > 0; --i) { put(i > 1 ? 1 : 0, 1); put((v >> (7 * (i - 1))) & 0x7F, 7); }
  }
};

// ---------------------------------------------------------------------------------------------------------------
struct Encoder {
  uint8_t buf[ENC_HIST + CHUNK];   // history (up to ENC_HIST bytes) followed by pending input
  uint16_t head[PX1_LZ ? PX1_HASH_SETS : 1][PX1_LZ ? PX1_HASH_WAYS : 1];  // low 16 bits of stream positions of recent 3-byte prefixes, newest first
  uint16_t hist, pend;           // bytes of history / pending in buf
  uint16_t ins;                  // next buf index to insert into head[]
  uint32_t base;                 // stream position of buf[0]
  Lru abs;                       // absolute cache, mirrors the decoder (the delta cache is never referenced)
  uint32_t rawIn, packedOut;     // totals, for the log line

  void reset() { memset(head, 0, sizeof head); hist = pend = ins = 0; base = 0; abs.reset(false); rawIn = packedOut = 0; }
  uint32_t space() const { return CHUNK - pend; }
  uint32_t append(const uint8_t* s, uint32_t n) {
    if (n > space()) n = space();
    memcpy(buf + hist + pend, s, n); pend = (uint16_t)(pend + n); return n;
  }
  static inline uint32_t hash3(const uint8_t* p) {
    const uint32_t h = ((uint32_t)p[0] << 16 | (uint32_t)p[1] << 8 | p[2]) * 2654435761U;
    return (h >> 20) % PX1_HASH_SETS;
  }
  void insertUpTo(uint32_t limit, uint32_t end) {
    if (!PX1_LZ) return;
    for (; ins < limit && ins + 2U < end; ++ins) {
      uint16_t* set = head[hash3(buf + ins)];
      for (int w = PX1_HASH_WAYS - 1; w > 0; --w) set[w] = set[w - 1];
      set[0] = (uint16_t)(base + ins);
    }
  }
  // Longest match for position i among the hash set's candidates (0 if none of at least 4 bytes).
  uint32_t findMatch(uint32_t i, uint32_t end, uint32_t& bestDist) const {
    if (!PX1_LZ || i + 3 > end) return 0;
    const uint16_t* set = head[hash3(buf + i)];
    uint32_t best = 0;
    for (int w = 0; w < PX1_HASH_WAYS; ++w) {
      const uint32_t dist = (uint16_t)((uint16_t)(base + i) - set[w]);
      if (dist < 1 || dist > ENC_WINDOW || dist > i) continue;
      const uint8_t* a = buf + i; const uint8_t* b = buf + i - dist;
      uint32_t len = 0; while (i + len < end && a[len] == b[len]) ++len;
      if (len > best || (len == best && dist < bestDist)) { best = len; bestDist = dist; }
    }
    return best >= 4 ? best : 0;
  }
  static inline int32_t lzGain(uint32_t len, uint32_t dist) {
    return (int32_t)(8 * len) - (int32_t)(8 + 8 * vlqGroups(dist) + 8 * vlqGroups(len)) - MIN_GAIN;
  }
  void emitRaw(BitWriter& w, uint32_t from, uint32_t to) {
    if (from >= to) return;
    w.put(0x1, 3); w.count(to - from);
    for (uint32_t k = from; k < to; ++k) w.put(buf[k], 8);
  }
  // Literals: RAW, except runs of 4+ bytes that are all in the absolute cache go out as a fixed 4-bit LRU stream.
  void emitLiterals(BitWriter& w, uint32_t from, uint32_t to) {
    uint32_t rawFrom = from, j = from;
    while (j < to) {
      Lru sim = abs; uint32_t k = 0;
      while (j + k < to && sim.find(buf[j + k]) >= 0) { sim.touch(buf[j + k]); ++k; }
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
    const Lru absBefore = abs;
    BitWriter w; w.begin(dst + BLOCK_HEADER, MAX_BLOCK_BYTES - BLOCK_HEADER);
    const uint32_t start = hist, end = (uint32_t)hist + pend;
    uint32_t i = start, lit = start;
    while (i < end) {
      insertUpTo(i, end);
      int bestKind = 0; uint32_t bestLen = 0, bestDist = 0; int32_t bestGain = 0;
      uint32_t run = 1; while (i + run < end && buf[i + run] == buf[i]) ++run;
      if (run >= 3) { const int32_t g = (int32_t)(8 * run) - (int32_t)(3 + countBits(run) + 8) - MIN_GAIN; if (g > bestGain) { bestKind = 1; bestLen = run; bestGain = g; } }
      {
        uint32_t dist = 0; const uint32_t len = findMatch(i, end, dist);
        if (len) { const int32_t g = lzGain(len, dist); if (g > bestGain) { bestKind = 2; bestLen = len; bestDist = dist; bestGain = g; } }
      }
      if (!bestKind) { ++i; continue; }
#if PX1_LAZY
      if (bestKind == 2 && i + 1 < end) {
        // Lazy match: if the next position starts a clearly better match, emit this byte as a literal instead.
        insertUpTo(i + 1, end);
        uint32_t d2 = 0; const uint32_t l2 = findMatch(i + 1, end, d2);
        if (l2 && lzGain(l2, d2) > bestGain + 8) { ++i; continue; }
      }
#endif
      emitLiterals(w, lit, i);
      if (bestKind == 1) { w.put(0x6, 3); w.count(bestLen); w.put(buf[i], 8); }
      else { w.put(0x6, 3); w.put(0, 5); w.vlq(bestDist); w.vlq(bestLen); }
      for (uint32_t k = 0; k < bestLen; ++k) abs.touch(buf[i + k]);
      i += bestLen; lit = i;
    }
    emitLiterals(w, lit, end);
    insertUpTo(end, end);
    w.align();
    if (w.overflow) {
      // Splitting literals around matches can, in rare cases, cost more than plain bytes. Re-emit as one RAW op,
      // which always fits, with the cache rolled back to the block start.
      abs = absBefore; w.begin(dst + BLOCK_HEADER, MAX_BLOCK_BYTES - BLOCK_HEADER);
      emitRaw(w, start, end); for (uint32_t k = start; k < end; ++k) abs.touch(buf[k]);
      w.align();
    }
    const uint32_t payload = w.bytes;
    const uint32_t hdr = (0xAUL << 20) | ((uint32_t)(pend - 1) << 11) | payload;
    dst[0] = (uint8_t)(hdr >> 16); dst[1] = (uint8_t)(hdr >> 8); dst[2] = (uint8_t)hdr;
    rawIn += pend; packedOut += BLOCK_HEADER + payload;
    // Slide: keep the last ENC_HIST bytes as history.
    uint32_t total = end;
    if (total > ENC_HIST) {
      const uint32_t shift = total - ENC_HIST;
      if (ENC_HIST) memmove(buf, buf + shift, ENC_HIST);
      base += shift; ins = (uint16_t)(ins > shift ? ins - shift : 0); total = ENC_HIST;
    }
    hist = (uint16_t)total; pend = 0;
    return BLOCK_HEADER + payload;
  }
};

// ---------------------------------------------------------------------------------------------------------------
// Streaming decoder: get() returns the next byte or -1 at the end (or at a torn/invalid block).
using ReadFn = int (*)(void* ctx);   // next file byte or -1

struct Decoder {
  uint8_t ring[WINDOW]; uint32_t outCount;
  Lru abs, del; uint8_t prev, initial;
  ReadFn rd; void* ctx;
  // block
  uint32_t blockRaw, blockBytes, bitBuf; uint8_t bitCount; bool ended, error;
  // op in progress
  uint8_t op;            // 0 none, 1 raw, 2 fixed lru, 3 adaptive, 4 rle, 5 lz
  bool delta; uint32_t remaining, groupsLeft, dist; uint8_t value, gWidth;

  void begin(ReadFn r, void* c) {
    rd = r; ctx = c; outCount = 0; abs.reset(false); del.reset(false); prev = initial = 0;
    blockRaw = blockBytes = bitBuf = 0; bitCount = 0; ended = error = false; op = 0; remaining = groupsLeft = 0;
    for (unsigned i = 0; i < sizeof FILE_MAGIC; ++i) if (rd(ctx) != FILE_MAGIC[i]) { ended = true; error = true; return; }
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
  uint32_t readCount() { uint32_t q = (uint32_t)readBit(), v = bits(4); while (q && !error) { q = (uint32_t)readBit(); v = (v << 6) | bits(6); } return v + 1; }
  uint32_t readVlq() { uint32_t v = 0; for (int g = 0; g < 5; ++g) { const uint32_t p = (uint32_t)readBit(); v = (v << 7) | bits(7); if (!p) return v + 1; } error = true; return 1; }
  uint8_t emit(uint8_t x) {
    abs.touch(x); del.touch((uint8_t)(x - prev)); prev = x;
    ring[outCount % WINDOW] = x; ++outCount; --blockRaw; return x;
  }
  bool lruAt(bool d, uint32_t idx, uint8_t& out) {
    const Lru& L = d ? del : abs;
    if (idx >= L.n) { error = true; return false; }
    out = d ? (uint8_t)(prev + L.v[idx]) : L.v[idx]; return true;
  }
  bool nextBlock() {
    while (blockBytes) { if (rd(ctx) < 0) return false; --blockBytes; }   // skip padding
    const int a = rd(ctx); if (a < 0) return false;
    const int b = rd(ctx), c = rd(ctx); if (b < 0 || c < 0) return false;
    const uint32_t h = ((uint32_t)a << 16) | ((uint32_t)b << 8) | (uint32_t)c;
    if ((h >> 20) != 0xA) { error = true; return false; }
    blockRaw = ((h >> 11) & 0x1FF) + 1; blockBytes = h & 0x7FF; bitCount = 0;
    return true;
  }
  bool startOp() {
    const uint32_t o = bits(3);
    if (error) return false;
    switch (o) {
      case 0: { delta = readBit() != 0; op = 2; remaining = 1; return true; }          // single LRU = 1-element stream
      case 1: op = 1; remaining = readCount(); return !error;
      case 2: case 3: delta = o == 3; op = 2; remaining = readCount(); return !error;
      case 4: case 5: delta = o == 5; op = 3; groupsLeft = readCount(); remaining = 0; return !error;
      default: {
        delta = o == 7; const uint32_t c = readCount();
        if (error) return false;
        if (c == 1) { dist = readVlq(); remaining = readVlq(); op = 5;
          if (dist > outCount || dist > (delta ? WINDOW - 1 : WINDOW)) { error = true; return false; } return !error; }
        op = 4; remaining = c; value = (uint8_t)bits(8); return !error;
      }
    }
  }
  int get() {
    for (;;) {
      if (ended) return -1;
      if (remaining == 0 && !(op == 3 && groupsLeft)) {
        op = 0;
        if (blockRaw == 0) { if (!nextBlock()) { ended = true; return -1; } }
        if (!startOp()) { ended = true; return -1; }
        continue;
      }
      if (blockRaw == 0) { error = true; ended = true; return -1; }   // op longer than its block
      uint8_t x = 0;
      switch (op) {
        case 1: x = (uint8_t)bits(8); break;
        case 2: if (!lruAt(delta, bits(4), x)) { ended = true; return -1; } break;
        case 3:
          if (!remaining) {
            const int b0 = readBit(), b1 = readBit();
            if (!b0 && !b1) { remaining = 2; gWidth = 3; } else if (!b0) { remaining = 3; gWidth = 2; }
            else if (!b1) { remaining = 6; gWidth = 1; }
            else if (!readBit()) { remaining = 5; gWidth = 1; } else if (!readBit()) { remaining = 4; gWidth = 1; } else { remaining = 1; gWidth = 4; }
            --groupsLeft;
          }
          if (!lruAt(delta, bits(gWidth), x)) { ended = true; return -1; }
          break;
        case 4: x = delta ? (uint8_t)(prev + value) : value; break;
        case 5: {
          const uint8_t src = ring[(outCount - dist) % WINDOW];
          if (delta) {
            const uint8_t before = outCount - dist == 0 ? initial : ring[(outCount - dist - 1) % WINDOW];
            x = (uint8_t)(prev + (uint8_t)(src - before));
          } else x = src;
          break;
        }
        default: ended = true; return -1;
      }
      if (error) { ended = true; return -1; }
      --remaining;
      return emit(x);
    }
  }
};

}  // namespace px1
