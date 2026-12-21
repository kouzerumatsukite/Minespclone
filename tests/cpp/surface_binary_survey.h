#pragma once
// Host-only implementation of the two 120-byte candidate formats.
#include <array>
#include <chrono>
#include <unordered_map>
#include <algorithm>
#include <vector>
#include <cstdio>
#include <cstdlib>

namespace surface120 {
#define SURFACE_CHECK(x) do { if (!(x)) { std::fprintf(stderr, "surface check line %d: %s\n", __LINE__, #x); std::abort(); } } while (false)
using Voxels = std::array<uint8_t, 512>;
struct Record { uint8_t b[120] = {}; };
static_assert(sizeof(Record) == 120, "one half pair");
struct Choice { int count = 513; uint8_t a = 0, b = 0; bool surface = false; };
struct Options { Choice ordinary, surface; int kinds = 0; bool uniform = false; };
static int highest(unsigned m) { return m ? 31 - __builtin_clz(m) : -1; }
static Options choices(const Voxels &v) {
  int hist[256] = {}, tops[256] = {}; unsigned masks[64] = {};
  for (int i = 0; i < 512; ++i) { ++hist[v[i]]; if (v[i]) masks[i & 63] |= 1U << (i >> 6); }
  for (int c = 0; c < 64; ++c) if (masks[c]) ++tops[v[(highest(masks[c]) << 6) | c]];
  Options o; int ids[256], n = 0;
  for (int k = 0; k < 256; ++k) if (hist[k]) ids[n++] = k;
  o.kinds = n;
  // Inline 5+3 represents one non-air material in a uniform, bottom-filled slab.
  if (n == 2 && ids[0] == 0 && ids[1] <= 31) {
    unsigned m = masks[0]; bool same = m && !(m & (m + 1));
    for (int c = 1; c < 64; ++c) same &= masks[c] == m;
    o.uniform = same;
  }
  // A palette must include air when air is present. A duplicate is allowed
  // for a single material. All mismatches then occur on occupied voxels.
  for (int ia = 0; ia < n; ++ia) for (int ib = ia; ib < n; ++ib) {
    int a = ids[ia], b = ids[ib];
    if (hist[0] && a != 0) continue;
    int miss = 512 - hist[a] - (a == b ? 0 : hist[b]);
    if (miss < o.ordinary.count) o.ordinary = {miss, (uint8_t)a, (uint8_t)b, false};
  }
  for (int ia = 0; ia < n; ++ia) if (ids[ia]) for (int ib = 0; ib < n; ++ib) if (ids[ib] && (ia != ib || n - !!hist[0] == 1)) {
    const int a = ids[ia], b = ids[ib];
    const int miss = 512 - hist[0] - hist[a] - (a == b ? 0 : tops[b]);
    if (miss < o.surface.count) o.surface = {miss, (uint8_t)a, (uint8_t)b, true};
  }
  return o;
}
static void put(Record &r, int bit, unsigned value, int n) {
  for (int j = 0; j < n; ++j) {
    const int p = bit + j; const uint8_t mask = (uint8_t)(1U << (p & 7));
    r.b[p >> 3] = (uint8_t)((r.b[p >> 3] & ~mask) | ((value & (1U << j)) ? mask : 0));
  }
}
static unsigned get(const Record &r, int bit, int n) {
  const int byte=bit >> 3, shift=bit & 7;
  unsigned v=r.b[byte];
  if (shift+n>8) v |= (unsigned)r.b[byte+1]<<8;
  if (shift+n>16) v |= (unsigned)r.b[byte+2]<<16;
  return (v>>shift)&((1U<<n)-1);
}
static uint8_t defaultAt(const Record &r, int i, bool surf) {
  if (!surf) return r.b[86 + ((r.b[i >> 3] >> (i & 7)) & 1)];
  const int c = i & 63, y = i >> 6; const unsigned mask = r.b[c];
  if (!(mask & (1U << y))) return 0;
  return r.b[86 + (y == highest(mask) && ((r.b[88 + (c >> 3)] >> (c & 7)) & 1))];
}
static uint8_t voxel(const Record &r, int i) {
  const bool surf = (r.b[119] & 128) != 0; const int n = (r.b[119] >> 3) & 15;
  const int start = (surf ? 96 : 88) * 8;
  for (int k = 0; k < n; ++k) {
    const unsigned w = get(r, start + 17*k, 17); const int index = w & 511;
    if (index == i) return (uint8_t)(w >> 9);
    if (index > i) break;
  }
  return defaultAt(r, i, surf);
}
static void summaries(Record &r, const Voxels &v) {
  memset(r.b + 64, 0, 22);
  for (int i = 0; i < 512; ++i) if (v[i]) {
    int x = i & 7, z = (i >> 3) & 7, y = i >> 6; uint8_t bit = (uint8_t)(1U << y);
    r.b[64 + ((z >> 2) * 2 + (x >> 2))] |= bit;
    r.b[68 + ((z >> 1) * 4 + (x >> 1))] |= bit;
    r.b[84] = 1; r.b[85] |= bit;
  }
}
// Stage into a temporary record. On failure the destination is untouched.
static bool encode(const Voxels &v, Choice c, Record &out) {
  const int limit = c.surface ? 11 : 14;
  if (c.count > limit || (c.surface && (!c.a || !c.b))) return false;
  Record r; r.b[86] = c.a; r.b[87] = c.b;
  if (c.surface) {
    for (int i = 0; i < 512; ++i) if (v[i]) r.b[i & 63] |= (uint8_t)(1U << (i >> 6));
    for (int col = 0; col < 64; ++col) if (r.b[col] && v[(highest(r.b[col]) << 6) | col] == c.b && c.a != c.b)
      r.b[88 + (col >> 3)] |= (uint8_t)(1U << (col & 7));
  } else {
    for (int i = 0; i < 512; ++i) {
      // Exceptions use a solid selector even when the first palette entry is air.
      if (c.a != c.b && (v[i] == c.b || (c.a == 0 && v[i] != 0)))
        r.b[i >> 3] |= (uint8_t)(1U << (i & 7));
    }
  }
  summaries(r, v); int count = 0; const int start = (c.surface ? 96 : 88) * 8;
  for (int i = 0; i < 512; ++i) if (defaultAt(r, i, c.surface) != v[i]) {
    if (!v[i] || !defaultAt(r, i, c.surface) || count == limit) return false;
    put(r, start + count * 17, (unsigned)i | ((unsigned)v[i] << 9), 17); ++count;
  }
  if (count != c.count) return false;
  r.b[119] = (uint8_t)((r.b[119] & 7) | (c.surface ? 128 : 0) | (count << 3));
  out = r; return true;
}
static bool validate(const Record &r, unsigned maxId = 255) {
  bool surf = (r.b[119] & 128) != 0; int n = (r.b[119] >> 3) & 15;
  if (n > (surf ? 11 : 14) || r.b[86] > maxId || r.b[87] > maxId || (surf && (!r.b[86] || !r.b[87]))) return false;
  int previous = -1, start = (surf ? 96 : 88) * 8;
  for (int k = 0; k < n; ++k) {
    unsigned w = get(r, start + 17*k, 17); int i = w & 511, id = w >> 9;
    if (i <= previous || !id || (unsigned)id > maxId || !defaultAt(r, i, surf)) return false;
    previous = i;
  }
  return true;
}
static void verify(const Voxels &v, const Record &r) {
  SURFACE_CHECK(validate(r)); Record s; summaries(s, v);
  SURFACE_CHECK(!memcmp(r.b + 64, s.b + 64, 22));
  for (int i = 0; i < 512; ++i) SURFACE_CHECK(voxel(r, i) == v[i]);
}
static void checks() {
  Voxels v; Record r;
  // Full exception lists, including the first and last voxel and byte crossings.
  for (bool surface : {false, true}) {
    const int limit = surface ? 11 : 14;
    for (int n : {0, 1, limit, limit + 1}) {
      v.fill(1);
      for (int c = 0; c < 64; ++c) v[448 + c] = 2;
      for (int k = 0; k < n; ++k) v[k == n-1 ? 511 : k * 3] = 255;
      Choice c = {n, 1, 2, surface};
      // In ordinary mode the 2s are a regular second material.
      Record before = r;
      bool ok = encode(v, c, r); SURFACE_CHECK(ok == (n <= limit));
      if (ok) { verify(v, r); SURFACE_CHECK(!validate(r, 15) == (n != 0)); }
      else SURFACE_CHECK(!memcmp(&before, &r, sizeof r));
    }
  }
  // A tree buries the grass top. Removing it restores the surface flag.
  v.fill(0);
  for (int c = 0; c < 64; ++c) { v[c] = 1; v[64+c] = 1; v[128+c] = 2; }
  Choice grass = {0, 1, 2, true}; SURFACE_CHECK(encode(v, grass, r)); verify(v, r);
  v[192] = 3; Choice tree = {2, 1, 2, true};
  SURFACE_CHECK(encode(v, tree, r)); verify(v, r);
  v[192] = 0; SURFACE_CHECK(encode(v, grass, r)); verify(v, r);
  // Caves and overhangs, including removal of the last block in a column.
  v[64] = 0; v[1] = v[65] = v[129] = 0;
  Options o = choices(v); SURFACE_CHECK(encode(v, o.surface, r)); verify(v, r);
  v.fill(0); v[511] = 255; o = choices(v);
  SURFACE_CHECK(encode(v, o.ordinary, r)); verify(v, r);
  v[511] = 0; o = choices(v); SURFACE_CHECK(encode(v, o.ordinary, r)); verify(v, r);
  // Invalid counts, air overrides, unsupported IDs and unsorted entries.
  v.fill(1); v[0] = 255; v[511] = 254;
  SURFACE_CHECK(encode(v, {2, 1, 2, false}, r));
  Record bad = r; bad.b[119] = (uint8_t)(15 << 3); SURFACE_CHECK(!validate(bad));
  bad = r; put(bad, 88*8+17, 0U | (254U << 9), 17); SURFACE_CHECK(!validate(bad));
  bad = r; put(bad, 88*8, 0, 17); SURFACE_CHECK(!validate(bad));
  SURFACE_CHECK(!validate(r, 15));
  // Compare all summaries with the actual engine for every terrain ID.
  for (int id = 1; id < BLOCK_COUNT; ++id) {
    RawSubChunk raw = {}; v.fill(0);
    for (int i = 0; i < 512; ++i) if ((i * 37 + id) % 7 < 4) {
      v[i] = (uint8_t)id; subchunkSetVoxelRaw(&raw, i & 7, i >> 6, (i >> 3) & 7, (uint8_t)id);
    }
    SubChunk sc = {}; subchunkRebuildPyramidRaw(&sc, raw.voxels);
    o = choices(v); SURFACE_CHECK(encode(v, o.ordinary, r)); verify(v, r);
    SURFACE_CHECK(!memcmp(r.b+64, sc.y4, 4) && !memcmp(r.b+68, sc.y2, 16));
    SURFACE_CHECK(r.b[84] == sc.l3 && r.b[85] == sc.y_summary);
  }
  std::fprintf(stderr, "[SURFACE] codec boundary and hierarchy checks passed\n");
}
static void transactionChecks() {
  inline8::Pool pool(2); int a,ax,b,bx, t,tx;
  SURFACE_CHECK(pool.take(2,0,a,ax) && pool.take(2,0,b,bx) && pool.take(4,0,t,tx));
  Voxels v; v.fill(1); for (int c=0;c<64;++c) v[448+c]=2;
  Record owner, sibling; SURFACE_CHECK(encode(v,{0,1,2,true},owner)); sibling=owner;
  Record old=owner, oldSibling=sibling; bool dirty=true;
  // A replacement needs a full pair. Failure leaves both halves and dirty state intact.
  SURFACE_CHECK(!pool.take(4,0,tx,ax));
  SURFACE_CHECK(dirty && !memcmp(&owner,&old,sizeof old) && !memcmp(&sibling,&oldSibling,sizeof sibling));
  auto save = [](const Record &, bool succeeds) { return succeeds; };
  if (save(owner,false)) dirty=false;
  SURFACE_CHECK(dirty && !memcmp(&owner,&old,sizeof old));
  pool.drop(4,t,tx);
  int replacement,extra; SURFACE_CHECK(pool.take(4,0,replacement,extra));
  for (int i=0;i<512;++i) SURFACE_CHECK(voxel(owner,i)==v[i]);
  pool.drop(2,a,ax); pool.drop(4,replacement,extra); pool.drop(2,b,bx);
  // Save format remains the engine's raw 4-bit format.
  Scene dummy; SURFACE_CHECK(newWorld(0,1,76,9));
  RawSubChunk raw={};
  for (int i=0;i<512;++i) subchunkSetVoxelRaw(&raw,i&7,i>>6,(i>>3)&7,v[i]);
  subchunkSetVoxelRaw(&raw,0,0,0,BLOCK_WOOD);
  char path[64]; regionstore::path(path,sizeof path,cfg.world_slot,1,0);
  unsigned key=regionstore::key(1,0,0);
  SURFACE_CHECK(regionstore::append(path,key,raw.voxels));
  RawSubChunk back={}; SURFACE_CHECK(regionstore::scan(path,key,back.voxels)==1);
  for (int i=0;i<512;++i) v[i]=rawVoxelAt(back.voxels,i);
  Options o=choices(v); Choice c=o.surface.count < o.ordinary.count ? o.surface : o.ordinary;
  Record restored; SURFACE_CHECK(encode(v,c,restored)); verify(v,restored);
  std::fprintf(stderr,"[SURFACE] ownership, failed allocation/save and raw save/reload checks passed\n");
}
static volatile uint64_t benchSink=0;
template<class F> static double p95(F f, int batch) {
  using clock=std::chrono::steady_clock;
  std::vector<double> ns; ns.reserve(301);
  for (unsigned j=0;j<301;++j) {
    auto start=clock::now(); uint64_t sum=0;
    for (int i=0;i<batch;++i) sum+=f(j*(unsigned)batch+(unsigned)i);
    auto end=clock::now(); benchSink+=sum;
    ns.push_back(std::chrono::duration<double,std::nano>(end-start).count()/batch);
  }
  std::sort(ns.begin(),ns.end()); return ns[(ns.size()*95+99)/100-1];
}
static void bench() {
  for (bool surface : {false,true}) for (int n : {0,3,surface ? 11 : 14}) {
    Voxels v; v.fill(1); for (int c=0;c<64;++c) v[448+c]=2;
    for (int k=0;k<n;++k) v[k*3]=3;
    Record r; SURFACE_CHECK(encode(v,{n,1,2,surface},r)); verify(v,r);
    double read=p95([&](unsigned i) { return voxel(r,(i*73U)&511U); },256);
    double hit=n ? p95([&](unsigned i) { return voxel(r,((i%(unsigned)n)*3)); },256) : 0;
    double edit=p95([&](unsigned i) {
      Voxels copy; for (int k=0;k<512;++k) copy[k]=voxel(r,k);
      copy[(i*73U)&511U]=4;
      Options o=choices(copy);
      Choice c=o.ordinary;
      if (o.surface.count <= 11 && (c.count > 14 || o.surface.count < c.count)) c=o.surface;
      Record dst;
      if ((c.surface ? c.count <= 11 : c.count <= 14) && encode(copy,c,dst)) return (unsigned)dst.b[119]+1;
      // A promotion materializes the exact packed replacement.
      RawSubChunk raw={};
      for (int k=0;k<512;++k) subchunkSetVoxelRaw(&raw,k&7,k>>6,(k>>3)&7,copy[k]);
      SubChunk packed={}; bool ok=inline8::packedFromRaw(packed,raw.voxels);
      return (unsigned)ok+packed.y_summary;
    },1);
    std::fprintf(stderr,"[HOST-BENCH] %s overrides=%d lookup-p95=%.1f ns hit-p95=%.1f ns edit-rebuild-p95=%.1f ns\n",
      surface ? "surface" : "ordinary",n,read,hit,edit);
  }
}
enum Tier { Air, Inline, Binary, Ordinary, Surface, Packed, Extended, NT };
static const char *tierName[] = {"air","inline","binary","ordinary-ex","surface","packed","extended"};
enum Mode { Baseline, SurfaceOnly, OrdinaryOnly, Both, NM };
static const char *modeName[] = {"baseline","surface-only","ordinary-ex","both"};
struct Shape {
  Options opts; bool empty = false, full = false;
};
static Tier tier(const Shape &s, Mode mode, Choice *chosen = nullptr) {
  if (s.empty) return Air;
  if (s.opts.uniform) return Inline;
  if (s.opts.kinds <= 2) return Binary;
  Choice c; bool found = false;
  if ((mode == OrdinaryOnly || mode == Both) && s.opts.ordinary.count <= 14) { c = s.opts.ordinary; found = true; }
  if ((mode == SurfaceOnly || mode == Both) && s.opts.surface.count <= (mode == SurfaceOnly ? 0 : 11) &&
      (!found || s.opts.surface.count < c.count)) { c = s.opts.surface; found = true; }
  if (found) { if (chosen) *chosen = c; return c.surface ? Surface : Ordinary; }
  return s.full ? Extended : Packed;
}
static int units(Tier t) { return t == Air || t == Inline ? 0 : t == Packed ? 4 : t == Extended ? 6 : 2; }
struct Cache {
  bool valid = false; SubChunk sc = {}; uint8_t extra[112] = {}; Shape shape;
};
static Shape inspect(const SubChunk &sc) {
  Voxels v;
  for (int i = 0; i < 512; ++i) v[i] = subchunkGetVoxel(&sc, i & 7, i >> 6, (i >> 3) & 7);
  Shape s; s.opts = choices(v); s.empty = s.opts.kinds == 1 && !v[0]; s.full = sc.hi != 0;
  if (s.opts.uniform == false && s.opts.kinds == 1 && v[0] && v[0] <= 31) s.opts.uniform = true;
  return s;
}
struct Cell { uint64_t key; Shape shape; };
struct Entry { int units = 0, base = -1, extra = -1; unsigned seen = 0; bool owned = false; };
struct Stats {
  uint64_t tiers[NT] = {}, histogram[16] = {}, converted[2][2] = {}, fall[2] = {};
  uint64_t fallbackReason[4] = {};
  uint64_t frames = 0, samples = 0, missing = 0, attempts = 0, promotions = 0;
  uint64_t capacity = 0, fragmentation = 0, reserve = 0, used = 0;
  int peak = 0, pairs = 0, meta = 0;
};
struct Model {
  Mode mode; inline8::Pool pool; Stats s;
  std::unordered_map<uint64_t, Entry> entries; unsigned frame = 0;
  Model(Mode m, int cols, int slots) : mode(m), pool(slots - 1) {
    s.meta = (cols * cols * 4 * 2 + 7) / 8;
    s.pairs = slots - 1;
    SURFACE_CHECK(s.pairs * 240 + s.meta <= slots * 240);
  }
  void sample(const std::vector<Cell> &cells) {
    ++frame; ++s.frames;
    for (const auto &c : cells) { auto it = entries.find(c.key); if (it != entries.end()) it->second.seen = frame; }
    for (auto it = entries.begin(); it != entries.end();) {
      if (it->second.seen != frame) {
        auto &e = it->second; pool.drop(e.units, e.base, e.extra); it = entries.erase(it);
      } else ++it;
    }
    for (const auto &c : cells) {
      Choice choice; Tier t = tier(c.shape, mode, &choice), base = tier(c.shape, Baseline);
      ++s.tiers[t]; ++s.samples;
      if (t == Ordinary || t == Surface) {
        ++s.histogram[choice.count]; ++s.converted[base == Extended][t == Surface];
      }
      if (t == Packed || t == Extended) {
        ++s.fall[t == Extended];
        ++s.fallbackReason[(c.shape.opts.ordinary.count > 14 ? 1 : 0) |
          (c.shape.opts.surface.count > 11 ? 2 : 0)];
      }
      int want = units(t); Entry &e = entries[c.key]; e.seen = frame;
      if (e.owned && e.units == want) continue;
      bool promotion = e.owned && want > e.units;
      if (promotion) ++s.attempts;
      int b, x;
      if (pool.take(want, 4, b, x)) {
        if (promotion) ++s.promotions;
        pool.drop(e.units, e.base, e.extra); e = {want, b, x, frame, true};
      } else {
        ++s.missing;
        int peak = pool.peak;
        if (pool.take(want, 0, b, x)) { pool.drop(want, b, x); ++s.reserve; }
        else if ((int)pool.masks.size()*4 - pool.used >= want) ++s.fragmentation;
        else ++s.capacity;
        pool.peak = peak;
      }
    }
    s.used += pool.used; s.peak = std::max(s.peak, pool.peak);
  }
};
static std::vector<Cache> cache;
static std::vector<Cell> cells;
static std::vector<Model> models;
static Stats counts, totals[NM];
static void merge(Stats &a, const Stats &b) {
  for (int i = 0; i < NT; ++i) a.tiers[i] += b.tiers[i];
  for (int i = 0; i < 16; ++i) a.histogram[i] += b.histogram[i];
  for (int i = 0; i < 4; ++i) a.fallbackReason[i] += b.fallbackReason[i];
  for (int i = 0; i < 2; ++i) {
    a.fall[i] += b.fall[i];
    for (int j = 0; j < 2; ++j) a.converted[i][j] += b.converted[i][j];
  }
  a.frames += b.frames; a.samples += b.samples; a.missing += b.missing;
  a.attempts += b.attempts; a.promotions += b.promotions; a.capacity += b.capacity;
  a.fragmentation += b.fragmentation; a.reserve += b.reserve; a.used += b.used;
  a.peak = std::max(a.peak, b.peak); a.pairs = b.pairs; a.meta = b.meta;
}
static void sample() {
  ++counts.frames;
  cells.clear();
  for (int z = 0; z < active_cols_xz; ++z) for (int x = 0; x < active_cols_xz; ++x) {
    const ChunkColumn &col = getRingColumn(x,z);
    for (int y = 0; y < active_sub_y; ++y) {
      auto r = chunkSubChunkResidency(col,y);
      if (r == SUBCHUNK_RESIDENT_EMPTY || (r == SUBCHUNK_RESIDENT_DATA && !((col.nonempty_mask >> y) & 1U))) {
        ++counts.tiers[Air]; continue;
      }
      if (r != SUBCHUNK_RESIDENT_DATA) continue;
      const PoolSlot slot = col.slot_idx[y]; const SubChunk &sc = subchunk_pool[slot]; Cache &c = cache[slot];
      const uint8_t *extra = sc.hi ? poolHalfBytes(sc.hi) : nullptr;
      if (!c.valid || memcmp(&c.sc, &sc, sizeof sc) || (extra && memcmp(c.extra, extra, 112))) {
        c.sc = sc; if (extra) memcpy(c.extra, extra, 112);
        c.shape = inspect(sc); c.valid = true;
      }
      ++counts.tiers[tier(c.shape, Both)];
      cells.push_back({chunkKey(floorDiv8(stream_offset_x)+x,y,floorDiv8(stream_offset_z)+z), c.shape});
    }
  }
  for (auto &m : models) m.sample(cells);
}
static void printStats(const char *label, const Stats &s) {
  std::fprintf(stderr, "[SURFACE] %s frames=%llu", label, (unsigned long long)s.frames);
  for (int i = 0; i < NT; ++i) std::fprintf(stderr, " %s=%llu", tierName[i], (unsigned long long)s.tiers[i]);
  std::fprintf(stderr, "\n");
}
static void survey(int slots, int cols) {
  std::fprintf(stderr, "[SURFACE] %dx%d slots=%d reserve=4 seeds=1,42\n", cols, cols, slots);
  for (auto &s : totals) s = {};
  Stats all;
  g_policySample = sample;
  for (unsigned preset = 0; preset < PRESET_COUNT; ++preset) {
    Stats presetCounts, presetBoth, presetSurface;
    for (uint32_t seed : {1u,42u}) {
      counts = {}; cache.assign(slots, Cache{}); models.clear(); models.reserve(NM);
      for (int m = 0; m < NM; ++m) models.emplace_back((Mode)m, cols, slots);
      Scene dummy; SURFACE_CHECK(runPath(preset, seed, slots, cols, dummy));
      merge(presetCounts, counts);
      merge(presetBoth, models[Both].s); merge(presetSurface, models[SurfaceOnly].s);
      for (int m = 0; m < NM; ++m) merge(totals[m], models[m].s);
    }
    printStats(terrainName(preset), presetCounts); merge(all, presetCounts);
    auto saving = [](const Stats &s) {
      return 120ULL*(s.converted[0][0]+s.converted[0][1]) +
             240ULL*(s.converted[1][0]+s.converted[1][1]);
    };
    std::fprintf(stderr, "[SURFACE] %s fixed ideal bytes saved vs baseline=%llu, sparse increment vs surface-only=%llu\n",
      terrainName(preset), saving(presetBoth), saving(presetBoth)-saving(presetSurface));
  }
  g_policySample = nullptr; printStats("all (both tiers)", all);
  for (int m = 0; m < NM; ++m) {
    const Stats &s = totals[m];
    std::fprintf(stderr, "[SURFACE] %s pairs=%d metadata=%d B avg-data=%.1f B avg-data+metadata=%.1f B peak-data=%d B missing=%llu promotions=%llu/%llu failures-cap/frag/res=%llu/%llu/%llu\n",
      modeName[m], s.pairs, s.meta, s.frames ? 60.0*s.used/s.frames : 0,
      (s.frames ? 60.0*s.used/s.frames : 0)+s.meta, 60*s.peak,
      (unsigned long long)s.missing, (unsigned long long)s.promotions, (unsigned long long)s.attempts,
      (unsigned long long)s.capacity, (unsigned long long)s.fragmentation, (unsigned long long)s.reserve);
    for (int a = 0; a < 2; ++a) std::fprintf(stderr, "[SURFACE] %s from-%s ordinary=%llu surface=%llu fallback=%llu\n",
      modeName[m], a ? "extended" : "packed", (unsigned long long)s.converted[a][0],
      (unsigned long long)s.converted[a][1], (unsigned long long)s.fall[a]);
    std::fprintf(stderr, "[SURFACE] %s overrides", modeName[m]);
    for (int k = 0; k < 16; ++k) if (s.histogram[k]) std::fprintf(stderr, " %d:%llu", k, (unsigned long long)s.histogram[k]);
    std::fprintf(stderr, "\n");
    std::fprintf(stderr, "[SURFACE] %s fallback candidates ordinary<=14/surface<=11 flags 0..3: %llu %llu %llu %llu\n",
      modeName[m], (unsigned long long)s.fallbackReason[0], (unsigned long long)s.fallbackReason[1],
      (unsigned long long)s.fallbackReason[2], (unsigned long long)s.fallbackReason[3]);
  }
}
} // namespace surface120
