// Host preview of the 128x64 OLED Wi-Fi / keyboard / log / gameplay screens (real engine frame, dithered).
// sh tools/oled_screens_preview.sh [outdir] [scale]
#include "../desktop/native_platform.h"
#include "../firmware/minespclone/src/core/engine.h"
#include "../firmware/minespclone/src/oled/device_oled_screens.h"
#include <string>
#include <sys/stat.h>
using namespace deviceOledScreens;
static std::string gDir; static int gScale = 4;
static void save(OledMenuCanvas& c, const char* name) {
  const std::string p = gDir + "/" + name + ".ppm";
  FILE* f = fopen(p.c_str(), "wb"); if (!f) return;
  fprintf(f, "P6\n%d %d\n255\n", OLED_MENU_W * gScale, OLED_MENU_H * gScale);
  for (int y = 0; y < OLED_MENU_H * gScale; ++y) for (int x = 0; x < OLED_MENU_W * gScale; ++x) {
    const int sx = x / gScale, sy = y / gScale;
    const bool on = c.pixel(sx, sy);
    const bool band = sy < 16;
        const unsigned char a[3] = {on ? (band ? (unsigned char)255 : (unsigned char)38) : (unsigned char)0, on ? (band ? (unsigned char)218 : (unsigned char)145) : (unsigned char)0, on ? (band ? (unsigned char)72 : (unsigned char)210) : (unsigned char)0};
    fwrite(a, 1, 3, f);
  }
  fclose(f);
}
static const char* kLog[] = {
  "[BOOT] Minespclone V63ag", "[FS] LittleFS mounted", "[WIFI] AP 192.168.4.1", "[POOL] 57 slots free=9120",
  "[chunk] saved 3,0,2 (deferred)", "[STALL] shift 112ms", "[FPS] 11 max 96ms", "[HEAP] low 8216 B",
  "[chunk] loaded 4,0,2", "[chunk] saved 4,0,2 verify=ok", "[WS] client connected", "[FAIL] save 5,0,2 retry",
  "[POOL] 57 slots free=9344", "[FPS] 12 max 88ms"};
int preview_main(int argc, char** argv) {
  gDir = argc > 1 ? argv[1] : "ui_shots_oled_screens"; gScale = argc > 2 ? atoi(argv[2]) : 4;
  mkdir(gDir.c_str(), 0755);
  OledMenuCanvas c; static uint8_t fb[OLED_MENU_FB_SIZE]; c.bind(fb);
  static char ssids[12][32] = {"HomeNet-5G", "MTsN2-Staff", "Kouzy's Phone", "ESP_AP", "Warung Kopi", "Guest", "Router-7731"};
  static int8_t rssi[12] = {-48, -61, -70, -82, -55, -90, -66};
  static bool locked[12] = {1, 1, 1, 0, 1, 0, 1};
  ScanView sv{2, 7, 2, ssids, rssi, locked, 0};
  renderScan(c, sv); save(c, "1_scan_list");
  sv.cursor = 8; renderScan(c, sv); save(c, "2_scan_list_end");
  ScanView sc{1, 0, 0, ssids, rssi, locked, 5}; renderScan(c, sc); save(c, "3_scanning");
  KeyboardView kv{false, false, false, false, 0, 4, "HomeNet-5G", "Kopi2024xy"};
  renderKeyboard(c, kv); save(c, "4_keyboard_abc");
  kv.upper = true; kv.row = 2; kv.col = 3; kv.visible = true; renderKeyboard(c, kv); save(c, "5_keyboard_shift_visible");
  kv.upper = false; kv.visible = false; kv.numbers = true; kv.row = 2; kv.col = 8; renderKeyboard(c, kv); save(c, "6_keyboard_123");
  kv.numbers = false; kv.row = 3; kv.col = 3; renderKeyboard(c, kv); save(c, "7_keyboard_join");
  kv.row = 4; kv.col = 0; kv.upper = true; renderKeyboard(c, kv); save(c, "7b_keyboard_show_selected"); kv.upper = false;
  { KeyboardView k2{false, false, false, true, 0, 0, "HomeNet-5G", "Kopi"}; k2.upper = true; k2.row = 2; k2.col = 0; renderKeyboard(c, k2); save(c, "4b_shift_once");
    k2.lock = true; renderKeyboard(c, k2); save(c, "4c_caps_lock");
    k2.upper = false; k2.lock = false; k2.numbers = true; k2.col = 0; renderKeyboard(c, k2); save(c, "4d_123_shift_icon");
    k2.numbers = false; k2.symbols = true; renderKeyboard(c, k2); save(c, "4e_sym_one_shot");
    k2.lock = true; renderKeyboard(c, k2); save(c, "4f_sym_locked"); }
  renderConnect(c, 1, "HomeNet-5G"); save(c, "8_connecting");
  static char lines[5][28]; static bool alerts[5];
  const unsigned total = 14;
  for (unsigned scroll : {0u, 4u}) {
    const unsigned first = total - 5 - scroll;
    for (unsigned r = 0; r < 5; ++r) { snprintf(lines[r], 28, "%s", kLog[first + r]); alerts[r] = strstr(lines[r], "[FAIL]") || strstr(lines[r], "[HEAP]"); }
    LogWindow lw{scroll ? "LOG #000003" : "LIVE LOG", scroll, total - 5, 5, lines, alerts};
    renderLogWindow(c, lw); save(c, scroll ? "10_log_file_scrolled" : "9_log_live");
  }
  // Real engine frame.
  setDefaultConfig(); initTexturesAndPalette(); fs_ready = true;
  cfg.interlaced_lcd = false;   // V63bi: one interlaced frame leaves every second column/row black in a still preview
  if (!initNewWorld()) { fprintf(stderr, "initNewWorld failed\n"); return 1; }
  player.yaw = 0.6f; player.pitch = -0.18f;
  memset(native_framebuffer, 0, sizeof(native_framebuffer));
  engineRenderViewport();
  { FILE* f = fopen((gDir + "/ref_tft_frame.ppm").c_str(), "wb"); fprintf(f, "P6\n128 %d\n255\n", VIEW_H); for (int i = 0; i < 128 * VIEW_H; ++i) { uint16_t q = native_framebuffer[i]; unsigned char a[3] = {(unsigned char)(((q >> 11) & 31) * 255 / 31), (unsigned char)(((q >> 5) & 63) * 255 / 63), (unsigned char)((q & 31) * 255 / 31)}; fwrite(a, 1, 3, f); } fclose(f); }
  HudView hv{12, "STA 192.168.1.23", 18, 40, 3, "Stone", 9, false};
  renderGameplay(c, native_framebuffer, 128, VIEW_H, hv); save(c, "11_gameplay");
  hv.net = "AP 192.168.4.1"; hv.slotsUsed = 39; hv.lowHeap = true; hv.fps = 7; hv.heapKb = 8; renderGameplay(c, native_framebuffer, 128, VIEW_H, hv); save(c, "12_gameplay_low_heap");
  hv.lowHeap = false; hv.fps = 15; hv.heapKb = 14; hv.slotsUsed = 30; hv.alert = "FLASH FULL";
  renderGameplay(c, native_framebuffer, 128, VIEW_H, hv); save(c, "13_gameplay_flash_full");
  // TFT output modes: the real renderer with each style, colour PPM per mode.
  cfg.interlaced_lcd = false;
  for (int m = 0; m < OUTPUT_MODE_COUNT; ++m) {
    g_output.output_mode = (uint8_t)m; applyOutputMode();
    memset(native_framebuffer, 0, sizeof(native_framebuffer));
    engineRenderViewport();
    char path[200]; snprintf(path, sizeof path, "%s/tft_mode_%d.ppm", gDir.c_str(), m);
    FILE* f = fopen(path, "wb"); fprintf(f, "P6\n128 %d\n255\n", VIEW_H);
    for (int i = 0; i < 128 * VIEW_H; ++i) { uint16_t q = native_framebuffer[i]; unsigned char a[3] = {(unsigned char)(((q >> 11) & 31) * 255 / 31), (unsigned char)(((q >> 5) & 63) * 255 / 63), (unsigned char)((q & 31) * 255 / 31)}; fwrite(a, 1, 3, f); }
    fclose(f);
  }
  g_output.output_mode = 0; applyOutputMode();
  fprintf(stderr, "[OLED-SCREENS] wrote 13 frames to %s/\n", gDir.c_str());
  return 0;
}

int main() { OledMenuCanvas c; static uint8_t fb[OLED_MENU_FB_SIZE]; c.bind(fb); gDir="/tmp"; gScale=4;
  deviceOledScreens::SplashView v{"V63bq", 31, "OLED"}; deviceOledScreens::renderSplash(c, v); save(c, "splash2_oled"); }
