// V63bk PX1 log codec (firmware/minespclone/src/log/px1.h; V63cr: format version 2, PX1-K). Build and run from the project root:
//   g++ -std=c++17 -O1 tests/cpp/px1_codec_test.cpp -o /tmp/px1_codec_test && /tmp/px1_codec_test [file...]
// Round-trips synthetic logs (and any files given) through the encoder in logger-sized pieces with periodic
// flushes, then fuzzes the decoder with corrupted and random input. Writes /tmp/px1_codec_test.px1 for
// tools/px1log.py cross-checks.
static unsigned long g_unaligned = 0;
#define PX1_TEST_ALIGN g_unaligned
#include "../../firmware/minespclone/src/log/px1.h"
#include <cstdio>
#include <cstdlib>
#include <random>
#include <string>
#include <vector>
static int fails = 0;
#define CHECK(c) do { if (!(c)) { ++fails; std::fprintf(stderr, "[PX1] CHECK FAILED line %d: %s\n", __LINE__, #c); } } while (0)
static std::vector<uint8_t> src; static size_t rp;
static int rdf(void*) { return rp < src.size() ? src[rp++] : -1; }

static std::vector<uint8_t> encode(const std::vector<uint8_t>& d, unsigned flushEvery) {
  static px1::Encoder e; e.reset();
  std::vector<uint8_t> out(px1::FILE_MAGIC, px1::FILE_MAGIC + 6);
  uint8_t blk[px1::MAX_BLOCK_BYTES];
  size_t pos = 0, since = 0;
  while (pos < d.size()) {
    size_t ln = pos; while (ln < d.size() && d[ln] != '\n') ++ln; if (ln < d.size()) ++ln;
    for (size_t k = pos; k < ln;) { k += e.append(&d[k], (uint32_t)(ln - k)); if (!e.space()) { uint32_t n = e.encodeBlock(blk); CHECK(n <= px1::MAX_BLOCK_BYTES); out.insert(out.end(), blk, blk + n); } }
    since += ln - pos; pos = ln;
    if (flushEvery && since >= flushEvery) { uint32_t n = e.encodeBlock(blk); out.insert(out.end(), blk, blk + n); since = 0; }
  }
  uint32_t n = e.encodeBlock(blk); out.insert(out.end(), blk, blk + n);
  return out;
}
// V63dg: the same with a runtime window on an EncoderCore (as the log writer does), header announcing it.
// V63dh: and a runtime match-finder table (sets x ways).
static std::vector<uint8_t> encodeWindow(const std::vector<uint8_t>& d, uint32_t window, uint32_t sets = PX1_HASH_SETS, uint32_t ways = PX1_HASH_WAYS) {
  static px1::EncoderCore e; alignas(2) static uint8_t store[px1::EncoderCore::storageBytes(px1::MAX_WINDOW, 256, 8)];
  e.attach(store, window, sets, ways); e.reset();
  uint8_t hdr[6]; px1::fileHeader(hdr, window);
  std::vector<uint8_t> out(hdr, hdr + 6);
  uint8_t blk[px1::MAX_BLOCK_BYTES];
  for (size_t k = 0; k < d.size();) { k += e.append(&d[k], (uint32_t)(d.size() - k)); if (!e.space()) { uint32_t n = e.encodeBlock(blk); out.insert(out.end(), blk, blk + n); } }
  uint32_t n = e.encodeBlock(blk); out.insert(out.end(), blk, blk + n);
  return out;
}
static std::vector<uint8_t> decode(const std::vector<uint8_t>& p, bool* err = nullptr) {
  src = p; rp = 0; static px1::Decoder d; d.begin(rdf, nullptr);
  std::vector<uint8_t> o; int c; while ((c = d.get()) >= 0) o.push_back((uint8_t)c);
  if (err) *err = d.error; return o;
}
static std::vector<uint8_t> syntheticLog(unsigned lines, uint32_t seed) {
  std::mt19937 rng(seed); std::string s = "\n--- Minespclone VTEST session log ---\n";
  static const char* k[] = {"[chunk] generated %d,%d,%d region %d,%d source=physics in %d us\n", "[slot] generated chunk %d,%d,%d region %d,%d at slot id %d\n",
                            "[FPS] %d.%d fps | frame %d.%d ms avg\n", "[HEAP] free=%d maxBlock=%d (%d)\n"};
  for (unsigned i = 0; i < lines; ++i) { char b[128]; std::snprintf(b, sizeof b, k[rng() % 4], (int)(rng() % 9), (int)(rng() % 4), (int)(rng() % 9), (int)(rng() % 3), (int)(rng() % 3), (int)(rng() % 20000)); s += b; }
  return std::vector<uint8_t>(s.begin(), s.end());
}
int main(int argc, char** argv) {
  std::printf("[PX1] encoder %zu B, decoder %zu B, block buffer %u B\n", sizeof(px1::Encoder), sizeof(px1::Decoder), (unsigned)px1::MAX_BLOCK_BYTES);
  std::vector<std::vector<uint8_t>> inputs = {syntheticLog(3000, 1), syntheticLog(50, 2), {}, std::vector<uint8_t>(5000, ' ')};
  { std::mt19937 rng(3); std::vector<uint8_t> r(7000); for (auto& b : r) b = (uint8_t)rng(); inputs.push_back(r); }
  for (int i = 1; i < argc; ++i) { FILE* f = std::fopen(argv[i], "rb"); std::vector<uint8_t> d; int c; while (f && (c = std::fgetc(f)) >= 0) d.push_back((uint8_t)c); if (f) std::fclose(f); inputs.push_back(d); }
  for (size_t t = 0; t < inputs.size(); ++t)
    for (unsigned fl : {0u, 1u, 300u}) {
      const auto p = encode(inputs[t], fl); bool err = false; const auto back = decode(p, &err);
      CHECK(back == inputs[t] && !err);
      if (fl == 0) std::printf("[PX1] input %zu: %zu B -> %zu B (%.1f%%)\n", t, inputs[t].size(), p.size(), inputs[t].empty() ? 0.0 : 100.0 * p.size() / inputs[t].size());
      if (t == 0 && fl == 300) { FILE* o = std::fopen("/tmp/px1_codec_test.px1", "wb"); std::fwrite(p.data(), 1, p.size(), o); std::fclose(o);
        FILE* q = std::fopen("/tmp/px1_codec_test.txt", "wb"); std::fwrite(inputs[0].data(), 1, inputs[0].size(), q); std::fclose(q); }
    }
  // V63dg: every window round-trips, the header names it, bigger windows never do worse on the synthetic log, and a
  // stream may not use a distance beyond its header's window.
  { size_t prev = SIZE_MAX;
    for (uint32_t w : {256u, 512u, 1024u, 2048u}) {
      const auto p = encodeWindow(inputs[0], w);
      bool err = true; CHECK(decode(p, &err) == inputs[0] && !err);
      CHECK(p[5] == px1::windowLog2(w) && (1u << p[5]) == w);
      CHECK(p.size() <= prev); prev = p.size();
      std::printf("[PX1] window %4u B: %zu -> %zu B\n", (unsigned)w, inputs[0].size(), p.size());
      { char name[48]; std::snprintf(name, sizeof name, "/tmp/px1_codec_w%u.px1", (unsigned)w);   // for the Python and JS
        FILE* o = std::fopen(name, "wb"); std::fwrite(p.data(), 1, p.size(), o); std::fclose(o); }   // decoders (run.sh)
      if (w == 2048) {   // V63do: the far layout read as a 1024 B (near layout) stream must not come out the same
        auto q = p; q[5] = 10; bool e2 = false; const auto back = decode(q, &e2);
        CHECK(e2 || back != inputs[0]);   // read as a 1024 B stream, a distance over 1024 must be refused
      }
    }
    std::vector<uint8_t> bad(px1::FILE_MAGIC, px1::FILE_MAGIC + 6); bad[5] = 12; bool e3 = false;
    CHECK(decode(bad, &e3).empty() && e3); }
  // V63dh: the log writer's tables round-trip; the default table on an EncoderCore matches the fixed Encoder (and so the
  // /files page's JS port) byte for byte; each bigger table is not more than 2% worse than the one before.
  { const auto ref = encode(inputs[0], 0), core = encodeWindow(inputs[0], px1::ENC_WINDOW);
    CHECK(ref == core);
    const uint32_t tables[4][2] = {{64, 2}, {128, 2}, {128, 4}, {0, 0}};   // V63dj: 0x0 = Scan, no table
    size_t prev = 0;
    // V63dl: the word scan (sets 0, ways 1) gives exactly the byte scan's output, at every window, on every input here.
    { std::vector<std::vector<uint8_t>> ins = inputs; std::mt19937 rng(77); std::vector<uint8_t> r, l4;
      for (int i = 0; i < 4096; ++i) { r.push_back((uint8_t)rng()); l4.push_back((uint8_t)('a' + rng() % 4)); }
      ins.push_back(r); ins.push_back(l4);
      for (auto& in : ins) if (in.size() > 16384) in.resize(16384);   // enough to fill every window, quick under ASan
      for (uint32_t w : {256u, 512u, 1024u, 2048u}) for (const auto& in : ins) CHECK(encodeWindow(in, w, 0, 0) == encodeWindow(in, w, 0, 1)); }
    for (auto& t : tables) {
      const auto p = encodeWindow(inputs[0], 1024, t[0], t[1]); bool err = false;
      CHECK(decode(p, &err) == inputs[0] && !err);
      std::printf("[PX1] table %ux%u (%u B): %zu B\n", t[0], t[1], 2 * t[0] * t[1], p.size());
      if (prev) CHECK(p.size() <= prev + prev / 50);
      prev = p.size();
    }
  }
  CHECK(g_unaligned == 0);                                      // every op ended on a byte boundary
  // V63cr / V63do: a version 1 or 2 stream (logs before V63do) is refused at the header, flagged as a version mismatch.
  { auto p2 = encode(inputs[1], 0); p2[4] = 2; bool e2 = false; CHECK(decode(p2, &e2).empty() && e2);
    src = p2; rp = 0; static px1::Decoder d2; d2.begin(rdf, nullptr); CHECK(d2.badVersion && d2.get() < 0); }
  { auto p = encode(inputs[1], 0); p[4] = 1; bool err = false; CHECK(decode(p, &err).empty() && err);
    src = p; rp = 0; static px1::Decoder d; d.begin(rdf, nullptr); CHECK(d.badVersion && d.get() < 0);
    p[4] = 2; p[0] = 'Q'; src = p; rp = 0; d.begin(rdf, nullptr); CHECK(!d.badVersion && d.error); }
  // Torn tail: everything before the last block survives.
  { const auto p = encode(inputs[0], 300); auto cut = p; cut.resize(p.size() - 5); const auto back = decode(cut);
    CHECK(back.size() < inputs[0].size() && back.size() + 512 >= inputs[0].size() - 300 && std::equal(back.begin(), back.end(), inputs[0].begin())); }
  // Fuzz: corrupted streams and random bytes must end without crashing or looping.
  { const auto good = encode(inputs[0], 300); std::mt19937 rng(9);
    for (int t = 0; t < 2000; ++t) { auto b = good; for (int k = 0, n = 1 + (int)(rng() % 6); k < n; ++k) b[6 + rng() % (b.size() - 6)] ^= (uint8_t)(1u << (rng() % 8)); decode(b); }
    for (int t = 0; t < 2000; ++t) { std::vector<uint8_t> b(px1::FILE_MAGIC, px1::FILE_MAGIC + 6); for (int k = 0, n = (int)(rng() % 500); k < n; ++k) b.push_back((uint8_t)rng()); decode(b); } }
  std::fprintf(stderr, "[PX1] %s (%d failed checks)\n", fails ? "FAIL" : "ok", fails);
  return fails ? 1 : 0;
}
