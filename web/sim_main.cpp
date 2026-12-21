// V63gn: web/simulator.html — the whole firmware UI in the browser, the same code as the desktop D2 window
// (desktop/device_host.h). Built with Emscripten by build-sim.sh / build-sim.bat into web/sim.js + web/sim.wasm.
// The page mounts IndexedDB at /data first, so worlds, logs and settings survive a reload.
#if defined(__EMSCRIPTEN__)
#include <emscripten.h>
#else
#define EMSCRIPTEN_KEEPALIVE                           // host compile check (tests/ui/run.sh)
#endif
#include "../desktop/device_host.h"
#include <vector>

static std::vector<uint32_t> sim_pixels;
static std::string sim_log;                            // serial output since the page last read it

static void simLog(const char* text, size_t n) {
  sim_log.append(text, n);
  if (sim_log.size() > 65536) sim_log.erase(0, sim_log.size() - 32768);   // the page reads every frame anyway
}

extern "C" {
// ram_profile: 0 ESP8266 WiFi (31K), 1 ESP8266 NoWiFi (55K), 2 ESP32 (320K, up to 1024 slots; window depends on memory).
EMSCRIPTEN_KEEPALIVE void sim_set_ram_profile(int profile) {
  devhost::setRamProfile((devhost::RamProfile)(profile < 0 || profile > 2 ? 0 : profile));
}
// screen: 0 TFT, 1 OLED, 2 OLED + TFT. now_ms: performance.now().
EMSCRIPTEN_KEEPALIVE void sim_boot(int screen, double now_ms) {
  devhost::log_sink = simLog;
  devhost::boot((devhost::Screen)(screen < 0 || screen > 2 ? 0 : screen), "/data", (uint32_t)now_ms);
  sim_pixels.assign((size_t)devhost::OUT_W * (size_t)devhost::outHeight(), 0xFF000000u);
}
EMSCRIPTEN_KEEPALIVE void sim_step(double now_ms) { devhost::step((uint32_t)now_ms); }
EMSCRIPTEN_KEEPALIVE int sim_need_restart() { return devhost::needRestart() ? 1 : 0; }
// The screens as RGBA bytes (canvas ImageData order), sim_width() x sim_height().
EMSCRIPTEN_KEEPALIVE const uint8_t* sim_frame() {
  devhost::render(sim_pixels.data());
  for (uint32_t& p : sim_pixels) p = (p & 0xFF00FF00u) | ((p >> 16) & 0xFFu) | ((p & 0xFFu) << 16);   // ARGB -> ABGR
  return reinterpret_cast<const uint8_t*>(sim_pixels.data());
}
EMSCRIPTEN_KEEPALIVE int sim_width() { return devhost::OUT_W; }
EMSCRIPTEN_KEEPALIVE int sim_height() { return devhost::outHeight(); }
EMSCRIPTEN_KEEPALIVE void sim_keys(int mask) { devhost::setKeys((uint16_t)mask); }
EMSCRIPTEN_KEEPALIVE void sim_look(int dx, int dy) { devhost::look(dx, dy); }
EMSCRIPTEN_KEEPALIVE void sim_mine() { devhost::mine(); }
EMSCRIPTEN_KEEPALIVE void sim_place() { devhost::place(); }
EMSCRIPTEN_KEEPALIVE void sim_pick() { devhost::pick(); }
EMSCRIPTEN_KEEPALIVE void sim_menu() { devhost::menu(); }
EMSCRIPTEN_KEEPALIVE void sim_block(int n) { devhost::block(n); }
EMSCRIPTEN_KEEPALIVE void sim_serial(const char* text) { devhost::serialType(text); }
// Serial log since the last call (NUL-terminated, valid until the next call).
EMSCRIPTEN_KEEPALIVE const char* sim_take_log() {
  static std::string out;
  out.swap(sim_log); sim_log.clear();
  return out.c_str();
}
}
