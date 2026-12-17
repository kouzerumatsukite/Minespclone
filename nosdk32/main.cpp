// Minespclone bare-metal offline ESP32 (nosdk32) entry translation unit.
// Zero FreeRTOS, zero ESP-IDF, zero Wi-Fi/BLE blobs: offline rendering only
// (ST7735 over hardware VSPI + SSD1306 over I2C + serial keyboard/mouse input).
#ifndef MINESPCLONE_DISPLAY
#define MINESPCLONE_DISPLAY 0
#endif
#ifndef MINESPCLONE_GEN_JOBS
#define MINESPCLONE_GEN_JOBS 0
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

// ---- Minimal bare-metal C++ allocation operators (zero libstdc++ overhead) ----
#include <new>
#include <stdlib.h>

namespace std { const nothrow_t nothrow{}; }

void* operator new(size_t n) { return malloc(n ? n : 1); }
void* operator new[](size_t n) { return malloc(n ? n : 1); }
void* operator new(size_t n, const std::nothrow_t&) noexcept { return malloc(n ? n : 1); }
void* operator new[](size_t n, const std::nothrow_t&) noexcept { return malloc(n ? n : 1); }
void operator delete(void* p) noexcept { free(p); }
void operator delete[](void* p) noexcept { free(p); }
void operator delete(void* p, size_t) noexcept { free(p); }
void operator delete[](void* p, size_t) noexcept { free(p); }
void operator delete(void* p, const std::nothrow_t&) noexcept { free(p); }
void operator delete[](void* p, const std::nothrow_t&) noexcept { free(p); }
