// PX1-K layout experiment (V63cp): encoder + decoder patched by px1_k_gen.py, round trips checked.
// Based on tools/px1_window_bench.cpp (V63cl). Encodes each file the way the logger does (log lines appended, a block
// whenever the 256 B chunk fills, optional periodic flush), decodes it back and compares, then prints sizes.
// Build one binary per setting, e.g.:
//   g++ -std=c++17 -O2 -DPX1_ENC_WINDOW=512 tools/px1_window_bench.cpp -o /tmp/pxw512 && /tmp/pxw512 logs...
#include "px1k.h"
namespace px1 = px1k;
#include <chrono>
#include <cstdio>
#include <string>
#include <vector>
static std::vector<uint8_t> src; static size_t rp;
static int rdf(void*) { return rp < src.size() ? src[rp++] : -1; }
static std::vector<uint8_t> encode(const std::vector<uint8_t>& d, unsigned flushEvery) {
  static px1::Encoder e; e.reset();
  std::vector<uint8_t> out(px1::FILE_MAGIC, px1::FILE_MAGIC + 6);
  uint8_t blk[px1::MAX_BLOCK_BYTES];
  size_t pos = 0, since = 0;
  while (pos < d.size()) {
    size_t ln = pos; while (ln < d.size() && d[ln] != '\n') ++ln; if (ln < d.size()) ++ln;
    for (size_t k = pos; k < ln;) { k += e.append(&d[k], (uint32_t)(ln - k)); if (!e.space()) { uint32_t n = e.encodeBlock(blk); out.insert(out.end(), blk, blk + n); } }
    since += ln - pos; pos = ln;
    if (flushEvery && since >= flushEvery) { uint32_t n = e.encodeBlock(blk); out.insert(out.end(), blk, blk + n); since = 0; }
  }
  uint32_t n = e.encodeBlock(blk); out.insert(out.end(), blk, blk + n);
  return out;
}
static bool roundTrips(const std::vector<uint8_t>& packed, const std::vector<uint8_t>& raw) {
  src = packed; rp = 0; static px1::Decoder d; d.begin(rdf, nullptr);
  size_t i = 0; int c;
  while ((c = d.get()) >= 0) { if (i >= raw.size() || raw[i] != (uint8_t)c) return false; ++i; }
  return !d.error && i == raw.size();
}
int main(int argc, char** argv) {
  const unsigned flushEvery = getenv("PXW_FLUSH") ? (unsigned)atoi(getenv("PXW_FLUSH")) : 0;
  std::printf("[PXW] LZ %s, window %u B, hash %ux%u, encoder %zu B + block buffer %u B = %zu B, flush every %u B\n",
              PX1_LZ ? "on" : "off", (unsigned)px1::ENC_HIST, (unsigned)PX1_HASH_SETS, (unsigned)PX1_HASH_WAYS,
              sizeof(px1::Encoder), (unsigned)px1::MAX_BLOCK_BYTES, sizeof(px1::Encoder) + px1::MAX_BLOCK_BYTES, flushEvery);
  uint64_t rawT = 0, packT = 0; double us = 0; int bad = 0;
  for (int a = 1; a < argc; ++a) {
    FILE* f = fopen(argv[a], "rb"); if (!f) continue;
    std::vector<uint8_t> d; int ch; while ((ch = fgetc(f)) != EOF) d.push_back((uint8_t)ch); fclose(f);
    if (d.empty()) continue;
    const auto t0 = std::chrono::steady_clock::now();
    const std::vector<uint8_t> p = encode(d, flushEvery);
    us += std::chrono::duration<double, std::micro>(std::chrono::steady_clock::now() - t0).count();
    const bool ok = roundTrips(p, d); if (!ok) ++bad;
    rawT += d.size(); packT += p.size();
    std::printf("[PXW] %8zu B -> %7zu B  %5.1f%%  %s  %s\n", d.size(), p.size(), 100.0 * p.size() / d.size(), ok ? "ok" : "ROUNDTRIP FAILED", argv[a]);
  }
  std::printf("[PXW] TOTAL %llu B -> %llu B  %.2f%%  encode %.1f us/KB  %d failed\n", (unsigned long long)rawT,
              (unsigned long long)packT, rawT ? 100.0 * packT / rawT : 0.0, rawT ? us / (rawT / 1024.0) : 0.0, bad);
  const auto& s = px1k::kstats;
  std::printf("[K] ops: long LZ %llu, short LZ %llu, continue %llu, relative %llu, RLE %llu, slot %llu; ops %llu, misaligned %llu\n", s.longN, s.shortN, s.contN, s.relN, s.rleN, s.slotN, s.ops, s.misaligned);
  return bad ? 1 : 0;
}
