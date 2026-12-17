// Minespclone bare-metal ESP8266 (cnlohr/nosdk8266-style) entry translation unit.
// Auto-detects TFT / OLED / Dual display via displayDetect() (override with -DMINESPCLONE_DISPLAY=1|2|3)
// and enables real hardware bit-banged USB keyboard/mouse host on D8/D3.
#ifndef MINESPCLONE_DISPLAY
#define MINESPCLONE_DISPLAY 0
#endif

#include "../firmware/minespclone/device_platform.h"
#include "../firmware/minespclone/engine.h"
#include "../firmware/minespclone/device_session.h"
#include "../firmware/minespclone/device_ui.h"
#include "../firmware/minespclone/device_app.h"
#include "../firmware/minespclone/device_scheduler_diagnostics.h"

extern "C" void setup() {
  appSetup();
}

extern "C" void loop() {
  appLoop();
}
