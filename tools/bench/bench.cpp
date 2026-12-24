#include "../../firmware/minespclone/src/log/px1.h"
#include <cstdio>
#include <chrono>
#include <vector>
#include <fstream>
#include <iterator>
static std::vector<uint8_t> src; static size_t rp;
static int rdf(void*) { return rp < src.size() ? src[rp++] : -1; }
static std::vector<uint8_t> encode(const std::vector<uint8_t>& d, uint16_t win, uint32_t sets, uint32_t ways) {
  static px1::EncoderCore e; alignas(2) static uint8_t store[2048 + 2048 + 256];
  e.attach(store, win, sets, ways); e.reset();
  std::vector<uint8_t> out(6); px1::fileHeader(out.data(), win);
  uint8_t blk[px1::MAX_BLOCK_BYTES]; size_t pos = 0;
  while (pos < d.size()) {
    size_t ln = pos; while (ln < d.size() && d[ln] != '\n') ++ln; if (ln < d.size()) ++ln;
    for (size_t k = pos; k < ln;) { k += e.append(&d[k], (uint32_t)(ln - k)); if (!e.space()) { uint32_t n = e.encodeBlock(blk); out.insert(out.end(), blk, blk + n); } }
    pos = ln;
  }
  uint32_t n = e.encodeBlock(blk); out.insert(out.end(), blk, blk + n); return out;
}
static bool rt(const std::vector<uint8_t>& p, const std::vector<uint8_t>& raw) {
  src = p; rp = 0; static px1::Decoder d; d.begin(rdf, nullptr); size_t i = 0; int c;
  while ((c = d.get()) >= 0) { if (i >= raw.size() || raw[i] != (uint8_t)c) return false; ++i; }
  return !d.error && i == raw.size();
}
int main(int argc, char** argv) {
  std::vector<std::vector<uint8_t>> files;
  for (int a = 1; a < argc; ++a) { std::ifstream f(argv[a], std::ios::binary); files.emplace_back(std::istreambuf_iterator<char>(f), std::istreambuf_iterator<char>()); }
  const uint32_t cfg[4][2] = {{0, 0}, {64, 2}, {128, 2}, {128, 4}};
  for (uint16_t w : {256, 512, 1024, 2048}) for (auto& c : cfg) {
    uint64_t r = 0, p = 0; int bad = 0; double us = 0;
    for (auto& f : files) { auto t0 = std::chrono::steady_clock::now(); auto o = encode(f, w, c[0], c[1]);
      us += std::chrono::duration<double, std::micro>(std::chrono::steady_clock::now() - t0).count();
      r += f.size(); p += o.size(); bad += !rt(o, f); }
    printf("win %4u %-6s %5u B table  %.2f%%  %.3f us/B  bad=%d\n", w, c[0] ? (std::to_string(c[0]) + "x" + std::to_string(c[1])).c_str() : "none",
           2 * c[0] * c[1], 100.0 * p / r, us / r, bad);
  }
}
