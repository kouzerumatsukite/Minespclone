// Minespclone Espressif NONOS SDK (libmain/libnet80211/libpp/liblwip2) entry translation unit.
// Auto-detects TFT / OLED / Dual display via displayDetect() (override with -DMINESPCLONE_DISPLAY=1|2|3)
// using the nosdk8266 HSPI ST7735 + bit-banged I2C SSD1306 driver and NONOS Wi-Fi + raw lwIP HTTP/WS.
#ifndef MINESPCLONE_DISPLAY
#define MINESPCLONE_DISPLAY 0
#endif

#include "../../firmware/minespclone/src/minespclone_app.h"

extern "C" void setup() {
  appSetup();
}

extern "C" void loop() {
  appLoop();
}
