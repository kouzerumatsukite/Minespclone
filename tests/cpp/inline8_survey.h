#pragma once
// Host-only survey. Included after the R0 trace helpers in subchunk_kinds_survey.cpp.
#include <array>
#include <vector>
#include <unordered_map>
#include <chrono>
#include <cstdlib>

namespace inline8 {

#define INLINE8_CHECK(expr) do { if (!(expr)) { std::fprintf(stderr, "inline8 check failed at line %d: %s\n", __LINE__, #expr); std::abort(); } } while (false)
enum class Layout { Current, Spare, SolidSpare, Compact2, Compact3, Wide };
enum class Code { None, Direct4, Direct5, Palette5 };
struct Mode { const char *name; Layout layout; Code code; };
static const Mode modes[] = {
  {"current", Layout::Current, Code::None}, {"spare heights", Layout::Spare, Code::None},
  {"spare solids", Layout::SolidSpare, Code::None},
  {"binary 2-bit", Layout::Compact2, Code::None}, {"column 3-bit", Layout::Compact3, Code::None},
  {"4+4 2-bit", Layout::Compact2, Code::Direct4}, {"5+3 2-bit", Layout::Compact2, Code::Direct5},
  {"palette 2-bit", Layout::Compact2, Code::Palette5},
  {"4+4 3-bit", Layout::Compact3, Code::Direct4}, {"5+3 3-bit", Layout::Compact3, Code::Direct5},
  {"palette 3-bit", Layout::Compact3, Code::Palette5}, {"wide 16-bit", Layout::Wide, Code::Direct5}
};
static constexpr int M = sizeof(modes) / sizeof(modes[0]);
struct Palette {
  uint8_t ids[32];
  Palette() { for (int i = 0; i < 32; ++i) ids[i] = (uint8_t)(i + 1); }
  int index(int material) const {
    for (int i = 0; i < 32; ++i) if (ids[i] == material) return i;
    return -1;
  }
};
static bool encode8(Code code, const Palette &p, int m, int h, uint8_t &out) {
  if (m < 1 || m > 255 || h < 1 || h > 8) return false;
  if (code == Code::Direct4) {
    if (m > 15) return false;
    out = (uint8_t)((m << 4) | h); return true;
  }
  int index = code == Code::Direct5 ? m : code == Code::Palette5 ? p.index(m) : -1;
  if (index < (code == Code::Direct5 ? 1 : 0) || index > 31) return false;
  out = (uint8_t)((index << 3) | (h - 1)); return true;
}
static bool decode8(Code code, const Palette &p, uint8_t word, int &m, int &h) {
  if (code == Code::Direct4) {
    m = word >> 4; h = word & 15;
    return m != 0 && h >= 1 && h <= 8;
  }
  if (code != Code::Direct5 && code != Code::Palette5) return false;
  const int index = word >> 3; h = 1 + (word & 7);
  m = code == Code::Direct5 ? index : p.ids[index];
  return m != 0;
}
static bool encodeWide(int m, int h, uint16_t &word) {
  if (m < 1 || m > 255 || h < 1 || h > 8) return false;
  word = (uint16_t)(0xE000 | ((h - 1) << 8) | m); return true;
}
static bool decodeWide(uint16_t word, int &m, int &h) {
  if ((word & 0xF800) != 0xE000 || !(word & 255)) return false;
  m = word & 255; h = 1 + ((word >> 8) & 7); return true;
}
static bool compactReference(unsigned pairs, unsigned index, unsigned tag, unsigned tagBits) {
  return pairs < 256 && index < pairs && tag < (1U << tagBits);
}
static bool wideReference(unsigned pairs, unsigned index, unsigned tag) {
  return pairs <= 8192 && index < pairs && tag < 7;
}
// Compact references use a separate tag table. Wide references carry the tag
// in the upper three bits. Inline payloads are interpreted only after residency.
static bool ref8(unsigned pairs, unsigned index, unsigned tag, unsigned bits, uint8_t &word) {
  if ((bits != 2 && bits != 3) || tag >= (bits == 2 ? 3U : 7U) ||
      !compactReference(pairs, index, tag, bits)) return false;
  word = (uint8_t)index; return true;
}
static bool ref16(unsigned pairs, unsigned index, unsigned tag, uint16_t &word) {
  if (!wideReference(pairs, index, tag)) return false;
  word = (uint16_t)((tag << 13) | index); return true;
}
static bool spare(int pairs, int m, int h, bool solidOnly) {
  if (pairs < 0 || pairs > 255 || m < 1 || m > 15 || h < 1 || h > 8) return false;
  if (solidOnly) return h == 8 && pairs + m - 1 < 255;
  return pairs + (m - 1) * 8 + h - 1 < 255;
}
// cutoff 0 = no match, 1 = uniform solid, 2 = partial uniform, 3 = variable columns.
struct Shape { uint8_t units = 0, cutoff = 0, material = 0, height = 0; }; // units of 60 B
static Shape describe(const SubChunk &sc) {
  if (sc.hi) return {6, 0, 0, 0};
  unsigned ids = 0;
  for (int j = 0; j < 128; ++j) {
    const unsigned v = sc.plane[j];
    for (int k = 0; k < 4; ++k) ids |= 1U << sc.pal[(v >> (2 * k)) & 3U];
  }
  const int kinds = __builtin_popcount(ids);
  Shape s = {(uint8_t)(kinds <= 2 ? 2 : 4), 0, 0, 0};
  const unsigned solids = ids & ~1U;
  if (__builtin_popcount(solids) != 1) return s;
  s.material = (uint8_t)__builtin_ctz(solids);
  int first = -1; bool same = true;
  for (int i = 0; i < 64; ++i) {
    const unsigned mask = sc.vertical_mask[i];
    if (mask & (mask + 1U)) return s; // a hole or overhang
    const int height = __builtin_popcount(mask);
    if (first < 0) first = height;
    else if (height != first) same = false;
  }
  if (same && first > 0) { s.cutoff = first == 8 ? 1 : 2; s.height = (uint8_t)first; }
  else if (!same) s.cutoff = 3;
  return s;
}
static int desired(const Mode &m, Shape s, int originalPairs, const Palette &palette) {
  if (!s.units) return 0;
  bool inlineHit = false;
  if (s.cutoff == 1 || s.cutoff == 2) {
    if (m.layout == Layout::Spare || m.layout == Layout::SolidSpare)
      inlineHit = spare(originalPairs, s.material, s.height, m.layout == Layout::SolidSpare);
    else if (m.layout == Layout::Wide) { uint16_t w; inlineHit = encodeWide(s.material, s.height, w); }
    else if (m.layout == Layout::Compact2 || m.layout == Layout::Compact3) {
      uint8_t w; inlineHit = encode8(m.code, palette, s.material, s.height, w);
    }
  }
  if (inlineHit) return 0;
  const bool quarters = m.layout == Layout::Compact3 || m.layout == Layout::Wide;
  if (quarters && s.cutoff) return 1;
  if (m.layout == Layout::Current || m.layout == Layout::Spare || m.layout == Layout::SolidSpare)
    return s.units == 2 ? 4 : s.units;
  return s.units;
}
static int metadata(const Mode &m, int cols) {
  const int n = cols * cols * 4;
  if (m.layout == Layout::Wide) return n; // second index byte
  const int bits = m.layout == Layout::Compact2 ? 2 : m.layout == Layout::Compact3 ? 3 : 0;
  return (n * bits + 7) / 8 + (m.code == Code::Palette5 ? 32 : 0);
}
// Four 60 B quarters per 240 B pair. Allocation is atomic and reserves whole
// pairs for edits. The extra packed nibble per pair models quarter bookkeeping.
struct Pool {
  std::vector<uint8_t> masks;
  int freePairs = 0, used = 0, peak = 0;
  explicit Pool(int pairs) : masks((size_t)pairs, 0), freePairs(pairs) {}
  bool takePart(int units, int reserve, int &pos) {
    const int mask = (1 << units) - 1;
    for (int pass = 0; pass < 2; ++pass) for (size_t p = 0; p < masks.size(); ++p) {
      const unsigned old = masks[p];
      if ((old == 0) != (pass == 1)) continue;
      if (!old && freePairs <= reserve) continue;
      for (int side = 0; side < 4; side += units) {
        if (side + units > 4 || (old & (mask << side))) continue;
        masks[p] = (uint8_t)(old | (mask << side));
        if (!old) --freePairs;
        used += units; peak = std::max(peak, used); pos = (int)p * 4 + side; return true;
      }
    }
    return false;
  }
  void dropPart(int pos, int units) {
    if (pos < 0) return;
    const int pair = pos / 4, side = pos % 4;
    const int mask = ((1 << units) - 1) << side;
    INLINE8_CHECK((masks[pair] & mask) == mask);
    masks[pair] &= (uint8_t)~mask; used -= units;
    if (!masks[pair]) ++freePairs;
  }
  bool take(int units, int reserve, int &base, int &extra) {
    base = extra = -1;
    if (!units) return true;
    if (units != 6) return takePart(units, reserve, base);
    if (!takePart(4, reserve, base)) return false;
    if (takePart(2, reserve, extra)) return true;
    dropPart(base, 4); base = -1; return false;
  }
  void drop(int units, int base, int extra) {
    if (units == 6) { dropPart(extra, 2); dropPart(base, 4); }
    else if (units) dropPart(base, units);
  }
};
struct Stats {
  double ideal = 0, used = 0, frames = 0, samples = 0, missing = 0, attempts = 0, promotions = 0;
  uint64_t capacity = 0, fragmentation = 0, reserve = 0;
  int peak = 0, meta = 0, pairs = 0;
};
struct Entry { int units = 0, base = -1, extra = -1; uint32_t seen = 0; bool valid = true, owned = false; };
struct Cell { uint64_t key; Shape shape; };
struct Model {
  const Mode &mode; int original; Palette palette; Pool pool; Stats stats;
  std::unordered_map<uint64_t, Entry> entries;
  uint32_t frame = 0;
  static int capacity(const Mode &m, int cols, int slots) {
    const bool quarters = m.layout == Layout::Compact3 || m.layout == Layout::Wide;
    int p = slots, meta = metadata(m, cols);
    while (p > 0 && 240 * p + meta + (quarters ? (p + 1) / 2 : 0) > 240 * slots) --p;
    return p;
  }
  Model(const Mode &m, int cols, int slots) : mode(m), original(slots), pool(capacity(m, cols, slots)) {
    const bool quarters = m.layout == Layout::Compact3 || m.layout == Layout::Wide;
    stats.pairs = (int)pool.masks.size();
    stats.meta = metadata(m, cols) + (quarters ? (stats.pairs + 1) / 2 : 0);
  }
  void sample(const std::vector<Cell> &cells) {
    ++frame; ++stats.samples;
    for (const auto &c : cells) { auto it = entries.find(c.key); if (it != entries.end()) it->second.seen = frame; }
    for (auto it = entries.begin(); it != entries.end();) {
      if (it->second.seen != frame) { auto &e = it->second; pool.drop(e.units, e.base, e.extra); it = entries.erase(it); }
      else ++it;
    }
    for (const auto &c : cells) {
      const int want = desired(mode, c.shape, original, palette);
      stats.ideal += want; stats.frames += 1;
      Entry &e = entries[c.key]; e.seen = frame;
      if (e.units == want) { e.valid = true; e.owned = true; continue; }
      int base, extra;
      if (e.owned && want > e.units) stats.attempts += 1;
      if (pool.take(want, 4, base, extra)) {
        if (e.owned && want > e.units) stats.promotions += 1;
        pool.drop(e.units, e.base, e.extra);
        e = {want, base, extra, frame, true, true};
      } else {
        e.valid = false;
        int b, x;
        // Probe without reserve, then roll back, without charging the diagnostic peak.
        const int peak = pool.peak;
        if (pool.take(want, 0, b, x)) { pool.drop(want, b, x); ++stats.reserve; }
        else if (4 * (int)pool.masks.size() - pool.used >= want) ++stats.fragmentation;
        else ++stats.capacity;
        pool.peak = peak;
      }
      if (!e.valid) stats.missing += 1;
    }
    stats.used += pool.used;
    stats.peak = std::max(stats.peak, pool.peak);
  }
};
struct Count {
  uint64_t air = 0, data = 0, binary = 0, solid = 0, partial = 0, column = 0;
  uint64_t byMaterial[3][BLOCK_COUNT] = {};
};
struct Cache { bool valid = false; SubChunk snapshot = {}; Shape shape; };
static std::vector<Cache> cache;
static std::vector<Cell> cells;
static Count counts, total;
static Stats totals[M];
static std::vector<Model> models;
static void add(Count &a, const Count &b) {
  a.air += b.air; a.data += b.data; a.binary += b.binary; a.solid += b.solid;
  a.partial += b.partial; a.column += b.column;
  for (int k = 0; k < 3; ++k) for (int i = 0; i < BLOCK_COUNT; ++i) a.byMaterial[k][i] += b.byMaterial[k][i];
}
static void sample() {
  cells.clear();
  for (int z = 0; z < active_cols_xz; ++z) for (int x = 0; x < active_cols_xz; ++x) {
    const ChunkColumn &col = getRingColumn(x, z);
    for (int y = 0; y < active_sub_y; ++y) {
      const auto r = chunkSubChunkResidency(col, y);
      if (r == SUBCHUNK_RESIDENT_EMPTY) { ++counts.air; continue; }
      if (r != SUBCHUNK_RESIDENT_DATA || !((col.nonempty_mask >> y) & 1U)) continue;
      const PoolSlot slot = col.slot_idx[y]; const SubChunk &sc = subchunk_pool[slot];
      Cache &c = cache[slot];
      if (!c.valid || memcmp(&c.snapshot, &sc, sizeof sc)) {
        c.snapshot = sc; c.shape = describe(sc); c.valid = true;
      }
      const Shape s = c.shape;
      ++counts.data;
      if (s.units == 2) ++counts.binary;
      if (s.cutoff) {
        ++counts.byMaterial[s.cutoff - 1][s.material];
        if (s.cutoff == 1) ++counts.solid;
        else if (s.cutoff == 2) ++counts.partial;
        else ++counts.column;
      }
      const uint64_t key = chunkKey(floorDiv8(stream_offset_x) + x, y, floorDiv8(stream_offset_z) + z);
      cells.push_back({key, s});
    }
  }
  for (int i = 0; i < M; ++i) models[i].sample(cells);
}

static void merge(Stats &a, const Stats &b) {
  a.ideal += b.ideal; a.used += b.used; a.frames += b.frames; a.samples += b.samples;
  a.missing += b.missing; a.attempts += b.attempts; a.promotions += b.promotions;
  a.capacity += b.capacity; a.fragmentation += b.fragmentation; a.reserve += b.reserve;
  a.peak = std::max(a.peak, b.peak); a.meta = b.meta; a.pairs = b.pairs;
}
static void printCount(const char *name, const Count &c) {
  std::fprintf(stderr, "[INLINE8] %s air=%llu data=%llu binary=%llu solid=%llu partial=%llu column-only=%llu",
    name, (unsigned long long)c.air, (unsigned long long)c.data, (unsigned long long)c.binary,
    (unsigned long long)c.solid, (unsigned long long)c.partial, (unsigned long long)c.column);
  for (int k = 0; k < 3; ++k) {
    std::fprintf(stderr, " %s-ids", k == 0 ? "solid" : k == 1 ? "partial" : "column");
    for (int m = 1; m < BLOCK_COUNT; ++m) if (c.byMaterial[k][m])
      std::fprintf(stderr, " id%d=%llu", m, (unsigned long long)c.byMaterial[k][m]);
  }
  std::fprintf(stderr, "\n");
}
static void survey(int slots, int cols) {
  std::fprintf(stderr, "[INLINE8] %dx%d, %d pairs, reserve 4, all presets, seeds 1 and 42\n", cols, cols, slots);
  total = Count{};
  for (auto &s : totals) s = Stats{};
  g_policySample = sample;
  for (unsigned preset = 0; preset < PRESET_COUNT; ++preset) {
    Count perPreset;
    for (uint32_t seed : {1u, 42u}) {
      counts = Count{}; cache.assign((size_t)slots, Cache{});
      models.clear(); models.reserve(M);
      for (const auto &m : modes) models.emplace_back(m, cols, slots);
      Scene dummy;
      if (!runPath((int)preset, seed, slots, cols, dummy)) {
        std::fprintf(stderr, "[INLINE8] world failed preset=%u seed=%u\n", preset, seed);
        std::abort();
      }
      add(perPreset, counts);
      for (int i = 0; i < M; ++i) merge(totals[i], models[i].stats);
    }
    printCount(terrainName(preset), perPreset); add(total, perPreset);
  }
  g_policySample = nullptr;
  printCount("all", total);
  std::fprintf(stderr, "[INLINE8] cutoff coverage of exact binary candidates: solid %.3f%%, partial %.3f%%, column-only %.3f%%\n",
    total.binary ? 100.0 * total.solid / total.binary : 0,
    total.binary ? 100.0 * total.partial / total.binary : 0,
    total.binary ? 100.0 * total.column / total.binary : 0);
  for (int i = 0; i < M; ++i) {
    const Stats &s = totals[i];
    const double d = s.frames ? s.frames : 1, frames = s.samples ? s.samples : 1;
    std::fprintf(stderr, "[INLINE8] %-15s pairs=%d metadata=%d B ideal=%.3f actual=%.3f net=%.3f units/100 "
      "peak=%d B+%d B missing=%.0f attempts=%.0f promotions=%.0f refused cap/frag/res=%llu/%llu/%llu\n",
      modes[i].name, s.pairs, s.meta, 50 * s.ideal / d, 50 * s.used / d,
      100 * (60 * s.used + s.meta * frames) / (120 * d), 60 * s.peak, s.meta, s.missing,
      s.attempts, s.promotions, (unsigned long long)s.capacity, (unsigned long long)s.fragmentation,
      (unsigned long long)s.reserve);
  }
}
struct Column {
  uint8_t heights[32], y4[4], y2[16], l3, ySummary, pal[2], reserved[4];
};
static_assert(sizeof(Column) == 60, "column cutoff uses one quarter");
static bool encodeColumn(const SubChunk &sc, Column &out) {
  const Shape s = describe(sc);
  if (!s.cutoff) return false;
  Column c = {}; c.pal[1] = s.material;
  memcpy(c.y4, sc.y4, 4); memcpy(c.y2, sc.y2, 16); c.l3 = sc.l3; c.ySummary = sc.y_summary;
  for (int i = 0; i < 64; ++i) {
    const unsigned mask = sc.vertical_mask[i];
    if (mask & (mask + 1)) return false;
    const unsigned h = __builtin_popcount(mask);
    c.heights[i >> 1] |= (uint8_t)(h << ((i & 1) * 4));
  }
  out = c; return true;
}
static bool decodeColumn(const Column &c, uint8_t raw[256]) {
  if (!c.pal[1] || c.pal[0] || c.pal[1] >= BLOCK_COUNT) return false;
  for (int i = 0; i < 64; ++i) if (((c.heights[i >> 1] >> ((i & 1) * 4)) & 15) > 8) return false;
  memset(raw, 0, 256);
  for (int y = 0; y < 8; ++y) for (int z = 0; z < 8; ++z) for (int x = 0; x < 8; ++x) {
    const int col = z * 8 + x, h = (c.heights[col >> 1] >> ((col & 1) * 4)) & 15;
    const int i = (y << 6) | (z << 3) | x;
    if (y < h) raw[i >> 1] |= (uint8_t)(c.pal[1] << ((i & 1) * 4));
  }
  SubChunk sc = {}; subchunkRebuildPyramidRaw(&sc, raw);
  return !memcmp(sc.y4, c.y4, 4) && !memcmp(sc.y2, c.y2, 16) && sc.l3 == c.l3 && sc.y_summary == c.ySummary;
}
static bool packedFromRaw(SubChunk &sc, const uint8_t raw[256]) {
  uint8_t pal[4] = {};
  if (rawKinds(raw, pal) > 4) return false;
  sc = SubChunk{}; memcpy(sc.pal, pal, 4);
  for (int i = 0; i < 512; ++i) {
    const uint8_t b = rawVoxelAt(raw, i); unsigned k = 0;
    while (pal[k] != b) ++k;
    sc.plane[i >> 2] |= (uint8_t)(k << ((i & 3) * 2));
  }
  subchunkRebuildPyramidRaw(&sc, raw); return true;
}
static void checks() {
  Palette p;
  for (int m = 1; m <= 255; ++m) for (int h = 1; h <= 8; ++h) {
    uint16_t w; int dm, dh; INLINE8_CHECK(encodeWide(m, h, w) && decodeWide(w, dm, dh) && dm == m && dh == h);
    for (Code code : {Code::Direct4, Code::Direct5, Code::Palette5}) {
      uint8_t b; const bool ok = encode8(code, p, m, h, b);
      const int max = code == Code::Direct4 ? 15 : 31 + (code == Code::Palette5);
      INLINE8_CHECK(ok == (m <= max));
      if (ok) INLINE8_CHECK(decode8(code, p, b, dm, dh) && dm == m && dh == h);
    }
  }
  int m, h; uint8_t b; uint16_t w;
  INLINE8_CHECK(!decode8(Code::Direct4, p, 0xff, m, h));
  INLINE8_CHECK(decode8(Code::Direct5, p, 0xff, m, h) && m == 31 && h == 8);
  INLINE8_CHECK(decode8(Code::Palette5, p, 0xff, m, h) && m == 32 && h == 8);
  p.ids[31] = 255; INLINE8_CHECK(encode8(Code::Palette5, p, 255, 8, b) && b == 0xff);
  INLINE8_CHECK(decode8(Code::Palette5, p, b, m, h) && m == 255);
  INLINE8_CHECK(!encode8(Code::Palette5, p, 32, 1, b));
  INLINE8_CHECK(!encode8(Code::Direct5, p, 32, 1, b) && !encodeWide(0, 1, w));
  INLINE8_CHECK(!decodeWide(0xffff, m, h) && !decodeWide(0xe000, m, h) && !decodeWide(0xe801, m, h));
  INLINE8_CHECK(compactReference(252, 251, 3, 2) && !compactReference(252, 252, 0, 2));
  INLINE8_CHECK(compactReference(255, 254, 7, 3) && !compactReference(255, 255, 0, 3));
  INLINE8_CHECK(!compactReference(256, 0, 0, 2));
  INLINE8_CHECK(wideReference(256, 255, 6) && wideReference(8192, 8191, 6) && !wideReference(8193, 0, 0));
  for (unsigned pairs : {252u, 255u}) for (unsigned index = 0; index < pairs; ++index)
    for (unsigned tag = 0; tag < 3; ++tag) {
      uint8_t word; INLINE8_CHECK(ref8(pairs, index, tag, 2, word) && word == index);
    }
  for (unsigned tag = 0; tag < 7; ++tag) for (unsigned index = 0; index < 8192; ++index) {
    uint16_t word; INLINE8_CHECK(ref16(8192, index, tag, word));
    INLINE8_CHECK((word >> 13) == tag && (word & 8191) == index && word != 0xffff);
  }
  uint8_t ref; uint16_t refWide;
  INLINE8_CHECK(!ref8(256, 0, 0, 2, ref) && !ref8(255, 255, 0, 2, ref));
  INLINE8_CHECK(!ref8(255, 0, 3, 2, ref) && !ref16(8193, 0, 0, refWide));
  INLINE8_CHECK(!ref16(8192, 0, 7, refWide));
  INLINE8_CHECK(spare(135, 15, 8, false) && !spare(136, 15, 8, false));
  INLINE8_CHECK(spare(240, 15, 8, true) && !spare(241, 15, 8, true));
  INLINE8_CHECK(spare(212, 6, 3, false) && !spare(212, 6, 4, false));
  for (int material = 1; material < BLOCK_COUNT; ++material) for (int variant = 0; variant < 10; ++variant) {
    RawSubChunk raw = {};
    for (int z = 0; z < 8; ++z) for (int x = 0; x < 8; ++x) {
      const int height = variant == 9 ? (x + z) % 9 : variant;
      for (int y = 0; y < height && y < 8; ++y) subchunkSetVoxelRaw(&raw, x, y, z, (uint8_t)material);
    }
    SubChunk sc; INLINE8_CHECK(packedFromRaw(sc, raw.voxels));
    Column c; const bool ok = encodeColumn(sc, c);
    INLINE8_CHECK(ok == (variant != 0));
    if (ok) {
      uint8_t back[256]; INLINE8_CHECK(decodeColumn(c, back) && !memcmp(back, raw.voxels, 256));
      Column bad = c; bad.heights[0] = 0x99; INLINE8_CHECK(!decodeColumn(bad, back));
      bad = c; bad.ySummary ^= 1; INLINE8_CHECK(!decodeColumn(bad, back));
    }
  }
  RawSubChunk hole = {};
  for (int y = 0; y < 8; ++y) for (int z = 0; z < 8; ++z) for (int x = 0; x < 8; ++x)
    subchunkSetVoxelRaw(&hole, x, y, z, BLOCK_STONE);
  subchunkSetVoxelRaw(&hole, 2, 3, 2, BLOCK_AIR);
  SubChunk sc; INLINE8_CHECK(packedFromRaw(sc, hole.voxels) && !describe(sc).cutoff);
  subchunkSetVoxelRaw(&hole, 2, 3, 2, BLOCK_DIRT);
  INLINE8_CHECK(packedFromRaw(sc, hole.voxels) && !describe(sc).cutoff);
  Pool pool(3); int a, e, b0, e0;
  INLINE8_CHECK(pool.take(1, 0, a, e) && pool.take(1, 0, b0, e0));
  pool.drop(1, a, e); pool.drop(1, b0, e0);
  INLINE8_CHECK(pool.freePairs == 3 && pool.used == 0);
  INLINE8_CHECK(!pool.take(6, 3, a, e) && pool.freePairs == 3 && pool.used == 0);
  std::fprintf(stderr, "[INLINE8] codec, sentinel, width, cutoff and allocation checks passed\n");
}
static volatile uint32_t benchSink;
template<class F> static void timing(const char *name, int iterations, F fn) {
  const auto start = std::chrono::steady_clock::now();
  uint32_t sum = 0;
  for (int i = 0; i < iterations; ++i) sum += fn((unsigned)i);
  benchSink = sum;
  const double ns = std::chrono::duration<double, std::nano>(std::chrono::steady_clock::now() - start).count();
  std::fprintf(stderr, "[INLINE8 BENCH] %-24s %.2f ns/op checksum=%u\n", name, ns / iterations, sum);
}
static void bench() {
  constexpr unsigned N = 256;
  std::array<SubChunk, N> chunks;
  std::array<Column, N> columns;
  std::array<uint8_t, N> direct4, direct5, pal;
  std::array<uint16_t, N> wide;
  Palette p;
  for (unsigned i = 0; i < N; ++i) {
    RawSubChunk raw = {};
    const int material = 1 + i % 15, height = 1 + (i / 15) % 8;
    for (int y = 0; y < height; ++y) for (int z = 0; z < 8; ++z) for (int x = 0; x < 8; ++x)
      subchunkSetVoxelRaw(&raw, x, y, z, (uint8_t)material);
    INLINE8_CHECK(packedFromRaw(chunks[i], raw.voxels) && encodeColumn(chunks[i], columns[i]));
    INLINE8_CHECK(encode8(Code::Direct4, p, material, height, direct4[i]));
    INLINE8_CHECK(encode8(Code::Direct5, p, material, height, direct5[i]));
    INLINE8_CHECK(encode8(Code::Palette5, p, material, height, pal[i]));
    INLINE8_CHECK(encodeWide(material, height, wide[i]));
  }
  const int reads = 2000000;
  timing("packed voxel lookup", reads, [&](unsigned i) {
    const unsigned n = (i * 73u) & 255u;
    return (unsigned)subchunkGetVoxel(&chunks[n], (i >> 3) & 7, (i >> 6) & 7, (i >> 9) & 7);
  });
  timing("4+4 voxel lookup", reads, [&](unsigned i) {
    const unsigned w = direct4[(i * 73u) & 255u];
    return (i >> 6 & 7) < (w & 15) ? w >> 4 : 0u;
  });
  timing("5+3 voxel lookup", reads, [&](unsigned i) {
    const unsigned w = direct5[(i * 73u) & 255u];
    return (i >> 6 & 7) <= (w & 7) ? w >> 3 : 0u;
  });
  timing("palette voxel lookup", reads, [&](unsigned i) {
    const unsigned w = pal[(i * 73u) & 255u];
    return (i >> 6 & 7) <= (w & 7) ? (unsigned)p.ids[w >> 3] : 0u;
  });
  timing("wide voxel lookup", reads, [&](unsigned i) {
    const unsigned w = wide[(i * 73u) & 255u];
    return (i >> 6 & 7) <= ((w >> 8) & 7) ? w & 255 : 0u;
  });
  timing("column voxel lookup", reads, [&](unsigned i) {
    const Column &c = columns[(i * 73u) & 255u];
    const unsigned col = ((i >> 9) & 7) * 8 + ((i >> 3) & 7);
    const unsigned h = (c.heights[col >> 1] >> ((col & 1) * 4)) & 15;
    return ((i >> 6) & 7) < h ? (unsigned)c.pal[1] : 0u;
  });
  timing("4+4 encode cutoff", reads, [&](unsigned i) {
    uint8_t w = 0; encode8(Code::Direct4, p, 1 + i % 15, 1 + (i / 15) % 8, w); return w;
  });
  timing("5+3 encode cutoff", reads, [&](unsigned i) {
    uint8_t w = 0; encode8(Code::Direct5, p, 1 + i % 15, 1 + (i / 15) % 8, w); return w;
  });
  timing("palette encode cutoff", reads, [&](unsigned i) {
    uint8_t w = 0; encode8(Code::Palette5, p, 1 + i % 15, 1 + (i / 15) % 8, w); return w;
  });
  timing("classify + column encode", 10000, [&](unsigned i) {
    Column c = {}; const bool ok = encodeColumn(chunks[(i * 73u) & 255u], c); return (unsigned)ok + c.heights[0];
  });
  // A single dug voxel breaks a slab. Include materialization and rebuilding
  // the packed replacement in both paths.
  timing("packed edit + rebuild", 10000, [&](unsigned i) {
    const SubChunk &src = chunks[(i * 73u) & 255u];
    RawSubChunk raw = {};
    for (int y = 0; y < 8; ++y) for (int z = 0; z < 8; ++z) for (int x = 0; x < 8; ++x)
      subchunkSetVoxelRaw(&raw, x, y, z, subchunkGetVoxel(&src, x, y, z));
    subchunkSetVoxelRaw(&raw, 2, 0, 2, BLOCK_AIR);
    SubChunk dst = {}; const bool ok = packedFromRaw(dst, raw.voxels);
    return (unsigned)ok + dst.y_summary;
  });
  timing("inline dig + promote", 10000, [&](unsigned i) {
    const unsigned w = direct5[(i * 73u) & 255u];
    const unsigned m = w >> 3, h = 1 + (w & 7);
    RawSubChunk raw = {};
    for (unsigned y = 0; y < h; ++y) for (int z = 0; z < 8; ++z) for (int x = 0; x < 8; ++x)
      subchunkSetVoxelRaw(&raw, x, y, z, (uint8_t)m);
    subchunkSetVoxelRaw(&raw, 2, 0, 2, BLOCK_AIR);
    SubChunk dst = {}; const bool ok = packedFromRaw(dst, raw.voxels);
    return (unsigned)ok + dst.y_summary;
  });
}
static void savedCheck() {
  Scene s; if (!newWorld(0, 1, 76, 9)) std::abort();
  RawSubChunk raw = {};
  for (int y = 0; y < 5; ++y) for (int z = 0; z < 8; ++z) for (int x = 0; x < 8; ++x)
    subchunkSetVoxelRaw(&raw, x, y, z, BLOCK_STONE);
  char path[64]; regionstore::path(path, sizeof path, cfg.world_slot, 1, 0);
  const unsigned key = regionstore::key(1, 0, 0);
  INLINE8_CHECK(regionstore::append(path, key, raw.voxels));
  RawSubChunk back = {}; INLINE8_CHECK(regionstore::scan(path, key, back.voxels) == 1);
  SubChunk sc; INLINE8_CHECK(packedFromRaw(sc, back.voxels) && describe(sc).cutoff == 2);
  subchunkSetVoxelRaw(&back, 3, 2, 3, BLOCK_AIR);
  INLINE8_CHECK(regionstore::append(path, key, back.voxels));
  RawSubChunk edited = {}; INLINE8_CHECK(regionstore::scan(path, key, edited.voxels) == 1);
  INLINE8_CHECK(packedFromRaw(sc, edited.voxels) && !describe(sc).cutoff);
  std::fprintf(stderr, "[INLINE8] saved slab and tunnel readback passed\n");
}
} // namespace inline8
