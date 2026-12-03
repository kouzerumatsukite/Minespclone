#pragma once
// Portable two-line rolling ANSI-style diagnostic buffer. Two other rows are pinned network status.
// Stores a color per character; rendering is delegated to the platform UI.
#include <stdint.h>
#include <string.h>

class MenuConsole {
public:
  static constexpr unsigned ROWS = 2;
  static constexpr unsigned COLS = 24;

  MenuConsole() { clear(); }

  void clear() {
    memset(chars_, ' ', sizeof(chars_));
    memset(colors_, 0, sizeof(colors_));
    row_ = 0;
    col_ = 0;
    line_count_ = 1;
    color_ = 0xFFFF;
    bold_ = false;
  }

  // Accepts printable text and ANSI SGR color escapes. Supported colors:
  // 16-color SGR, 256-color (38;5;n), and true color (38;2;r;g;b).
  void print(const char* text) {
    if (!text) return;
    while (*text) {
      const unsigned char c = (unsigned char)*text++;
      if (c == 0x1B && *text == '[') {
        ++text;
        parseSgr(text);
        continue;
      }
      if (c == '\n') { newline(); continue; }
      if (c == '\r') { col_ = 0; continue; }
      if (c == '\b') { if (col_) --col_; continue; }
      if (c == '\t') {
        const unsigned target = (col_ + 4U) & ~3U;
        while (col_ < target) put(' ');
        continue;
      }
      if (c >= 32 && c <= 126) {
        // If a whole word fits on one row but not in the remaining columns,
        // move it intact to the next row. Oversized tokens still hard-wrap.
        const bool atWordStart = col_ == 0 || chars_[row_][col_ - 1U] == ' ';
        if (atWordStart && c != ' ' && col_ > 0) {
          unsigned wordLength = 1;
          const char* look = text;
          while (*look && *look != ' ' && *look != '\n' && *look != '\r' &&
                 *look != '\t' && (unsigned char)*look >= 32 && (unsigned char)*look <= 126) {
            ++wordLength;
            ++look;
          }
          if (wordLength <= COLS && col_ + wordLength > COLS) newline();
        }
        put((char)c);
      }
    }
  }

  void println(const char* text) {
    print(text);
    newline();
  }

  void newline() {
    row_ = (row_ + 1U) % ROWS;
    memset(chars_[row_], ' ', COLS);
    memset(colors_[row_], 0, sizeof(colors_[row_]));
    col_ = 0;
    if (line_count_ < ROWS) ++line_count_;
  }

  // Display rows are chronological and bottom-aligned. An empty cursor row
  // after a trailing newline is not counted as output.
  unsigned cursorColumn() const { return col_; }

  unsigned visibleLines() const {
    const unsigned n = line_count_ - ((col_ == 0 && line_count_ > 0) ? 1U : 0U);
    return n;
  }

  char displayChar(unsigned displayRow, unsigned column) const {
    if (displayRow >= ROWS || column >= COLS) return ' ';
    const unsigned visible = visibleLines();
    const unsigned blankRows = ROWS - visible;
    if (displayRow < blankRows) return ' ';
    const unsigned first = (row_ + ROWS - visible + (col_ ? 1U : 0U)) % ROWS;
    const unsigned index = (first + displayRow - blankRows) % ROWS;
    return chars_[index][column];
  }

  uint16_t displayColor(unsigned displayRow, unsigned column) const {
    if (displayRow >= ROWS || column >= COLS) return 0xFFFF;
    const unsigned visible = visibleLines();
    const unsigned blankRows = ROWS - visible;
    if (displayRow < blankRows) return 0xFFFF;
    const unsigned first = (row_ + ROWS - visible + (col_ ? 1U : 0U)) % ROWS;
    const unsigned index = (first + displayRow - blankRows) % ROWS;
    return colors_[index][column];
  }

private:
  char chars_[ROWS][COLS];
  uint16_t colors_[ROWS][COLS];
  unsigned row_;
  unsigned col_;
  unsigned line_count_;
  uint16_t color_;
  bool bold_;

  static uint16_t rgb565(unsigned r, unsigned g, unsigned b) {
    return (uint16_t)(((r & 0xF8U) << 8) | ((g & 0xFCU) << 3) | (b >> 3));
  }

  static uint16_t basicColor(unsigned index) {
    static const uint8_t rgb[16][3] = {
      {0,0,0}, {170,0,0}, {0,170,0}, {170,85,0},
      {0,0,170}, {170,0,170}, {0,170,170}, {170,170,170},
      {85,85,85}, {255,85,85}, {85,255,85}, {255,255,85},
      {85,85,255}, {255,85,255}, {85,255,255}, {255,255,255}
    };
    if (index > 15) index = 7;
    return rgb565(rgb[index][0], rgb[index][1], rgb[index][2]);
  }

  static uint16_t indexedColor(unsigned index) {
    if (index < 16) return basicColor(index);
    if (index >= 232) {
      const unsigned v = 8U + (index - 232U) * 10U;
      return rgb565(v, v, v);
    }
    index -= 16;
    const unsigned r = index / 36U;
    const unsigned g = (index / 6U) % 6U;
    const unsigned b = index % 6U;
    const unsigned levels[6] = {0, 95, 135, 175, 215, 255};
    return rgb565(levels[r], levels[g], levels[b]);
  }

  void put(char c) {
    if (col_ >= COLS) newline();
    chars_[row_][col_] = c;
    colors_[row_][col_] = color_;
    ++col_;
  }

  void applySgr(const unsigned* p, unsigned count) {
    if (!count) { color_ = basicColor(7); bold_ = false; return; }
    for (unsigned i = 0; i < count; ++i) {
      const unsigned code = p[i];
      if (code == 0) { color_ = 0xFFFF; bold_ = false; }
      else if (code == 1) bold_ = true;
      else if (code == 22) bold_ = false;
      else if (code == 39) color_ = 0xFFFF;
      else if (code >= 30 && code <= 37) color_ = basicColor(code - 30U + (bold_ ? 8U : 0U));
      else if (code >= 90 && code <= 97) color_ = basicColor(code - 90U + 8U);
      else if (code == 38 && i + 2 < count && p[i+1] == 5) {
        color_ = indexedColor(p[i+2]); i += 2;
      } else if (code == 38 && i + 4 < count && p[i+1] == 2) {
        color_ = rgb565(p[i+2], p[i+3], p[i+4]); i += 4;
      }
    }
  }

  void parseSgr(const char*& text) {
    unsigned params[8] = {};
    unsigned count = 0;
    unsigned value = 0;
    bool haveValue = false;
    while (*text) {
      const char c = *text++;
      if (c >= '0' && c <= '9') {
        value = value * 10U + (unsigned)(c - '0');
        if (value > 255U) value = 255U;
        haveValue = true;
      } else if (c == ';' || c == 'm') {
        if (count < sizeof(params)/sizeof(params[0])) params[count++] = haveValue ? value : 0U;
        value = 0; haveValue = false;
        if (c == 'm') break;
      } else {
        // Unsupported CSI sequence: consume through its final byte.
        while (*text && (*text < '@' || *text > '~')) ++text;
        if (*text) ++text;
        return;
      }
    }
    applySgr(params, count);
  }
};
