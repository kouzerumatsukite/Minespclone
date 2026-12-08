// g++ -std=gnu++17 -I examples/oled_2bit_test tests/cpp/oled_hexcmd_test.cpp -o /tmp/t && /tmp/t
#include "oled_hexcmd.h"
#include <cassert>
#include <cstdio>
int main() {
  uint8_t b[8];
  assert(oledParseHex("D5 F0", b, 8) == 2 && b[0] == 0xD5 && b[1] == 0xF0);
  assert(oledParseHex("0xA8,0x3f", b, 8) == 2 && b[0] == 0xA8 && b[1] == 0x3F);
  assert(oledParseHex("81CF", b, 8) == 2 && b[0] == 0x81 && b[1] == 0xCF);
  assert(oledParseHex("  ae\r\n", b, 8) == 1 && b[0] == 0xAE);
  assert(oledParseHex("", b, 8) == 0);
  assert(oledParseHex("D", b, 8) == -1);        // odd digit count
  assert(oledParseHex("D5 F", b, 8) == -1);
  assert(oledParseHex("ZZ", b, 8) == -1);
  assert(oledParseHex("1 2", b, 8) == -1);      // single digits are not accepted
  assert(oledParseHex("00 01 02 03 04 05 06 07 08", b, 8) == -1);   // overflow
  printf("oled_hexcmd_test passed\n");
}
