// Host test: OledMenuCanvas direct page-buffer mode (glyph blitter, page-mask fillRect) must be pixel-identical to
// the per-pixel sink path, for the identity layout and for the rotation-2 (flip180) panel buffer.
#define ESP8266 1
#define ARDUINO_ARCH_ESP8266 1
#include "mock/Arduino.h"
#include "../../firmware/minespclone/src/app/device_platform.h"
#include "../../firmware/minespclone/src/core/engine.h"
#include "../../firmware/minespclone/src/app/device_session.h"
#include "../../firmware/minespclone/src/ui/device_ui.h"
#include <cstdlib>
#include <cstring>

struct SinkBuf { uint8_t fb[1024]; bool flip; };
static void sinkPixel(void* c, int x, int y, bool on) {
  SinkBuf* s = (SinkBuf*)c;
  if (s->flip) { x = 127 - x; y = 63 - y; }
  uint8_t m = (uint8_t)(1U << (y & 7));
  if (on) s->fb[(y >> 3) * 128 + x] |= m; else s->fb[(y >> 3) * 128 + x] &= (uint8_t)~m;
}
static void sinkClear(void* c) { memset(((SinkBuf*)c)->fb, 0, 1024); }

int main() {
  int bad = 0, ops = 0;
  for (int flip = 0; flip < 2; ++flip) {
    SinkBuf sink; sink.flip = flip; memset(sink.fb, 0, sizeof sink.fb);
    uint8_t direct[1024]; memset(direct, 0, sizeof direct);
    OledMenuCanvas a, b;
    a.bindPixelSink(&sink, sinkPixel, sinkClear);
    b.bindDirect(direct, flip);
    srand(1234 + flip);
    const char* strs[] = {"Hello World 0123", "FPS 2.4  X:-12 Y:34", "~}{|  ()[]!?%&", "", "iiiiMMMMWWWW"};
    for (int n = 0; n < 600; ++n) {
      int op = rand() % 7, x = rand() % 160 - 20, y = rand() % 90 - 15, w = rand() % 70 - 3, h = rand() % 30 - 3;
      bool on = rand() & 1; const char* t = strs[rand() % 5];
      switch (op) {
        case 0: a.fillRect(x, y, w, h, on); b.fillRect(x, y, w, h, on); break;
        case 1: a.hline(x, y, w, on); b.hline(x, y, w, on); break;
        case 2: a.drawText(x, y, t, on); b.drawText(x, y, t, on); break;
        case 3: a.drawTextBig(x, y, t, on); b.drawTextBig(x, y, t, on); break;
        case 4: a.drawTextClipped(x, y, t, on, w); b.drawTextClipped(x, y, t, on, w); break;
        case 5: a.drawTextClippedSmall(x, y, t, on, w); b.drawTextClippedSmall(x, y, t, on, w); break;
        case 6: a.drawTextMarqueeSmall(x, y, t, on); b.drawTextMarqueeSmall(x, y, t, on); break;
      }
      ++ops;
      if (memcmp(sink.fb, direct, 1024) != 0) { printf("MISMATCH flip=%d op=%d n=%d x=%d y=%d w=%d h=%d on=%d '%s'\n", flip, op, n, x, y, w, h, on, t); ++bad; break; }
    }
    // pixel() read-back through the logical view
    for (int y = 0; y < 64 && !bad; ++y) for (int x = 0; x < 128; ++x)
      if (b.pixel(x, y) != (bool)(sink.fb[(((flip ? 63 - y : y)) >> 3) * 128 + (flip ? 127 - x : x)] & (1U << ((flip ? 63 - y : y) & 7)))) { printf("pixel() mismatch flip=%d\n", flip); ++bad; break; }
  }
  printf("[DIRECT] %d ops compared, %s\n", ops, bad ? "FAILED" : "identical");
  return bad ? 1 : 0;
}
