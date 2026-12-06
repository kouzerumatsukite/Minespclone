// Host-side 128x128 canvas preview for device_ui.h Wi-Fi password keyboard.
// Uses the project's real fonts.h rasterizer and font_kouzuNx7 asset.
// Build: g++ -std=c++17 -O2 tools/device_ui_canvas_preview.cpp -o device_ui_canvas_preview
// Run:   ./device_ui_canvas_preview [output-directory]
// The renderer is intentionally independent of Arduino/LovyanGFX; the same
// primitive API can be rebound to another pixel sink for future UI previews.

#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <string>
#include <stdexcept>

#define CANVAS_WIDTH 128
#define PROGMEM
#define IRAM_ATTR
#define pgm_read_byte(p) (*(const uint8_t*)(p))
#define pgm_read_word_unaligned(p) (*(const uint16_t*)(p))
#define pgm_read_dword_unaligned(p) (*(const uint32_t*)(p))
#include "firmware/minespclone/fonts.h"

void pixel(int, int, int, int) {} // fonts.h default sink; replaced with font_drawfunc().

namespace preview {
constexpr int W = 128, H = 128;

struct Canvas {
  std::array<uint16_t, W * H> pixels{};

  void clear(uint16_t color) { pixels.fill(color); }
  void pixel(int x, int y, uint16_t color) {
    if ((unsigned)x < W && (unsigned)y < H) pixels[y * W + x] = color;
  }
  void fillRect(int x, int y, int w, int h, uint16_t color) {
    const int x0 = std::max(0, x), y0 = std::max(0, y);
    const int x1 = std::min(W, x + w), y1 = std::min(H, y + h);
    for (int py = y0; py < y1; ++py)
      for (int px = x0; px < x1; ++px) pixel(px, py, color);
  }
  void drawRect(int x, int y, int w, int h, uint16_t color) {
    if (w <= 0 || h <= 0) return;
    fillRect(x, y, w, 1, color); fillRect(x, y + h - 1, w, 1, color);
    fillRect(x, y, 1, h, color); fillRect(x + w - 1, y, 1, h, color);
  }
  void writePpm(const std::string& path) const {
    FILE* f = std::fopen(path.c_str(), "wb");
    if (!f) throw std::runtime_error("cannot open " + path);
    std::fprintf(f, "P6\n%d %d\n255\n", W, H);
    for (uint16_t c : pixels) {
      const uint8_t rgb[3] = {
        (uint8_t)((((c >> 11) & 31) * 255 + 15) / 31),
        (uint8_t)((((c >> 5) & 63) * 255 + 31) / 63),
        (uint8_t)(((c & 31) * 255 + 15) / 31)
      };
      std::fwrite(rgb, 1, 3, f);
    }
    std::fclose(f);
  }
};

static Canvas* active = nullptr;
static uint16_t blend565(uint16_t fg, uint16_t bg, unsigned a) {
  if (a >= 255) return fg;
  const unsigned ia = 255 - a;
  const unsigned r = (((fg >> 11) & 31) * a + ((bg >> 11) & 31) * ia + 127) / 255;
  const unsigned g = (((fg >> 5) & 63) * a + ((bg >> 5) & 63) * ia + 127) / 255;
  const unsigned b = ((fg & 31) * a + (bg & 31) * ia + 127) / 255;
  return (uint16_t)((r << 11) | (g << 5) | b);
}
static void fontPixel(int x, int y, int color, int alpha) {
  if (active && alpha > 0 && (unsigned)x < W && (unsigned)y < H)
    active->pixel(x, y, blend565((uint16_t)color, active->pixels[y * W + x], (unsigned)std::min(alpha, 255)));
}

constexpr uint16_t C(uint8_t r, uint8_t g, uint8_t b) {
  return (uint16_t)(((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3));
}
constexpr uint16_t BG       = C(10, 15, 28);
constexpr uint16_t HEAD     = C(20, 35, 60);
constexpr uint16_t KEY      = C(31, 41, 55);
constexpr uint16_t SELECT   = C(16, 185, 129);
constexpr uint16_t WHITE    = C(245, 248, 255);
constexpr uint16_t CYAN     = C(34, 211, 238);
constexpr uint16_t GREY     = C(75, 85, 99);
constexpr uint16_t FIELD    = C(18, 27, 43);
constexpr uint16_t GREEN    = C(132, 204, 22);
constexpr uint16_t PURPLE   = C(167, 139, 250);

static void text(Canvas& c, const char* s, int x, int y, uint16_t fg,
                 uint16_t bg = BG, const font_1b8p* face = &font_kouzuNx7) {
  active = &c;
  font_load(face, 1);
  font_setClip(0, W);
  font_drawfunc(fontPixel);
  // Integer-aligned rendering mirrors menuFontDrawTft()'s font_text call.
  font_text(s, (float)x, (float)y, fg, 255);
}
static int textWidth(const char* s) {
  font_load(&font_kouzuNx7, 1);
  return font_width(s);
}
static void centeredText(Canvas& c, const char* s, int x, int y, int w,
                         uint16_t fg, uint16_t bg = KEY) {
  text(c, s, x + (w - textWidth(s)) / 2, y, fg, bg);
}
static void button(Canvas& c, const char* label, int x, int y, int w,
                   bool selected = false, uint16_t normal = KEY) {
  const uint16_t bg = selected ? SELECT : normal;
  const uint16_t fg = selected ? BG : WHITE;
  c.fillRect(x, y, w, 14, bg);
  c.drawRect(x, y, w, 14, selected ? CYAN : GREY);
  centeredText(c, label, x, y + 4, w, fg, bg);
}
static void key(Canvas& c, char ch, int x, int y, bool selected = false) {
  const uint16_t bg = selected ? SELECT : KEY;
  c.fillRect(x, y, 11, 14, bg);
  c.drawRect(x, y, 11, 14, selected ? CYAN : GREY);
  char s[2] = {ch, 0};
  centeredText(c, s, x, y + 4, 11, selected ? BG : WHITE, bg);
}

// Page IDs mirror device_ui.h's wifi_keyboard_numbers/symbols state.
enum Page { abc, ABC, NUM, SYM };
static void renderKeyboard(Canvas& c, Page page) {
  c.clear(BG);
  c.fillRect(0, 0, 128, 16, HEAD);
  text(c, "ENTER PASSWORD", 4, 5, CYAN, HEAD, &font_kouzuNx8);

  text(c, "Network name here", 4, 20, WHITE, BG);
  c.fillRect(3, 29, 122, 16, FIELD);
  c.drawRect(3, 29, 122, 16, GREY);
  text(c, "***************", 7, 33, GREEN, FIELD);
  button(c, "SHOW", 98, 30, 26, false, FIELD);

  static const char* alphalo[3] = {"qwertyuiop", "asdfghjkl", "zxcvbnm"};
  static const char* alphahi[3] = {"QWERTYUIOP", "ASDFGHJKL", "ZXCVBNM"};
  static const char* numbers[3] = {"1234567890", "@#$%&-+()", "_!?.,;="};
  static const char* symbols[3] = {"1234567890", "[\\]^`{|}~", "\"'*/:<>"};
  const char** rows = 
	page == abc ? alphalo :
	page == ABC ? alphahi : 
	page == NUM ? numbers : symbols;

  // Match the merged device_ui.h keyboard coordinates and control slots.
  for (unsigned row = 0; row < 2; ++row) {
    const int startX = row == 1 ? 10 : 4;
    for (unsigned col = 0; col < std::strlen(rows[row]); ++col)
      key(c, rows[row][col], startX + (int)col * 12, 48 + (int)row * 16);
  }
  const char* row2 = rows[2];
  button(c, "SFT", 2, 80, 19, (page == ABC) || (page == SYM));

  for (unsigned i = 0; i < std::strlen(row2) && i < 7; ++i)
    key(c, row2[i], 22 + (int)i * 12, 80);
  button(c, "DEL", 106, 80, 19);
  
  button(c, "BACK", 72, 98, 28, false, PURPLE);
  button(c, "SPACE", 32, 98, 38);
  button(c, "?123", 2, 98, 28, (page == NUM) || (page == SYM));
  button(c, "DONE", 102, 98, 24, false, C(22, 101, 52));
  text(c, "Use arrows to move / select", 4, 117, WHITE, BG);
}
} // namespace preview

int main(int argc, char** argv) {
  const std::string out = argc > 1 ? argv[1] : "preview";
  std::filesystem::create_directories(out);
  preview::Canvas canvas;
  const char* names[] = {"lowercase", "uppercase", "numbers", "symbols"};
  const preview::Page pages[] = {preview::abc, preview::ABC, preview::NUM, preview::SYM};
  for (int i = 0; i < 4; ++i) {
    preview::renderKeyboard(canvas, pages[i]);
    canvas.writePpm(out + "/wifi_keyboard_" + names[i] + ".ppm");
  }
  std::printf("Rendered three 128x128 Wi-Fi keyboard canvases to %s\n", out.c_str());
  return 0;
}
