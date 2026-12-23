// Independent voxel comparison for R64 candidates (#168, tester "voxel comparisons").
// Drives R55 (Luna's actual adapter), R6B1 (#151) and R6T1 (#166) through the same
// deterministic random edit streams and compares every one of the 512 voxels of every
// subchunk against an *uncompressed* reference (one byte per voxel, never nibble-packed
// and never encoded), after warm reads, cold reopen, a second cold reopen and compaction.
// Host file API only (evidence level 2). Includes Luna's harness and Sol's headers unchanged.
//
//   g++ -std=c++17 -O2 tools/claude_r64_voxel_cmp.cpp -o vox-cmp
//   ./vox-cmp NEW_EMPTY_DIR [seeds=24] [ops=400] [mutate=none|omit|stale]
//
// mutate= is the test-sensitivity switch: the *driver* deliberately skips one acknowledged
// edit in its reference ("omit") or replays a stale reference snapshot ("stale"); the run must
// then report mismatches. It never changes a store.
#define main luna_r64_main
#include "luna_r64_bench.cpp"
#undef main
#include "sol_r64_recovery.h"
#include "sol_r64_tail.h"
#include "sol_r64_ckpt.h" // from R6C1 530fde9 (PR 170)
#include "sol_r64_eof.h"  // from R6E1 f4621ef (sol/r64-append-only-checkpoints)
#include <optional>
#include <random>
using namespace lab;

static constexpr const char* pathB1 = "/t0/r_-1_0_b0.r6b";
static constexpr const char* pathT1 = "/t0/r_-1_0_b0.r6t";
static constexpr const char* pathC1 = "/t0/r_-1_0_b0.r6c";
static constexpr const char* pathE1 = "/t0/r_-1_0_b0.r6e";
enum Kind { K_R55, K_R6B1, K_R6T1, K_R6C1, K_R6E1 };

struct Store3 {
 Kind kind; unsigned I, P;
 std::optional<Adapter> baseline;
 bank64::Scratch s1; bank64t::Scratch s2; bank64c::Scratch sc;
 bank64::Store b1{&s1};
 bank64t::Store b2;
 bank64c::Store b3;
 sol_eof::Scratch se; sol_eof::Store b4{&se};
 Store3(Kind k, unsigned i, unsigned p) : kind(k), I(i), P(p), b2(&s2, i ? i : 1, p ? p : 1), b3(&sc, i ? i : 1, p ? p : 1) {
  if (k == K_R55) baseline.emplace(R55);
 }
 std::string label() const {
  if (kind == K_R55) return "R55";
  if (kind == K_R6B1) return "R6B1";
  if (kind == K_R6E1) return "R6E1";
  if (kind == K_R6C1) return "R6C1_I" + std::to_string(I) + "_P" + std::to_string(P);
  return "R6T1_I" + std::to_string(I) + "_P" + std::to_string(P);
 }
 void cold() { if (baseline) baseline->cold(); b1.cold(); b2.cold(); b3.cold(); b4.cold(); }
 int read(unsigned k, Raw& raw) {
  if (kind == K_R55) return baseline->read(-1, 0, 0, k, raw);
  if (kind == K_R6C1) return b3.read(pathC1, k, raw);
  if (kind == K_R6E1) return b4.read(pathE1, k, raw);
  return kind == K_R6B1 ? b1.read(pathB1, k, raw) : b2.read(pathT1, k, raw);
 }
 bool edit(unsigned k, const Raw& raw) {
  if (kind == K_R55) return baseline->append(-1, 0, 0, k, raw);
  if (kind == K_R6C1) return b3.append(pathC1, k, raw);
  if (kind == K_R6E1) return b4.append(pathE1, k, raw);
  return kind == K_R6B1 ? b1.append(pathB1, k, raw) : b2.append(pathT1, k, raw);
 }
 bool compact() {
  if (kind == K_R6C1) return b3.compact(pathC1);
  if (kind == K_R6E1) return b4.compact(pathE1);
  return kind == K_R55 ? baseline->compact(-1, 0, 0) : kind == K_R6B1 ? b1.compact(pathB1) : b2.compact(pathT1);
 }
};

// Uncompressed reference: one byte per voxel, 512 voxels per subchunk.
struct Vox {
 std::array<std::array<uint8_t, 512>, 256> v{};
 std::array<bool, 256> present{};
 std::array<uint32_t, 256> acked{}; // acknowledged edit count per key
};
static void unpack(const Raw& r, std::array<uint8_t, 512>& out) {
 for (unsigned i = 0; i < 512; ++i) out[i] = (i & 1) ? (r[i >> 1] >> 4) : (r[i >> 1] & 15);
}
static Raw packOf(const std::array<uint8_t, 512>& v) {
 Raw r{};
 for (unsigned i = 0; i < 512; ++i) r[i >> 1] |= uint8_t((v[i] & 15) << ((i & 1) * 4));
 return r;
}

struct Tally { unsigned emptyCompactTrue = 0, emptyCompactFalse = 0; unsigned pass = 0, fail = 0; unsigned long long voxels = 0; unsigned firstFail = 0; std::string firstMsg; };

static bool checkAll(Store3& s, const Vox& ref, const char* when, Tally& t, unsigned seed, unsigned op, unsigned& badKeys) {
 bool ok = true;
 for (unsigned k = 0; k < 256; ++k) {
  Raw got{}; const int st = s.read(k, got);
  if (st != int(ref.present[k])) {
   ok = false; ++badKeys;
   if (t.firstMsg.empty()) { char b[200]; std::snprintf(b, sizeof b, "seed=%u op=%u %s key=%u presence got=%d want=%d", seed, op, when, k, st, int(ref.present[k])); t.firstMsg = b; }
   continue;
  }
  if (!st) { t.voxels += 512; continue; } // absent must stay absent; counted as 512 checked "air" voxels
  std::array<uint8_t, 512> g; unpack(got, g);
  unsigned diff = 0, first = 0;
  for (unsigned i = 0; i < 512; ++i) if (g[i] != ref.v[k][i]) { if (!diff) first = i; ++diff; }
  t.voxels += 512;
  if (diff) {
   ok = false; ++badKeys;
   if (t.firstMsg.empty()) { char b[240]; std::snprintf(b, sizeof b, "seed=%u op=%u %s key=%u %u/512 voxels differ (first idx %u got %u want %u)", seed, op, when, k, diff, first, g[first], ref.v[k][first]); t.firstMsg = b; }
  }
 }
 return ok;
}

static const unsigned boundary[] = {0, 1, 62, 63, 64, 65, 126, 127, 128, 129, 190, 191, 192, 193, 254, 255};

// One deterministic stream. mutate: 0 none, 1 omit (driver forgets one acked edit), 2 stale (driver rolls reference back).
static void stream(Store3& s, unsigned seed, unsigned ops, int mutate, Tally& t) {
 std::mt19937 g(seed * 2654435761U + 12345);
 Vox ref{}, snapshot{}; bool haveSnap = false;
 bool allOk = true; unsigned bad = 0;
 bool mutatedOnce = false;
 auto pickKey = [&]() -> unsigned {
  switch (g() % 4) {
   case 0: return boundary[g() % (sizeof boundary / sizeof *boundary)];
   case 1: return g() % 8 * 31 % 256;            // small hot set => repeated keys
   default: return g() % 256;
  }
 };
 for (unsigned op = 0; op < ops; ++op) {
  const unsigned roll = g() % 100;
  if (roll < 80) {
   const unsigned k = pickKey();
   std::array<uint8_t, 512> nv = ref.v[k];
   switch (g() % 6) {
    case 0: // explicit air (deletion): present record, all zero
     nv.fill(0); break;
    case 1: // fully random voxels 0..15
     for (auto& x : nv) x = uint8_t(g() & 15); break;
    case 2: // sparse: a few voxels flipped in the current contents
     for (unsigned n = 1 + g() % 4; n; --n) nv[g() % 512] = uint8_t(g() & 15);
     break;
    case 3: // single-voxel edit at a subchunk face/edge
     nv[(g() % 2) ? 511 : 0] = uint8_t(1 + g() % 15); break;
    case 4: // terrain-derived (compressible), different version each time
     { std::array<uint8_t, 512> a; unpack(makeRaw(k, g() % 6), a); nv = a; } break;
    default: // idempotent rewrite of identical content
     break;
   }
   const Raw raw = packOf(nv);
   if (!s.edit(k, raw)) { // an unacknowledged failure is itself a failure in a fault-free run
    allOk = false; ++bad; if (t.firstMsg.empty()) { char b[160]; std::snprintf(b, sizeof b, "seed=%u op=%u edit(%u) returned false without fault injection", seed, op, k); t.firstMsg = b; }
    continue;
   }
   // The acknowledged edit enters the reference (the driver, not the store, may mutate in sensitivity mode).
   if (mutate == 1 && !mutatedOnce && op > ops / 3 && ref.present[k] && roll % 2 == 0) { mutatedOnce = true; ++ref.acked[k]; continue; }
   ref.v[k] = nv; ref.present[k] = true; ++ref.acked[k];
   Raw got{}; const int st = s.read(k, got); // warm readback of the just-acknowledged key
   std::array<uint8_t, 512> gv; unpack(got, gv);
   if (st != 1 || gv != nv) { allOk = false; ++bad; if (t.firstMsg.empty()) { char b[160]; std::snprintf(b, sizeof b, "seed=%u op=%u warm readback of key %u mismatched", seed, op, k); t.firstMsg = b; } }
  } else if (roll < 88) { // cold reopen then verify all 256 keys, then reopen again and verify again
   s.cold(); allOk &= checkAll(s, ref, "cold1", t, seed, op, bad);
   s.cold(); allOk &= checkAll(s, ref, "cold2", t, seed, op, bad);
  } else if (roll < 94) {
   bool any = false; for (bool b : ref.present) any |= b;
   if (!any) { // compact of a never-created file: R55 reports true, R6B1/R6T1 report false (behaviour note, not data loss)
    const bool r = s.compact(); if (r) ++t.emptyCompactTrue; else ++t.emptyCompactFalse; continue;
   }
   if (!s.compact()) { allOk = false; ++bad; if (t.firstMsg.empty()) { char b[120]; std::snprintf(b, sizeof b, "seed=%u op=%u compact failed", seed, op); t.firstMsg = b; } }
   else { s.cold(); allOk &= checkAll(s, ref, "post-compact", t, seed, op, bad); s.cold(); allOk &= checkAll(s, ref, "post-compact-cold2", t, seed, op, bad); }
  } else if (roll < 97) {
   snapshot = ref; haveSnap = true; // later "stale" mutation rolls the reference back to this
  } else if (mutate == 2 && haveSnap && !mutatedOnce) {
   ref = snapshot; mutatedOnce = true; // driver now holds a stale reference
  }
 }
 // Final: warm, cold, cold again, compact, cold, cold again.
 allOk &= checkAll(s, ref, "final-warm", t, seed, ops, bad);
 s.cold(); allOk &= checkAll(s, ref, "final-cold1", t, seed, ops, bad);
 s.cold(); allOk &= checkAll(s, ref, "final-cold2", t, seed, ops, bad);
 if (s.compact()) { s.cold(); allOk &= checkAll(s, ref, "final-post-compact", t, seed, ops, bad); s.cold(); allOk &= checkAll(s, ref, "final-post-compact-cold2", t, seed, ops, bad); }
 else { allOk = false; if (t.firstMsg.empty()) t.firstMsg = "final compact failed"; }
 if (allOk) ++t.pass; else { ++t.fail; if (!t.firstFail) t.firstFail = seed; }
}

int main(int argc, char** argv) {
 setvbuf(stdout, nullptr, _IONBF, 0);
 if (argc < 2) { std::fprintf(stderr, "usage: vox-cmp NEW_EMPTY_DIR [seeds] [ops] [none|omit|stale]\n"); return 2; }
 const unsigned seeds = argc > 2 ? unsigned(std::atoi(argv[2])) : 24;
 const unsigned ops = argc > 3 ? unsigned(std::atoi(argv[3])) : 400;
 const std::string mode = argc > 4 ? argv[4] : "none";
 const int mutate = mode == "omit" ? 1 : mode == "stale" ? 2 : 0;
 terrainPreset = 2; terrainSeed = 2; initTerrain();
 auto root = std::filesystem::absolute(argv[1]);
 if (std::filesystem::exists(root)) { std::fprintf(stderr, "Output directory must not exist\n"); return 2; }
 std::filesystem::create_directories(root);
 struct Cfg { Kind k; unsigned I, P; };
 const Cfg cfgs[] = {{K_R55, 0, 0}, {K_R6B1, 0, 0}, {K_R6T1, 1, 1}, {K_R6T1, 4, 2}, {K_R6T1, 16, 8}, {K_R6T1, 64, 64}, {K_R6T1, 64, 1000000},
  {K_R6C1, 8, 1}, {K_R6C1, 8, 4}, {K_R6C1, 1, 1}, {K_R6C1, 16, 8}, {K_R6C1, 64, 64}, {K_R6C1, 8, 16}, {K_R6E1, 0, 0}};
 std::printf("layout,mode,seeds,ops_per_seed,streams_pass,streams_fail,voxels_compared,first_failing_seed,empty_compact_true,empty_compact_false,first_failure\n");
 unsigned anyFail = 0;
 for (const auto& c : cfgs) {
  if (const char* o = std::getenv("VOX_ONLY")) if (Store3(c.k, c.I, c.P).label().find(o) == std::string::npos) continue;
  Tally t; unsigned serial = 0;
  for (unsigned seed = 1; seed <= seeds; ++seed) {
   char tag[64]; Store3 probe(c.k, c.I, c.P);
   std::snprintf(tag, sizeof tag, "%s_%u_%u_s%u", probe.label().c_str(), c.I, c.P, seed + 1000 * serial);
   beginCase(root, tag);
   auto s = std::make_unique<Store3>(c.k, c.I, c.P);
   stream(*s, seed, ops, mutate, t);
  }
  std::printf("%s,%s,%u,%u,%u,%u,%llu,%u,%u,%u,\"%s\"\n", Store3(c.k, c.I, c.P).label().c_str(), mode.c_str(), seeds, ops, t.pass, t.fail, t.voxels, t.firstFail, t.emptyCompactTrue, t.emptyCompactFalse, t.firstMsg.c_str());
  anyFail += t.fail;
 }
 return anyFail ? 1 : 0;
}
