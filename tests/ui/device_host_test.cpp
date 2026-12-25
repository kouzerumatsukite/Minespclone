// V63gn: desktop/device_host.h, the firmware-on-a-PC layer under the SDL window (desktop/device_sdl.cpp) and the
// browser simulator (web/sim_main.cpp). One display per run (each run is a fresh "board"):
//   g++ -std=gnu++17 -w -O1 -Itests/ui/mock -I. tests/ui/device_host_test.cpp -o /tmp/devhost
//   /tmp/devhost 0 /tmp/devhost_tft   (1 = OLED, 2 = OLED + TFT)
// Checks: the boot picks the display (the firmware's own detection against a simulated SSD1306), the menu is drawn,
// keys move it, a world starts and the view follows the look input, settings reach eeprom.bin, a Reset asks for a
// restart, and on the OLED the grey (2-bit) planes mix by each plane's contrast.
#include "../../desktop/device_host.h"
#include <set>

static int fails = 0;
#define CHECK(c) do { if (!(c)) { ++fails; printf("FAIL line %d: %s\n", __LINE__, #c); } } while (0)

static uint32_t now_ms = 5000;
static void run(int ms) { for (int t = 0; t < ms; t += 20) { now_ms += 20; devhost::step(now_ms); } }
static void press(uint16_t k) { devhost::setKeys(k); run(120); devhost::setKeys(0); run(300); }
static std::vector<uint32_t> frame() { std::vector<uint32_t> p((size_t)128 * devhost::outHeight()); devhost::render(p.data()); return p; }
static int lit(const std::vector<uint32_t>& p, int y0, int y1) { int n = 0; for (int i = y0 * 128; i < y1 * 128; ++i) n += (p[i] & 0xFFFFFFu) != 0; return n; }
static std::string logText;
static void sink(const char* t, size_t n) { logText.append(t, n); }

int main(int argc, char** argv) {
  const int mode = argc > 1 ? atoi(argv[1]) : 0;
  const std::string dir = argc > 2 ? argv[2] : "/tmp/devhost";
  mockRemoveTree(dir);
  devhost::log_sink = sink;
  devhost::boot((devhost::Screen)mode, dir.c_str(), now_ms);
  run(3000);

  // 1. The firmware's own detection chose the display we wired.
  const char* want = mode == 0 ? "[DISPLAY] TFT:" : mode == 1 ? "[DISPLAY] OLED:" : "[DISPLAY] OLED+TFT:";
  CHECK(logText.find(want) != std::string::npos);
  CHECK(devhost::outHeight() == (mode == 0 ? 128 : mode == 1 ? 64 : 200));
  CHECK(app_state == STATE_MENU_MAIN && !devhost::needRestart());
  CHECK(activeMaxColsXZ() == MAX_COLS_XZ);

  // 2. The main menu is on the screen that shows menus; Down moves its cursor.
  { const auto p = frame(); CHECK(lit(p, 0, mode == 0 ? 128 : 64) > 400); }
  const int8_t c0 = menu_cursor; press(512); CHECK(menu_cursor == c0 + 1); press(256); CHECK(menu_cursor == c0);

  // 3. A setting reaches eeprom.bin (Wi-Fi > Portal + DNS, toggled twice).
  { app_state = STATE_MENU_WIFI; menu_cursor = (int8_t)menuRowOfItem(MENU_ITEM_WIFI_PORTAL); menu_dirty = true; run(60);
    const bool before = g_net.portal_enabled; press(16); CHECK(g_net.portal_enabled != before);
    FILE* f = fopen((dir + "/eeprom.bin").c_str(), "rb"); uint8_t b[sizeof(DeviceConfigV1) + 29] = {};
    CHECK(f && fread(b, 1, sizeof b, f) == sizeof b); if (f) fclose(f);
    CHECK((b[sizeof(DeviceConfigV1) + 18] & 0xF0) == 0xC0 && (b[sizeof(DeviceConfigV1) + 18] & 1) == (g_net.portal_enabled ? 1 : 0));
    press(16); }

  // 3b. V63gr: Experimental > Demo mode cycles Auto -> Always -> Off -> Auto with Select, saved at EEPROM +20.
  { app_state = STATE_MENU_EXPERIMENTAL; menu_cursor = (int8_t)menuRowOfItem(MENU_ITEM_EXP_DEMO_MODE); menu_dirty = true; run(60);
    CHECK(demo_mode == DEMO_AUTO);
    press(16); CHECK(demo_mode == DEMO_ALWAYS);
    FILE* f = fopen((dir + "/eeprom.bin").c_str(), "rb"); uint8_t b[sizeof(DeviceConfigV1) + 21] = {};
    CHECK(f && fread(b, 1, sizeof b, f) == sizeof b); if (f) fclose(f);
    CHECK(b[sizeof(DeviceConfigV1) + 20] == 0xE1);
    press(16); CHECK(demo_mode == DEMO_OFF); press(16); CHECK(demo_mode == DEMO_AUTO); }

  // 4. On the OLED: grey gameplay on (Experimental > OLED Special Mode > Grey Gameplay).
  if (mode == 1) { app_state = STATE_MENU_OLED_SPECIAL; menu_cursor = (int8_t)menuRowOfItem(MENU_ITEM_OLED2_GAMEPLAY); menu_dirty = true; run(60); press(8); }

  // 5. A new world (LCD Only) starts, and looking around changes the picture.
  cfg.play_mode = 0;
  app_state = STATE_MENU_NEW_WORLD; menu_cursor = (int8_t)menuRowOfItem(MENU_ITEM_NEW_WORLD_START); menu_dirty = true; run(60);
  press(16); run(6000);
  CHECK(app_state == STATE_PLAYING);
  const int gy0 = mode == 1 ? 16 : mode == 2 ? 72 : 0, gy1 = mode == 1 ? 64 : mode == 2 ? 200 : 100;
  const auto before = frame();
  devhost::look(600, 0); run(400);
  { const auto after = frame(); int diff = 0; for (int i = gy0 * 128; i < gy1 * 128; ++i) diff += before[i] != after[i]; CHECK(diff > 500); }

  // 5b. V63gr: the demo camera. Auto: on after 12 s idle, and the desktop keys / mouse end it (before V63gr they
  //     did not, so the desktop and browser simulators stayed in the demo). Always: input does not end it. Off: never.
  CHECK(!player.auto_demo);
  run(13000); CHECK(player.auto_demo);
  press(1); CHECK(!player.auto_demo);                  // W
  run(13000); CHECK(player.auto_demo);
  devhost::look(10, 0); run(40); CHECK(!player.auto_demo);
  demo_mode = DEMO_ALWAYS; run(100); CHECK(player.auto_demo);
  press(1); CHECK(player.auto_demo);
  demo_mode = DEMO_OFF; run(13000); CHECK(!player.auto_demo);
  demo_mode = DEMO_AUTO; devhost::look(1, 0); run(40);

  // 6. Grey OLED: several brightness levels; dropping plane 1's contrast to 0 changes the picture, and only where
  //    plane 1 has a pixel.
  if (mode == 1) {
    CHECK(oled2::sessionRunning() && oled2::sessionBits() == 2);
    auto p = frame(); std::set<uint32_t> levels; for (int i = 20 * 128; i < 64 * 128; ++i) levels.insert(p[i]);
    CHECK(levels.size() >= 3);
    const uint8_t c1 = oled2::cur.contrast[1];
    oled2::cur.contrast[1] = 0; const auto q = frame(); oled2::cur.contrast[1] = c1;
    int changed = 0; for (int i = 16 * 128; i < 64 * 128; ++i) changed += p[i] != q[i];
    CHECK(changed > 100);
    int hud = 0; for (int i = 0; i < 16 * 128; ++i) hud += p[i] != q[i];
    CHECK(c1 == 0 || hud > 0);                         // the HUD is in every plane, so plane 1's share shows there too
    oled2::cur.show_mask = 1; const auto r = frame(); oled2::cur.show_mask = 0xFF;   // plane 1 hidden = contrast 0
    CHECK(r == q);
  }

  // 7. Others > Reset asks the frontend for a restart (a fresh process, like the board).
  { AdminCommand c = {}; c.action = 6; queueAdmin(c); run(500);
    app_state = STATE_MENU_OTHERS; menu_cursor = (int8_t)menuRowOfItem(MENU_ITEM_OTHERS_RESET); menu_dirty = true; run(60);
    devhost::setKeys(16); run(100); devhost::setKeys(0); run(100);
    CHECK(devhost::needRestart()); }

  printf("[DEVICE-HOST] %s %s (%d failed)\n", mode == 0 ? "TFT" : mode == 1 ? "OLED" : "OLED+TFT", fails ? "FAIL" : "ok", fails);
  return fails ? 1 : 0;
}
