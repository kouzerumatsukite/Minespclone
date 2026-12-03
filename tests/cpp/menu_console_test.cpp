#include <cassert>
#include <cstdint>
#include <cstdio>
#include "../../firmware/minespclone/menu_console.h"

static uint16_t rgb565(unsigned r, unsigned g, unsigned b) {
  return (uint16_t)(((r & 0xF8U) << 8) | ((g & 0xFCU) << 3) | (b >> 3));
}

int main() {
  MenuConsole c;
  c.print("STA ");
  c.print("\x1b[32m192.168.1.2\x1b[0m");
  assert(c.displayChar(1, 0) == 'S');
  assert(c.displayChar(1, 4) == '1');
  assert(c.displayColor(1, 0) == 0xFFFF);
  assert(c.displayColor(1, 4) == rgb565(0, 170, 0));

  c.clear();
  c.println("one");
  assert(c.displayChar(1, 0) == 'o');
  assert(c.displayChar(1, 1) == 'n');
  assert(c.displayChar(1, 2) == 'e');
  assert(c.displayChar(0, 0) == ' ');

  c.clear();
  c.print("one\ntwo\nthree\nfour");
  assert(c.displayChar(0, 0) == 't');
  assert(c.displayChar(1, 0) == 'f');

  c.newline();
  c.print("five");
  assert(c.displayChar(0, 0) == 'f');
  assert(c.displayChar(1, 0) == 'f');
  assert(c.displayChar(1, 1) == 'i');

  c.clear();
  c.print("\x1b[38;2;255;0;0mR\x1b[38;5;46mG\x1b[0mW");
  assert(c.displayColor(1, 0) == rgb565(255, 0, 0));
  assert(c.displayColor(1, 1) == rgb565(0, 255, 0));
  assert(c.displayColor(1, 2) == 0xFFFF);

  c.clear();
  c.print("123456789012345678901234X");
  assert(c.displayChar(0, 23) == '4');
  assert(c.displayChar(1, 0) == 'X');

  c.clear();
  c.print("12345678901234567890 WORD");
  assert(c.displayChar(0, 0) == '1');
  assert(c.displayChar(0, 19) == '0');
  assert(c.displayChar(1, 0) == 'W');
  assert(c.displayChar(1, 3) == 'D');

  c.clear();
  c.print("123456789012345678901234567890");
  assert(c.displayChar(0, 23) == '4');
  assert(c.displayChar(1, 0) == '5'); // A word wider than the row still hard-wraps.

  c.clear();
  for (unsigned i = 1; i <= 10; ++i) {
    char line[8];
    snprintf(line, sizeof(line), "line%u", i);
    c.println(line);
  }
  assert(MenuConsole::ROWS == 32);
  assert(c.lineCount() == 10); // All ten lines are retained.
  assert(c.lineChar(0, 0) == 'l' && c.lineChar(0, 5) == '0'); // line10
  assert(c.lineChar(9, 0) == 'l' && c.lineChar(9, 4) == '1'); // line1
  assert(c.historyChar(0, 0, 0) == 'l' && c.historyChar(0, 4, 0) == '7'); // line7
  assert(c.historyChar(3, 0, 0) == 'l' && c.historyChar(3, 5, 0) == '0'); // line10
  assert(c.historyChar(0, 0, 1) == 'l' && c.historyChar(0, 4, 1) == '6'); // older page offset
  assert(c.maxHistoryOffset() == 6);
  assert(c.maxHistoryOffsetFor(6) == 4);
  assert(c.windowChar(5, 0, 0, 6) == 'l'); // newest line at bottom
  assert(c.windowChar(5, 5, 0, 6) == '0'); // line10
  assert(c.windowChar(0, 4, 4, 6) == '1'); // scrolled older window starts at line1
  c.println("");
  c.println("");
  assert(c.lineChar(0, 0) == 'l' && c.lineChar(0, 5) == '0'); // Empty lines do not hide latest output.

  puts("menu_console_test: PASS (32-line history, 2-line live view, scrollable windows, word wrap, ANSI colors)");
  return 0;
}
