#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "../../firmware/minespclone/device_oled_transport.h"

struct MockSsd1306 {
  uint8_t framebuffer[OLED_MENU_FB_SIZE];
  unsigned flushes;
  MockSsd1306() : flushes(0) { memset(framebuffer, 0, sizeof(framebuffer)); }
  int width() const { return OLED_MENU_W; }
  int height() const { return OLED_MENU_H; }
  uint8_t* getBuffer() { return framebuffer; }
  void display() { ++flushes; }
};

int main() {
  uint8_t canvasBuffer[OLED_MENU_FB_SIZE] = {};
  OledMenuCanvas canvas(canvasBuffer);
  canvas.clear();
  canvas.setPixel(0, 0);
  canvas.setPixel(127, 63);
  canvas.setPixel(42, 16);

  MockSsd1306 display;
  assert(oledTransferMenuFrame(display, canvas.pixels, OLED_MENU_FB_SIZE));
  assert(display.flushes == 1);
  assert(memcmp(display.framebuffer, canvas.pixels, OLED_MENU_FB_SIZE) == 0);
  assert(display.framebuffer[0] == 0x01);
  assert(display.framebuffer[2 * OLED_MENU_W + 42] == 0x01);
  assert(display.framebuffer[7 * OLED_MENU_W + 127] == 0x80);

  assert(!oledTransferMenuFrame(display, nullptr, OLED_MENU_FB_SIZE));
  assert(!oledTransferMenuFrame(display, canvas.pixels, OLED_MENU_FB_SIZE - 1));
  assert(display.flushes == 1);

  struct WrongSizeDisplay : MockSsd1306 {
    int width() const { return 128; }
    int height() const { return 32; }
  } wrong;
  assert(!oledTransferMenuFrame(wrong, canvas.pixels, OLED_MENU_FB_SIZE));
  assert(wrong.flushes == 0);

  // Direct binding to the Adafruit-owned buffer avoids a redundant copy.
  OledMenuCanvas direct;
  direct.bind(display.getBuffer());
  direct.clear();
  direct.setPixel(9, 9);
  assert(oledTransferMenuFrame(display, direct.pixels, OLED_MENU_FB_SIZE));
  assert(display.flushes == 2);
  assert(display.framebuffer[OLED_MENU_W + 9] & (1U << 1));
  puts("OLED transport adapter tests: PASS (frame parity, bounds, direct buffer binding, one flush)");
  return 0;
}
