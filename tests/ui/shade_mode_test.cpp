// V63go: OLED output mode Shade: 4x2 Bayer (2x4 while V-Sweep renders), one exact level per face: top 8/8 dots,
// X side 6/8, Z side 4/8, bottom 2/8, sky black; each level holds at brightness -1..+1.
//   g++ -std=gnu++17 -w -O0 -Itests/ui/mock -I. tests/ui/shade_mode_test.cpp -o /tmp/shade && /tmp/shade
#define ESP8266 1
#define ARDUINO_ARCH_ESP8266 1
#include "mock/Arduino.h"
#include "../../firmware/minespclone/src/app/device_platform.h"
#include "../../firmware/minespclone/src/core/engine.h"
#include "../../firmware/minespclone/src/app/device_session.h"
#include "../../firmware/minespclone/src/ui/device_ui.h"
using deviceOledScreens::ditherPixelMode;
static int fails = 0;
#define CHECK(c) do { if (!(c)) { ++fails; printf("FAIL line %d: %s\n", __LINE__, #c); } } while (0)
static int dots(uint16_t p, uint8_t mode, int bias, int w, int h) {
  int n = 0; for (int y = 0; y < h; ++y) for (int x = 0; x < w; ++x) n += ditherPixelMode(p, x, y, mode, bias, false); return n;
}
int main() {
  g_display.output_on_oled = true; g_output.output_mode = 5; applyOutputMode();
  CHECK(g_output.render_style == RS_SHADE_GRAY && g_output.oled_dither == DITHER_BAYER42);
  const int want[4] = {8, 6, 4, 2};
  for (int f = 0; f < 4; ++f) {
    const uint16_t p = renderStyleHit(1, (uint8_t)f, 0, 0, 0, 0, 0, 1);
    for (int b = -1; b <= 1; ++b) {
      CHECK(dots(p, DITHER_BAYER42, b, 4, 2) == want[f]);   // 4x2 tile
      CHECK(dots(p, DITHER_BAYER24, b, 2, 4) == want[f]);   // V-Sweep: the 2x4 transpose
    }
  }
  CHECK(renderSky(0) == 0 && renderSky(9000) == 0);       // sky black
  g_display.output_on_oled = false; g_output.output_mode = 3; applyOutputMode();   // TFT 1x1x1 Shaded keeps its colours
  CHECK(g_output.render_style == RS_SHADED && renderStyleHit(4, 1, 0, 0, 0, 0, 0, 1) == styleBlockColor(4, 199));
  // V63hi: the Chunk inspector's colours: grass top #71a54d, X side .78, Z side .9, bottom .55
  CHECK(renderStyleHit(4, 0, 0, 0, 0, 0, 0, 1) == styleRgb565(113, 165, 77));
  CHECK(renderStyleHit(4, 2, 0, 0, 0, 0, 0, 1) == styleRgb565(113 * 230 / 255, 165 * 230 / 255, 77 * 230 / 255));
  CHECK(renderStyleHit(4, 3, 0, 0, 0, 0, 0, 1) == styleRgb565(113 * 140 / 255, 165 * 140 / 255, 77 * 140 / 255));
  g_output.output_mode = 2; applyOutputMode();   // TFT Block ID: flat inspector colour
  CHECK(g_output.render_style == RS_BLOCK_ID && renderStyleHit(6, 2, 0, 0, 0, 0, 0, 1) == styleRgb565(67, 140, 194));
  printf("[SHADE] %s (%d failed)\n", fails ? "FAIL" : "ok", fails);
  return fails ? 1 : 0;
}
