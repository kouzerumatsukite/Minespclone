// Minespclone bare-metal ESP8266 (cnlohr/nosdk8266-style) entry translation unit.
// Forces TFT-only display (MINESPCLONE_DISPLAY=1) and enables real hardware bit-banged
// USB keyboard/mouse host on D8/D3 (usb_host.h sees ESP8266 && !MINESPCLONE_HOST_MOCK).
#define MINESPCLONE_DISPLAY 1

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
