// PX1-4n lab bench (V63dm): the firmware codec (px1, any distance) against the 4n branch (px1n, distances 4n), the
// way the logger feeds them (line by line, a block per 256 B). Every 4n output is decoded back and compared.
//   python3 tools/px_lab/px1_4n_gen.py
//   g++ -std=gnu++17 -O2 -Itools/px_lab tools/px_lab/px1_4n_bench.cpp -o /tmp/px4n && /tmp/px4n captures...
#include "px1_v2.h"   // V63do: the frozen version 2 codec (namespace px1), the branch's base
#include "px1_4n.h"
#include <chrono>
#include <cstdio>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>
static std::vector<uint8_t> src; static size_t rp;
static int rdf(void*) { return rp < src.size() ? src[rp++] : -1; }
template <class Core, class Hdr>
static std::vector<uint8_t> encode(const std::vector<uint8_t>& d, uint16_t win, uint32_t sets, uint32_t ways, Hdr hdr, double& us) {
  static Core e; alignas(4) static uint8_t store[4096 + 2048 + 256];
  e.attach(store, win, sets, ways); e.reset();
  std::vector<uint8_t> out(6); hdr(out.data(), win);
  uint8_t blk[px1::MAX_BLOCK_BYTES + 16]; size_t pos = 0;
  const auto t0 = std::chrono::steady_clock::now();
  while (pos < d.size()) {
    size_t ln = pos; while (ln < d.size() && d[ln] != '\n') ++ln; if (ln < d.size()) ++ln;
    for (size_t k = pos; k < ln;) { k += e.append(&d[k], (uint32_t)(ln - k)); if (!e.space()) { uint32_t n = e.encodeBlock(blk); out.insert(out.end(), blk, blk + n); } }
    pos = ln;
  }
  uint32_t n = e.encodeBlock(blk); out.insert(out.end(), blk, blk + n);
  us += std::chrono::duration<double, std::micro>(std::chrono::steady_clock::now() - t0).count();
  return out;
}
template <class Dec> static bool roundTrips(const std::vector<uint8_t>& p, const std::vector<uint8_t>& raw) {
  src = p; rp = 0; static Dec d; d.begin(rdf, nullptr); size_t i = 0; int c;
  while ((c = d.get()) >= 0) { if (i >= raw.size() || raw[i] != (uint8_t)c) return false; ++i; }
  return !d.error && i == raw.size();
}
int main(int argc, char** argv) {
  std::vector<std::vector<uint8_t>> files;
  for (int a = 1; a < argc; ++a) { std::ifstream f(argv[a], std::ios::binary); files.emplace_back(std::istreambuf_iterator<char>(f), std::istreambuf_iterator<char>()); }
  const uint32_t tables[4][2] = {{0, 0}, {64, 2}, {128, 2}, {128, 4}};
  std::printf("window table    px1 (any d)     px1-4n          host us/B (any / 4n)\n");
  for (uint16_t w : {256, 512, 1024, 2048}) for (auto& t : tables) {
    uint64_t raw = 0, a = 0, b = 0; int bad = 0; double ua = 0, ub = 0;
    for (auto& f : files) {
      const auto pa = encode<px1::EncoderCore>(f, w, t[0], t[1], px1::fileHeader, ua);
      const auto pb = encode<px1n::EncoderCore>(f, w, t[0], t[1], px1n::fileHeader, ub);
      raw += f.size(); a += pa.size(); b += pb.size();
      bad += !roundTrips<px1::Decoder>(pa, f) + !roundTrips<px1n::Decoder>(pb, f);
    }
    const std::string name = t[0] ? std::to_string(2 * t[0] * t[1]) + " B" : "scan";
    std::printf("%6u %-7s %6.2f%%         %6.2f%%         %.3f / %.3f%s\n", w, name.c_str(), 100.0 * a / raw, 100.0 * b / raw,
                ua / raw, ub / raw, bad ? "  ROUND TRIP FAILED" : "");
  }
}
