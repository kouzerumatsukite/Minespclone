#pragma once
// Portable rolling ANSI diagnostic history. Two colours only: normal (white) and alert (red); an alert cell is
// the character with bit 7 set, so one byte per cell holds both (ASCII uses 7 bits). Other SGR colours map to
// normal text, except red-dominant ones, which map to alert. The TFT console window adapts to the
// space above its bottom-pinned status HUD; the full-screen viewer can scroll history.
#include <stdint.h>
#include <string.h>
#include <stdlib.h>

class MenuConsole {
public:
  static constexpr unsigned ROWS = 32;
  static constexpr unsigned COLS = 24;
  static constexpr unsigned LIVE_ROWS = 2;
  static constexpr unsigned HISTORY_ROWS = 4;

  MenuConsole()
    : storage_(nullptr), chars_(nullptr),
      row_(0), col_(0), line_count_(0), current_has_content_(false),
      alert_(false), bold_(false) {}

  // Allocate the rolling history only when the first output arrives: one 768-byte plane of characters
  // (bit 7 = alert colour).
  size_t heapBytes() const { return storage_ ? STORAGE_BYTES : 0U; }   // V63gd: Memory view > Log
  bool ensureStorage() {
    if (storage_) return true;
    uint8_t* block = (uint8_t*)malloc(STORAGE_BYTES);
    if (!block) return false;
    storage_ = block;
    chars_ = (uint8_t (*)[COLS])block;
    memset(chars_, ' ', CHAR_BYTES);
    return true;
  }

  void clear() {
    if (storage_) memset(chars_, ' ', CHAR_BYTES);
    row_ = 0;
    col_ = 0;
    line_count_ = 0;
    current_has_content_ = false;
    alert_ = false;
    bold_ = false;
  }

  // Accepts printable text and ANSI SGR color escapes (16-color, 256-color and true color forms are parsed;
  // see the two-colour note at the top).
  void print(const char* text) {
    if (!text || !*text || !ensureStorage()) return;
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
        const bool atWordStart = col_ == 0 || (chars_[row_][col_ - 1U] & 0x7FU) == ' ';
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
    if (!storage_) { col_ = 0; current_has_content_ = false; return; }
    // Empty cursor rows are not history entries. Do not advance through the
    // ring on repeated newlines, or the latest completed line would move.
    if (current_has_content_) row_ = (row_ + 1U) % ROWS;
    col_ = 0;
    current_has_content_ = false;
  }

  // Number of retained non-empty output lines, including a partially written line.
  unsigned lineCount() const { return storage_ ? line_count_ : 0U; }
  unsigned cursorColumn() const { return storage_ ? col_ : 0U; }

  // linesBack=0 is the newest retained line; larger values walk into history.
  char lineChar(unsigned linesBack, unsigned column) const {
    if (!storage_ || column >= COLS || linesBack >= line_count_) return ' ';
    const unsigned newest = current_has_content_ ? row_ : (row_ + ROWS - 1U) % ROWS;
    const unsigned index = (newest + ROWS - (linesBack % ROWS)) % ROWS;
    return (char)(chars_[index][column] & 0x7FU);
  }

  uint16_t lineColor(unsigned linesBack, unsigned column) const {
    if (!storage_ || column >= COLS || linesBack >= line_count_) return NORMAL_RGB565;
    const unsigned newest = current_has_content_ ? row_ : (row_ + ROWS - 1U) % ROWS;
    const unsigned index = (newest + ROWS - (linesBack % ROWS)) % ROWS;
    return (chars_[index][column] & 0x80U) ? ALERT_RGB565 : NORMAL_RGB565;
  }

  // Compatibility view for the compact two-row footer, oldest first.
  char displayChar(unsigned displayRow, unsigned column) const {
    if (displayRow >= LIVE_ROWS) return ' ';
    return lineChar(LIVE_ROWS - 1U - displayRow, column);
  }
  uint16_t displayColor(unsigned displayRow, unsigned column) const {
    if (displayRow >= LIVE_ROWS) return NORMAL_RGB565;
    return lineColor(LIVE_ROWS - 1U - displayRow, column);
  }

  // Four-row history page, newest at the bottom. scrollOffset=0 follows live output.
  char historyChar(unsigned displayRow, unsigned column, unsigned scrollOffset) const {
    if (displayRow >= HISTORY_ROWS) return ' ';
    return lineChar(HISTORY_ROWS - 1U - displayRow + scrollOffset, column);
  }
  uint16_t historyColor(unsigned displayRow, unsigned column, unsigned scrollOffset) const {
    if (displayRow >= HISTORY_ROWS) return NORMAL_RGB565;
    return lineColor(HISTORY_ROWS - 1U - displayRow + scrollOffset, column);
  }
  // Variable-height history window used by the dedicated full-screen log view.
  // Newest output stays at the bottom when scrollOffset is zero.
  char windowChar(unsigned displayRow, unsigned column, unsigned scrollOffset,
                  unsigned visibleRows) const {
    if (displayRow >= visibleRows) return ' ';
    return lineChar(visibleRows - 1U - displayRow + scrollOffset, column);
  }
  uint16_t windowColor(unsigned displayRow, unsigned column, unsigned scrollOffset,
                       unsigned visibleRows) const {
    if (displayRow >= visibleRows) return NORMAL_RGB565;
    return lineColor(visibleRows - 1U - displayRow + scrollOffset, column);
  }
  unsigned maxHistoryOffset() const {
    return storage_ && line_count_ > HISTORY_ROWS ? line_count_ - HISTORY_ROWS : 0U;
  }
  unsigned maxHistoryOffsetFor(unsigned visibleRows) const {
    return storage_ && line_count_ > visibleRows ? line_count_ - visibleRows : 0U;
  }

private:
  static constexpr unsigned CHAR_BYTES = ROWS * COLS;
  static constexpr unsigned STORAGE_BYTES = CHAR_BYTES;
  static constexpr uint16_t NORMAL_RGB565 = 0xC618;   // light gray (192,192,192)
  static constexpr uint16_t ALERT_RGB565 = 0x9800;   // web-safe red 0x990000, the shade the red SGR used before

  uint8_t* storage_;
  uint8_t (*chars_)[COLS];
  unsigned row_;
  unsigned col_;
  unsigned line_count_;
  bool current_has_content_;
  bool alert_;
  bool bold_;

  // Web-safe RGB palette: six levels per channel (00, 33, 66, 99, CC, FF).
  // Index = red*36 + green*6 + blue, yielding 216 colors in [0, 215].
  static uint8_t webSafeIndex(unsigned r, unsigned g, unsigned b) {
    unsigned ri = (r + 25U) / 51U;
    unsigned gi = (g + 25U) / 51U;
    unsigned bi = (b + 25U) / 51U;
    if (ri > 5U) ri = 5U;
    if (gi > 5U) gi = 5U;
    if (bi > 5U) bi = 5U;
    return (uint8_t)(ri * 36U + gi * 6U + bi);
  }

  static uint8_t basicColor(unsigned index) {
    static const uint8_t rgb[16][3] = {
      {0,0,0}, {170,0,0}, {0,170,0}, {170,85,0},
      {0,0,170}, {170,0,170}, {0,170,170}, {170,170,170},
      {85,85,85}, {255,85,85}, {85,255,85}, {255,255,85},
      {85,85,255}, {255,85,255}, {85,255,255}, {255,255,255}
    };
    if (index > 15U) index = 7U;
    return webSafeIndex(rgb[index][0], rgb[index][1], rgb[index][2]);
  }

  static uint8_t indexedColor(unsigned index) {
    if (index < 16U) return basicColor(index);
    if (index >= 232U) {
      const unsigned v = 8U + (index - 232U) * 10U;
      return webSafeIndex(v, v, v);
    }
    index -= 16U;
    const unsigned r = index / 36U;
    const unsigned g = (index / 6U) % 6U;
    const unsigned b = index % 6U;
    // xterm's 6x6x6 cube uses 0,95,135,175,215,255; quantize those
    // levels into the web-safe 0,51,102,153,204,255 palette.
    const unsigned levels[6] = {0, 95, 135, 175, 215, 255};
    return webSafeIndex(levels[r], levels[g], levels[b]);
  }

  void put(char c) {
    if (col_ >= COLS) newline();
    if (!current_has_content_) {
      memset(chars_[row_], ' ', COLS);
      if (line_count_ < ROWS) ++line_count_;
      current_has_content_ = true;
    }
    chars_[row_][col_] = (uint8_t)((uint8_t)c | (alert_ ? 0x80U : 0U));
    ++col_;
  }

  // Alert = a red-dominant web-safe colour (index = r*36 + g*6 + b, six levels per channel).
  static bool isAlertIndex(unsigned index) {
    if (index > 215U) index = 215U;
    const unsigned r = index / 36U, g = (index / 6U) % 6U, b = index % 6U;
    return r >= 3U && r >= g + 2U && r >= b + 2U;
  }

  void applySgr(const unsigned* p, unsigned count) {
    if (!count) { alert_ = false; bold_ = false; return; }
    for (unsigned i = 0; i < count; ++i) {
      const unsigned code = p[i];
      if (code == 0) { alert_ = false; bold_ = false; }
      else if (code == 1) bold_ = true;
      else if (code == 22) bold_ = false;
      else if (code == 39) alert_ = false;
      else if (code >= 30 && code <= 37) alert_ = isAlertIndex(basicColor(code - 30U + (bold_ ? 8U : 0U)));
      else if (code >= 90 && code <= 97) alert_ = isAlertIndex(basicColor(code - 90U + 8U));
      else if (code == 38 && i + 2 < count && p[i+1] == 5) {
        alert_ = isAlertIndex(indexedColor(p[i+2])); i += 2;
      } else if (code == 38 && i + 4 < count && p[i+1] == 2) {
        alert_ = isAlertIndex(webSafeIndex(p[i+2], p[i+3], p[i+4])); i += 4;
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
