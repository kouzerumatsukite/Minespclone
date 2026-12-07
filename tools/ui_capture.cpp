// Captures every TFT menu page (every state x every cursor position) from the REAL firmware headers,
// run on the host against tests/ui/mock, and writes each frame as a binary PPM (P6).
// Build/run via:  sh tools/ui_capture.sh [outdir] [scale]
// This shows what the menu code draws into a 128x128 framebuffer; it is NOT a photo of the real panel
// (colour order, byte swap and panel offsets on hardware are not modelled).
#define ESP8266 1
#define ARDUINO_ARCH_ESP8266 1
#include "../tests/ui/mock/Arduino.h"
#include "../firmware/minespclone/device_platform.h"
#include "../firmware/minespclone/engine.h"
#include "../firmware/minespclone/device_session.h"
#include "../firmware/minespclone/device_ui.h"
#include "../firmware/minespclone/device_app.h"
#include "../firmware/minespclone/device_scheduler_diagnostics.h"
#include <string>
#include <sys/stat.h>

struct StateInfo { AppState s; const char* name; };
static const StateInfo kStates[] = {
  {STATE_MENU_MAIN, "MAIN"}, {STATE_MENU_PLAY, "PLAY"}, {STATE_MENU_NEW_WORLD, "NEW_WORLD"},
  {STATE_MENU_ENGINE, "ENGINE"}, {STATE_MENU_RENDER, "RENDER"}, {STATE_MENU_WIFI, "WIFI"},
  {STATE_MENU_LOG_SETTINGS, "LOG_SETTINGS"}, {STATE_MENU_LOG_FILES, "LOG_FILES"},
  {STATE_MENU_LOG_WIPE_CONFIRM, "LOG_WIPE_CONFIRM"},
};

static void writePpm(const std::string& path, int scale) {
  FILE* f = fopen(path.c_str(), "wb"); if (!f) return;
  const int W = lcd.width(), H = lcd.height();
  fprintf(f, "P6\n%d %d\n255\n", W * scale, H * scale);
  for (int y = 0; y < H * scale; ++y) for (int x = 0; x < W * scale; ++x) {
    const uint16_t c = lcd.fb[(y / scale) * W + (x / scale)];
    const unsigned char p[3] = { (unsigned char)(((c >> 11) & 31) * 255 / 31), (unsigned char)(((c >> 5) & 63) * 255 / 63), (unsigned char)((c & 31) * 255 / 31) };
    fwrite(p, 1, 3, f);
  }
  fclose(f);
}

int main(int argc, char** argv) {
  const std::string dir = argc > 1 ? argv[1] : "ui_shots";
  const int scale = argc > 2 ? atoi(argv[2]) : 4;
  mkdir(dir.c_str(), 0755);
  const std::string root = "/tmp/mock_fs_capture"; g_fs_root = root;
  system(("rm -rf " + root + " && mkdir -p " + root + "/logs").c_str());
  setDefaultConfig(); const EngineConfig cfg0 = cfg; const uint8_t mode0 = renderer_mode, plane0 = plane_width; worldSeed = 0x1234ABCD;
  int total = 0;
  for (auto& st : kStates) {
    cfg = cfg0; renderer_mode = mode0; plane_width = plane0;
    menu_show_log = false; menu_show_file_log = false; wifi_ui_page = 0; menu_history_scroll = 0;
    g_mock_millis = 5000; g_mock_free_heap = 20000;
    app_state = st.s; menu_cursor = 0;
    if (st.s == STATE_MENU_LOG_FILES) menuLogRefreshFiles();
    const int n = menuItemCountForState();
    for (int c = 0; c < (n > 0 ? n : 1); ++c) {
      menu_cursor = (int8_t)c; menu_dirty = true; menu_status_dirty = true; menu_console_dirty = true;
      memset(lcd.fb, 0, sizeof lcd.fb);
      renderMenuScreenTft();
      char name[160]; snprintf(name, sizeof name, "%s/%s_c%d.ppm", dir.c_str(), st.name, c);
      writePpm(name, scale); ++total;
    }
  }
  fprintf(stderr, "[CAPTURE] wrote %d frames to %s/ (%dx%d each)\n", total, dir.c_str(), 128 * scale, 128 * scale);
  return 0;
}
