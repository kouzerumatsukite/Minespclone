// Captures every TFT menu page (every state x every cursor position) from the REAL firmware headers,
// run on the host against tests/ui/mock, and writes each frame as a binary PPM (P6).
// Build/run via:  sh tools/ui_capture.sh [--oled] [outdir] [scale]
// --oled (UI_CAPTURE_OLED + MINESPCLONE_OLED_MENU_PREVIEW=1) captures the 128x64 SSD1306 menu instead, with the
// description marquee at its start and end positions, drawn in the two-colour OLED palette (yellow band, blue body).
// This shows what the menu code draws into a 128x128 framebuffer; it is NOT a photo of the real panel
// (colour order, byte swap and panel offsets on hardware are not modelled).
#ifndef UI_CAPTURE_OLED
#define UI_CAPTURE_OLED 0
#endif
#define ESP8266 1
#define MINESPCLONE_VERSION "VTEST"
#define ARDUINO_ARCH_ESP8266 1
#include "../tests/ui/mock/Arduino.h"
#include "../firmware/minespclone/src/minespclone_app.h"
#include <string>
#include <sys/stat.h>

struct StateInfo { AppState s; const char* name; };
static const StateInfo kStates[] = {
  {STATE_MENU_MAIN, "MAIN"}, {STATE_MENU_PLAY, "PLAY"}, {STATE_MENU_NEW_WORLD, "NEW_WORLD"},
  {STATE_MENU_ENGINE, "ENGINE"}, {STATE_MENU_RENDER, "RENDER"}, {STATE_MENU_DISPLAY, "DISPLAY"}, {STATE_MENU_WIFI, "WIFI"}, {STATE_MENU_WIFI_MODE, "WIFI_MODE"},
  {STATE_MENU_LOG_SETTINGS, "LOG_SETTINGS"}, {STATE_MENU_LOG_FILES, "LOG_FILES"},
  {STATE_MENU_LOG_WIPE_CONFIRM, "LOG_WIPE_CONFIRM"}, {STATE_MENU_LOG_CATEGORIES, "LOG_CATEGORIES"},
  {STATE_MENU_LOG_STORAGE, "LOG_STORAGE"}, {STATE_MENU_LOG_TRIM_CONFIRM, "LOG_TRIM_CONFIRM"},
  {STATE_MENU_OTHERS, "OTHERS"}, {STATE_MENU_EXPERIMENTAL, "EXPERIMENTAL"}, {STATE_MENU_ERASE_CONFIRM, "ERASE_CONFIRM"},   // V63ct-cu
  {STATE_MENU_CHUNK_LOADING, "CHUNK_LOADING"},   // V64i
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

#if UI_CAPTURE_OLED
static void writeOledPpm(const std::string& path, int scale) {
  FILE* f = fopen(path.c_str(), "wb"); if (!f) return;
  fprintf(f, "P6\n%d %d\n255\n", OLED_MENU_W * scale, OLED_MENU_H * scale);
  for (int y = 0; y < OLED_MENU_H * scale; ++y) for (int x = 0; x < OLED_MENU_W * scale; ++x) {
    const int sx = x / scale, sy = y / scale;
    const bool on = oled_menu_canvas.pixel(sx, sy);
    const unsigned char band[3] = {255, 218, 72}, body[3] = {38, 145, 210}, off[3] = {0, 0, 0};
    fwrite(on ? (sy < 16 ? band : body) : off, 1, 3, f);
  }
  fclose(f);
}
#endif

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
    g_menu.show_log = false; g_menu.show_file_log = false; g_wifi_session.ui_page = 0; g_menu.history_scroll = 0;
    g_mock_millis = 5000; g_mock_free_heap = 20000;
    app_state = st.s; menu_cursor = 0;
    if (st.s == STATE_MENU_LOG_FILES) menuLogRefreshFiles();
    const int n = menuItemCountForState();
    for (int c = 0; c < (n > 0 ? n : 1); ++c) {
      menu_cursor = (int8_t)c; menu_dirty = true; g_menu.status_dirty = true; g_menu.console_dirty = true;
      memset(lcd.fb, 0, sizeof lcd.fb);
#if UI_CAPTURE_OLED
      if (st.s == STATE_MENU_WIFI) continue;   // the Wi-Fi manager pages are TFT-only
      g_mock_millis += 100000;                 // fresh time base so the marquee restarts per frame
      renderOledMenuScreen();
      char name[160]; snprintf(name, sizeof name, "%s/%s_c%d.ppm", dir.c_str(), st.name, c);
      writeOledPpm(name, scale); ++total;
      if (oled_menu_marquee.maxT > 0) {        // also capture the scrolled-to-end position
        oled_menu_marquee.t = oled_menu_marquee.maxT; menu_dirty = true; renderOledMenuScreen();
        snprintf(name, sizeof name, "%s/%s-end_c%d.ppm", dir.c_str(), st.name, c);
        writeOledPpm(name, scale); ++total;
      }
#else
      renderMenuScreenTft();
      char name[160]; snprintf(name, sizeof name, "%s/%s_c%d.ppm", dir.c_str(), st.name, c);
      writePpm(name, scale); ++total;
#endif
    }
  }
#if UI_CAPTURE_OLED
  // Real dispatch for the OLED Wi-Fi pages and live log (renderOledMenuScreen -> renderOledSpecialScreen).
  app_state = STATE_MENU_WIFI; g_menu.show_log = false;
  strcpy(g_wifi_session.candidate_ssid, "HomeNet-5G"); strcpy(g_wifi_session.password_input, "Kopi2024");
  g_wifi_ui.scan_state = 2; g_wifi_ui.scan_count = 3; g_wifi_ui.scan_cursor = 1;
  if (!g_wifi_ui.scan_ssids) g_wifi_ui.scan_ssids = (char (*)[32])malloc(12U * 32U);   // V63dt: allocated on scan results
  strcpy(g_wifi_ui.scan_ssids[0], "HomeNet-5G"); strcpy(g_wifi_ui.scan_ssids[1], "ESP_AP"); strcpy(g_wifi_ui.scan_ssids[2], "Warung Kopi");
  g_wifi_ui.scan_rssi[0] = -48; g_wifi_ui.scan_rssi[1] = -80; g_wifi_ui.scan_rssi[2] = -60; g_wifi_ui.scan_locked[0] = true; g_wifi_ui.scan_locked[2] = true;
  for (int pg = 1; pg <= 3; ++pg) {
    g_wifi_session.ui_page = (uint8_t)pg; g_wifi_session.manager_connect_state = 2; menu_dirty = true;
    renderOledMenuScreen();
    char name[160]; snprintf(name, sizeof name, "%s/WIFI_PAGE%d.ppm", dir.c_str(), pg);
    writeOledPpm(name, scale); ++total;
  }
  g_wifi_session.ui_page = 0; app_state = STATE_MENU_LOG_SETTINGS; g_menu.show_log = true;
  g_menu.console.print("[BOOT] Minespclone\n[POOL] 57 slots free=9120\n\x1b[31m[FAIL] save retry\x1b[0m\n[FPS] 12 max 88ms\n");
  menu_dirty = true; renderOledMenuScreen();
  { char name[160]; snprintf(name, sizeof name, "%s/LIVE_LOG.ppm", dir.c_str()); writeOledPpm(name, scale); ++total; }
  g_menu.show_log = false;
#endif
  fprintf(stderr, "[CAPTURE] wrote %d frames to %s/ (scale %d)\n", total, dir.c_str(), scale);
  return 0;
}
