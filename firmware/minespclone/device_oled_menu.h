#pragma once
// Portable 128x64 SSD1306-style 1-bit menu canvas.
// Framebuffer layout matches SSD1306 page addressing: 128 bytes per 8-row page.
#include <stdint.h>
#include <stddef.h>
#include <string.h>

static constexpr int OLED_MENU_W = 128;
static constexpr int OLED_MENU_H = 64;
static constexpr size_t OLED_MENU_FB_SIZE = OLED_MENU_W * OLED_MENU_H / 8;

struct OledMenuItem {
  const char* label;
  const char* value;
};

class OledMenuCanvas {
public:
  uint8_t* pixels;

  OledMenuCanvas() : pixels(nullptr) {}
  explicit OledMenuCanvas(uint8_t* framebuffer) : pixels(framebuffer) {}
  void bind(uint8_t* framebuffer) { pixels = framebuffer; }

  void clear() { if (pixels) memset(pixels, 0, OLED_MENU_FB_SIZE); }

  bool pixel(int x, int y) const {
    if (!pixels || (unsigned)x >= OLED_MENU_W || (unsigned)y >= OLED_MENU_H) return false;
    const size_t i = (size_t)(y >> 3) * OLED_MENU_W + (unsigned)x;
    return (pixels[i] & (uint8_t)(1U << (y & 7))) != 0;
  }

  void setPixel(int x, int y, bool on = true) {
    if (!pixels || (unsigned)x >= OLED_MENU_W || (unsigned)y >= OLED_MENU_H) return;
    const size_t i = (size_t)(y >> 3) * OLED_MENU_W + (unsigned)x;
    const uint8_t mask = (uint8_t)(1U << (y & 7));
    if (on) pixels[i] |= mask;
    else pixels[i] &= (uint8_t)~mask;
  }

  void fillRect(int x, int y, int w, int h, bool on = true) {
    if (w <= 0 || h <= 0) return;
    const int x0 = x < 0 ? 0 : x;
    const int y0 = y < 0 ? 0 : y;
    const int x1 = x + w > OLED_MENU_W ? OLED_MENU_W : x + w;
    const int y1 = y + h > OLED_MENU_H ? OLED_MENU_H : y + h;
    for (int py = y0; py < y1; ++py)
      for (int px = x0; px < x1; ++px) setPixel(px, py, on);
  }

  void hline(int x, int y, int w, bool on = true) {
    if (w <= 0 || (unsigned)y >= OLED_MENU_H) return;
    const int x0 = x < 0 ? 0 : x;
    const int x1 = x + w > OLED_MENU_W ? OLED_MENU_W : x + w;
    for (int px = x0; px < x1; ++px) setPixel(px, y, on);
  }

  // Compact 5x7 uppercase font. Unsupported characters render as spaces.
  static const uint8_t* glyph(char c) {
    static const uint8_t blank[5] = {0,0,0,0,0};
    static const uint8_t A[5] = {0x7E,0x11,0x11,0x11,0x7E};
    static const uint8_t B[5] = {0x7F,0x49,0x49,0x49,0x36};
    static const uint8_t C[5] = {0x3E,0x41,0x41,0x41,0x22};
    static const uint8_t D[5] = {0x7F,0x41,0x41,0x22,0x1C};
    static const uint8_t E[5] = {0x7F,0x49,0x49,0x49,0x41};
    static const uint8_t F[5] = {0x7F,0x09,0x09,0x09,0x01};
    static const uint8_t G[5] = {0x3E,0x41,0x49,0x49,0x7A};
    static const uint8_t H[5] = {0x7F,0x08,0x08,0x08,0x7F};
    static const uint8_t I[5] = {0x00,0x41,0x7F,0x41,0x00};
    static const uint8_t J[5] = {0x20,0x40,0x41,0x3F,0x01};
    static const uint8_t K[5] = {0x7F,0x08,0x14,0x22,0x41};
    static const uint8_t L[5] = {0x7F,0x40,0x40,0x40,0x40};
    static const uint8_t M[5] = {0x7F,0x02,0x0C,0x02,0x7F};
    static const uint8_t N[5] = {0x7F,0x04,0x08,0x10,0x7F};
    static const uint8_t O[5] = {0x3E,0x41,0x41,0x41,0x3E};
    static const uint8_t P[5] = {0x7F,0x09,0x09,0x09,0x06};
    static const uint8_t Q[5] = {0x3E,0x41,0x51,0x21,0x5E};
    static const uint8_t R[5] = {0x7F,0x09,0x19,0x29,0x46};
    static const uint8_t S[5] = {0x46,0x49,0x49,0x49,0x31};
    static const uint8_t T[5] = {0x01,0x01,0x7F,0x01,0x01};
    static const uint8_t U[5] = {0x3F,0x40,0x40,0x40,0x3F};
    static const uint8_t V[5] = {0x1F,0x20,0x40,0x20,0x1F};
    static const uint8_t W[5] = {0x3F,0x40,0x38,0x40,0x3F};
    static const uint8_t X[5] = {0x63,0x14,0x08,0x14,0x63};
    static const uint8_t Y[5] = {0x07,0x08,0x70,0x08,0x07};
    static const uint8_t Z[5] = {0x61,0x51,0x49,0x45,0x43};
    static const uint8_t n0[5] = {0x3E,0x51,0x49,0x45,0x3E};
    static const uint8_t n1[5] = {0x00,0x42,0x7F,0x40,0x00};
    static const uint8_t n2[5] = {0x42,0x61,0x51,0x49,0x46};
    static const uint8_t n3[5] = {0x21,0x41,0x45,0x4B,0x31};
    static const uint8_t n4[5] = {0x18,0x14,0x12,0x7F,0x10};
    static const uint8_t n5[5] = {0x27,0x45,0x45,0x45,0x39};
    static const uint8_t n6[5] = {0x3C,0x4A,0x49,0x49,0x30};
    static const uint8_t n7[5] = {0x01,0x71,0x09,0x05,0x03};
    static const uint8_t n8[5] = {0x36,0x49,0x49,0x49,0x36};
    static const uint8_t n9[5] = {0x06,0x49,0x49,0x29,0x1E};
    static const uint8_t dash[5] = {0x08,0x08,0x08,0x08,0x08};
    static const uint8_t plus[5] = {0x08,0x08,0x3E,0x08,0x08};
    static const uint8_t colon[5] = {0x00,0x36,0x36,0x00,0x00};
    static const uint8_t dot[5] = {0x00,0x60,0x60,0x00,0x00};
    static const uint8_t slash[5] = {0x20,0x10,0x08,0x04,0x02};
    static const uint8_t percent[5] = {0x63,0x13,0x08,0x64,0x63};
    static const uint8_t less[5] = {0x08,0x14,0x22,0x41,0x00};
    static const uint8_t greater[5] = {0x00,0x41,0x22,0x14,0x08};
    static const uint8_t lparen[5] = {0x00,0x1C,0x22,0x41,0x00};
    static const uint8_t rparen[5] = {0x00,0x41,0x22,0x1C,0x00};
    static const uint8_t bang[5] = {0x00,0x00,0x5F,0x00,0x00};
    static const uint8_t equal[5] = {0x14,0x14,0x14,0x14,0x14};
    static const uint8_t underscore[5] = {0x40,0x40,0x40,0x40,0x40};
    static const uint8_t question[5] = {0x02,0x01,0x51,0x09,0x06};
    static const uint8_t comma[5] = {0x00,0x50,0x30,0x00,0x00};
    switch (c) {
      case ' ': return blank;
      case 'A': return A; case 'B': return B; case 'C': return C; case 'D': return D;
      case 'E': return E; case 'F': return F; case 'G': return G; case 'H': return H;
      case 'I': return I; case 'J': return J; case 'K': return K; case 'L': return L;
      case 'M': return M; case 'N': return N; case 'O': return O; case 'P': return P;
      case 'Q': return Q; case 'R': return R; case 'S': return S; case 'T': return T;
      case 'U': return U; case 'V': return V; case 'W': return W; case 'X': return X;
      case 'Y': return Y; case 'Z': return Z;
      case '0': return n0; case '1': return n1; case '2': return n2; case '3': return n3;
      case '4': return n4; case '5': return n5; case '6': return n6; case '7': return n7;
      case '8': return n8; case '9': return n9;
      case '-': return dash; case '+': return plus; case ':': return colon; case '.': return dot;
      case '/': return slash; case '%': return percent; case '<': return less; case '>': return greater;
      case '(': return lparen; case ')': return rparen; case '!': return bang; case '=': return equal;
      case '_': return underscore; case '?': return question; case ',': return comma;
      default: return blank;
    }
  }

  int drawText(int x, int y, const char* text, bool on = true, int maxChars = 21) {
    if (!text || maxChars <= 0) return x;
    int count = 0;
    for (; text[count] && count < maxChars; ++count) {
      char c = text[count];
      if (c >= 'a' && c <= 'z') c = (char)(c - 'a' + 'A');
      const uint8_t* g = glyph(c);
      for (int gx = 0; gx < 5; ++gx)
        for (int gy = 0; gy < 7; ++gy)
          if (g[gx] & (1U << gy)) setPixel(x + gx, y + gy, on);
      x += 6;
    }
    return x;
  }

  static int textWidth(const char* text, int maxChars = 21) {
    if (!text || maxChars <= 0) return 0;
    int n = 0;
    while (text[n] && n < maxChars) ++n;
    return n ? n * 6 - 1 : 0;
  }
};

// Renders the fixed OLED menu contract:
// rows 0-14 title HUD, row 15 separator, two menu rows, separator,
// then two contextual information rows.
// Returns the first visible item index (useful for scrollbar/host tests).
static inline int renderOledMenu(OledMenuCanvas& canvas,
                                 const char* title,
                                 const OledMenuItem* items, int itemCount,
                                 int cursor,
                                 const char* info1, const char* info2) {
  canvas.clear();
  if (!canvas.pixels) return 0;
  if (itemCount < 0) itemCount = 0;
  if (itemCount > 8) itemCount = 8;
  if (cursor < 0) cursor = 0;
  if (itemCount && cursor >= itemCount) cursor = itemCount - 1;

  // The physical OLED's yellow band occupies rows 0-15; only its title and divider light here.
  const int titleWidth = OledMenuCanvas::textWidth(title, 20);
  canvas.drawText((OLED_MENU_W - titleWidth) / 2, 4, title, true, 20);
  canvas.hline(0, 15, OLED_MENU_W, true);

  int top = 0;
  if (itemCount > 2) {
    top = cursor > 0 ? cursor - 1 : 0;
    if (top > itemCount - 2) top = itemCount - 2;
  }

  for (int row = 0; row < 2; ++row) {
    const int index = top + row;
    if (index >= itemCount) continue;
    const int y = row == 0 ? 18 : 29;
    const bool selected = index == cursor;
    if (selected) canvas.fillRect(0, y - 1, OLED_MENU_W, 10, true);

    const bool textOn = !selected; // selected row is black text on a lit blue-band background
    canvas.drawText(2, y, selected ? ">" : " ", textOn, 1);

    const char* label = items[index].label ? items[index].label : "";
    const char* value = items[index].value;
    const int valueWidth = OledMenuCanvas::textWidth(value, 10);
    const int valueX = value && value[0] ? OLED_MENU_W - 2 - valueWidth : OLED_MENU_W - 2;
    const int labelMax = (value && value[0]) ? (valueX - 10) / 6 : 19;
    canvas.drawText(9, y, label, textOn, labelMax);
    if (value && value[0]) canvas.drawText(valueX, y, value, textOn, 10);
  }

  canvas.hline(0, 40, OLED_MENU_W, true);
  canvas.drawText(3, 44, info1 ? info1 : "", true, 20);
  canvas.drawText(3, 54, info2 ? info2 : "", true, 20);
  return top;
}
