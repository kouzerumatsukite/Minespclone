// Host timing reference: PX1 log encode/decode vs one engine frame (engineRenderViewport) on the same machine.
// The ratio (encode time / frame time) carries over to the ESP better than absolute host times: multiply by the
// device's [RENDER-SPLIT] render time for an estimate. Build/run via tools/px1_bench.sh [log files...].
#define ESP8266 1
#define ARDUINO_ARCH_ESP8266 1
#include "../tests/ui/mock/Arduino.h"
#include "../firmware/minespclone/src/app/device_platform.h"
#include "../firmware/minespclone/src/core/engine.h"
#include "../firmware/minespclone/src/app/device_session.h"
#include "../firmware/minespclone/src/ui/device_ui.h"
#include <chrono>
#include <string>
#include <vector>
static double nowUs() { return std::chrono::duration<double, std::micro>(std::chrono::steady_clock::now().time_since_epoch()).count(); }
static std::vector<uint8_t> g_in; static size_t g_rp;
static int rdf(void*) { return g_rp < g_in.size() ? g_in[g_rp++] : -1; }
int main(int argc, char** argv) {
  g_fs_root = "/tmp/mock_fs_bench"; system("rm -rf /tmp/mock_fs_bench && mkdir -p /tmp/mock_fs_bench/logs");
  setDefaultConfig(); initTexturesAndPalette(); fs_ready = true; cfg.play_mode = 0;
  if (!initNewWorld()) { fprintf(stderr, "initNewWorld failed\n"); return 1; }
  for (int i = 0; i < 200; ++i) update3DChunkStreaming(4, "bench");
  g_mock_millis = 5000; g_mock_free_heap = 20000; app_state = STATE_PLAYING;
  player.yaw = 0.6f; player.pitch = -0.18f;
  // --- frames: default renderer and output mode, interlace off and on, 3 views ---
  double frameUs[2] = {0, 0}; const int N = 300;
  for (int il = 0; il < 2; ++il) {
    cfg.interlaced_lcd = il != 0;
    for (int w = 0; w < 20; ++w) engineRenderViewport();
    const double t0 = nowUs();
    for (int f = 0; f < N; ++f) { player.yaw = 0.6f + 0.7f * (f % 3); lcd_interlace_phase = (uint8_t)(f & 1); engineRenderViewport(); }
    frameUs[il] = (nowUs() - t0) / N;
  }
  // --- log text: files given, else a synthetic log ---
  std::vector<uint8_t> text;
  for (int a = 1; a < argc; ++a) { FILE* f = fopen(argv[a], "rb"); int c; while (f && (c = fgetc(f)) >= 0) text.push_back((uint8_t)c); if (f) fclose(f); }
  if (text.empty()) { for (int i = 0; i < 4000; ++i) { char b[96]; snprintf(b, sizeof b, "[chunk] generated %d,%d,%d region %d,%d in %d us\n", i % 9, i % 4, i % 7, i / 300, i / 500, 2000 + (i * 37) % 900); text.insert(text.end(), b, b + strlen(b)); } }
  static px1::Encoder enc; static uint8_t blk[px1::MAX_BLOCK_BYTES];
  std::vector<uint8_t> packed; double encUs = 1e18; uint32_t blocks = 0;
  for (int rep = 0; rep < 3; ++rep) {
    enc.reset(); packed.assign(px1::FILE_MAGIC, px1::FILE_MAGIC + 6); blocks = 0;
    const double t0 = nowUs();
    for (size_t p = 0; p < text.size();) {
      p += enc.append(&text[p], (uint32_t)(text.size() - p));
      if (!enc.space() || p == text.size()) { const uint32_t n = enc.encodeBlock(blk); packed.insert(packed.end(), blk, blk + n); ++blocks; }
    }
    const double t = nowUs() - t0; if (t < encUs) encUs = t;
  }
  static px1::Decoder dec; double decUs = 1e18; size_t outN = 0;
  for (int rep = 0; rep < 3; ++rep) {
    g_in = packed; g_rp = 0; dec.begin(rdf, nullptr); outN = 0;
    const double t0 = nowUs(); while (dec.get() >= 0) ++outN; const double t = nowUs() - t0; if (t < decUs) decUs = t;
  }
  const double perBlock = encUs / blocks;
  printf("[BENCH] frame engineRenderViewport: %.1f us (interlace off), %.1f us (interlace on)\n", frameUs[0], frameUs[1]);
  printf("[BENCH] PX1 encode: %zu B text -> %zu B (%.1f%%), %u blocks, %.1f us/block (256 B), %.2f us/KB\n",
         text.size(), packed.size(), 100.0 * packed.size() / text.size(), blocks, perBlock, encUs / (text.size() / 1024.0));
  printf("[BENCH] PX1 decode: %.2f us/KB of text%s\n", decUs / (outN / 1024.0), outN == text.size() ? "" : " (SIZE MISMATCH)");
  printf("[BENCH] ratio: one 256 B block = %.3f frames (interlace on); 1 KB text = %.3f frames; decode 1 KB = %.3f frames\n",
         perBlock / frameUs[1], (encUs / (text.size() / 1024.0)) / frameUs[1], (decUs / (outN / 1024.0)) / frameUs[1]);
  return 0;
}
