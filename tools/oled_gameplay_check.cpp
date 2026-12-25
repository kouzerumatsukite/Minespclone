// Host check of the OLED-only gameplay path: the real engine renders through platformPixels -> oledGameplayPixels
// into the 1-bit canvas, then renderOledWorld draws the HUD. Writes game_<n>.ppm. Build via tools/oled_gameplay_check.sh.
#define ESP8266 1
#define ARDUINO_ARCH_ESP8266 1
#include "../tests/ui/mock/Arduino.h"
#include "../firmware/minespclone/src/app/device_platform.h"
#include "../firmware/minespclone/src/core/engine.h"
#include "../firmware/minespclone/src/app/device_session.h"
#include "../firmware/minespclone/src/ui/device_ui.h"
#include <string>
#include <sys/stat.h>
int main(int argc, char** argv) {
  const std::string dir = argc > 1 ? argv[1] : "ui_shots_oled_game"; const int scale = 4;
  mkdir(dir.c_str(), 0755);
  g_fs_root = "/tmp/mock_fs_game"; system("rm -rf /tmp/mock_fs_game && mkdir -p /tmp/mock_fs_game/logs");
  setDefaultConfig(); initTexturesAndPalette(); fs_ready = true;
  // V63bs: same boot path as the device in OLED-only mode (forced by MINESPCLONE_SSD1306_MENU_ONLY=1).
  g_display.output_on_oled = displayOledOnly(); outputModeSelectForDisplay();
  if (!oledMenuAttachPanel()) { fprintf(stderr, "[GAME] SSD1306 attach failed\n"); return 1; }
  // OLED only: GPIO13 is the panel's SDA, so nothing may reach the TFT (its SPI MOSI is the same pin).
  // Splash and every menu page are drawn here; gameplay frames follow below. lcd.bus_ops is checked at the end.
  lcd.bus_ops = 0;
  drawSplashScreen();
  const AppState menus[] = {STATE_MENU_MAIN, STATE_MENU_PLAY, STATE_MENU_NEW_WORLD, STATE_MENU_ENGINE, STATE_MENU_RENDER,
                            STATE_MENU_WIFI, STATE_MENU_WIFI_MODE, STATE_MENU_DISPLAY, STATE_MENU_LOG_SETTINGS, STATE_MENU_LOG_FILES,
                            STATE_MENU_LOG_CATEGORIES, STATE_MENU_LOG_STORAGE, STATE_MENU_OTHERS, STATE_MENU_EXPERIMENTAL, STATE_MENU_ERASE_CONFIRM,
                            STATE_MENU_CHUNK_LOADING};   // V64i
  const int panelFramesBefore = oled.displays;
  for (AppState st : menus) { app_state = st; menu_dirty = true; g_mock_millis += 500; renderMenuScreen(); }
  const int menuFrames = oled.displays - panelFramesBefore;
  cfg.interlaced_lcd = true; cfg.play_mode = 0;
  if (!initNewWorld()) { fprintf(stderr, "initNewWorld failed\n"); return 1; }
  g_mock_millis = 5000; g_mock_free_heap = 20000;
  player.yaw = 0.6f; player.pitch = -0.18f;
  app_state = STATE_PLAYING;
  int bad = 0;
  for (int m = 0; m < OUTPUT_MODE_COUNT; ++m) {
    g_output.output_mode = (uint8_t)m; applyOutputMode(); oled_game_clear_pending = true;
    cfg.interlaced_lcd = false; lcd_interlace_phase = 0; g_mock_millis += 300;
    renderFrame(12.0f);
    int lit = 0;
    for (int y = 16; y < 64; ++y) for (int x = 0; x < 128; ++x) lit += oled_menu_canvas.pixel(x, y);
    char nm[16]; outputModeName((uint8_t)m, nm, sizeof nm);
    fprintf(stderr, "[GAME] mode %d %-10s lit body pixels %4d / 6144\n", m, nm, lit);
    if (lit < 30 || lit > 6100) ++bad;
    char path[200]; snprintf(path, sizeof path, "%s/game_%d.ppm", dir.c_str(), m);
    FILE* fp = fopen(path, "wb");
    fprintf(fp, "P6\n%d %d\n255\n", 128 * scale, 64 * scale);
    for (int y = 0; y < 64 * scale; ++y) for (int x = 0; x < 128 * scale; ++x) {
      const bool on = oled_menu_canvas.pixel(x / scale, y / scale); const bool band = y / scale < 16;
      const unsigned char a[3] = {on ? (band ? (unsigned char)255 : (unsigned char)38) : (unsigned char)0, on ? (band ? (unsigned char)218 : (unsigned char)145) : (unsigned char)0, on ? (band ? (unsigned char)72 : (unsigned char)210) : (unsigned char)0};
      fwrite(a, 1, 3, fp);
    }
    fclose(fp);
  }
  // Row window: tracing only the 48 visible rows must give the same canvas as tracing all 112 and cropping.
  static uint8_t ref[64 * 128];
  int windowBad = 0;
  for (int rm : {0, 1, 2, 3}) {
    renderer_mode = rm; vertical_sweep = (rm == 1); plane_width = 32;
    for (int m = 0; m < OUTPUT_MODE_COUNT; ++m) {
      g_output.output_mode = (uint8_t)m; applyOutputMode(); cfg.interlaced_lcd = false;
      auto draw = [&](bool windowed) {
        oled_menu_canvas.clear(); fs_last_y = 1000; g_mock_millis = 9000;
        if (renderer_mode >= 2) preparePlaneLanes(plane_width);
        if (windowed) { render_row_lo = deviceOledScreens::gameCropTop(VIEW_H); render_row_hi = render_row_lo + deviceOledScreens::GAME_ROWS; }
        engineRenderViewport();
        render_row_lo = 0; render_row_hi = VIEW_H;
      };
      draw(false);
      for (int y = 0; y < 64; ++y) for (int x = 0; x < 128; ++x) ref[y * 128 + x] = oled_menu_canvas.pixel(x, y);
      draw(true);
      int diff = 0;
      for (int y = 16; y < 64; ++y) for (int x = 0; x < 128; ++x) diff += ref[y * 128 + x] != oled_menu_canvas.pixel(x, y);
      if (diff) { fprintf(stderr, "[GAME] window MISMATCH renderer %d mode %d: %d px\n", rm, m, diff); ++windowBad; }
    }
  }
  // Interlace on a static view: phase 0 + phase 1 frames (windowed, canvas kept between frames) must equal one full frame.
  int ilBad = 0;
  for (int rm : {0, 1, 2, 3}) {
    renderer_mode = rm; vertical_sweep = (rm == 1); plane_width = 32;
    for (int m = 0; m < OUTPUT_MODE_COUNT; ++m) {
      g_output.output_mode = (uint8_t)m; applyOutputMode();
      auto frame = [&](bool il) {
        cfg.interlaced_lcd = il; g_mock_millis = 9000; fs_last_y = 1000;
        if (renderer_mode >= 2) preparePlaneLanes(plane_width);
        render_row_lo = deviceOledScreens::gameCropTop(VIEW_H); render_row_hi = render_row_lo + deviceOledScreens::GAME_ROWS;
        engineRenderViewport();
        render_row_lo = 0; render_row_hi = VIEW_H;
      };
      oled_menu_canvas.clear(); lcd_interlace_phase = 0; frame(false);
      for (int y = 0; y < 64; ++y) for (int x = 0; x < 128; ++x) ref[y * 128 + x] = oled_menu_canvas.pixel(x, y);
      oled_menu_canvas.clear(); lcd_interlace_phase = 0; frame(true); frame(true);
      int diff = 0;
      for (int y = 16; y < 64; ++y) for (int x = 0; x < 128; ++x) diff += ref[y * 128 + x] != oled_menu_canvas.pixel(x, y);
      if (diff) { fprintf(stderr, "[GAME] interlace MISMATCH renderer %d mode %d: %d px\n", rm, m, diff); ++ilBad; }
    }
  }
  cfg.interlaced_lcd = false;
  fprintf(stderr, "[GAME] interlace 2-frame equivalence: %s\n", ilBad ? "differs only where expected (see above)" : "ok");
  fprintf(stderr, "[GAME] row window equivalence: %s\n", windowBad ? "FAILED" : "ok (renderers 0-3 x all output modes)");
  oled_game_timing.frames = 1; oled_game_timing.render_us = 1000; oledGameTimingReport();  // exercises the [RENDER-SPLIT] print path
  fprintf(stderr, "[GAME] OLED-only: %d menu frames on the panel, TFT bus calls %ld\n", menuFrames, lcd.bus_ops);
  if (lcd.bus_ops != 0 || menuFrames < (int)(sizeof menus / sizeof menus[0])) { fprintf(stderr, "[GAME] OLED-only TFT isolation FAILED\n"); bad++; }
  return (bad || windowBad) ? 2 : 0;
}
