#pragma once
// V63gn: the whole Minespclone firmware (splash, menus, Memory view, gameplay, logs) running on a PC, with no SDL
// and no browser in here. desktop/device_sdl.cpp (SDL2 window) and web/sim_main.cpp (Emscripten, simulator.html)
// are thin frontends over this file, so both run exactly the same device code.
//
// How: the firmware headers compile against the host Arduino layer in tests/ui/mock (the one the UI tests use):
// LovyanGFX draws into a 128x128 RGB565 framebuffer (TFT) and a 1 KB SSD1306 page buffer (OLED), LittleFS is a
// folder, EEPROM is a 4 KB array saved to a file, Wi-Fi and the web server are stubs. millis() follows the real
// clock. Input goes in where the web controller's goes (ws_ctrl), so keys mean what they mean in the browser.
//
// Screens, picked at boot like on the board (the firmware's own displayDetect() decides):
//   SCREEN_TFT   no OLED answers -> ST7735 128x128
//   SCREEN_OLED  a simulated SSD1306 answers on the I2C default pins (D2/D1) -> OLED-only board, 128x64
//   SCREEN_DUAL  a simulated SSD1306 on the dual pins (D4/D6) -> OLED menus + TFT game
// Switching screens is a restart (needRestart()), as unplugging a panel would be on the board.
//
// Grey (multi-bit) OLED: the firmware's I2C transport runs here (the SPI ones need the ESP8266 FIFO and fall back to
// I2C, as the firmware itself does), and render() mixes the bit planes into grey the way the panel's eye-averaged
// plane cycling would. Not simulated: Wi-Fi, the web pages and the USB host have nothing to talk to.
#ifndef ESP8266
#define ESP8266 1
#define ARDUINO_ARCH_ESP8266 1
#endif
#ifndef SIM_UNLOCKED_RAM
#define SIM_UNLOCKED_RAM 1
#endif
#include "../tests/ui/mock/Arduino.h"
#include "../firmware/minespclone/device_platform.h"
#include "../firmware/minespclone/engine.h"
#include "../firmware/minespclone/device_session.h"
#include "../firmware/minespclone/device_ui.h"
#include "../firmware/minespclone/device_app.h"
#include <sys/stat.h>
#include <string>

namespace devhost {

enum Screen : uint8_t { SCREEN_TFT = 0, SCREEN_OLED, SCREEN_DUAL };
enum RamProfile : uint8_t { RAM_ESP8266_WIFI = 0, RAM_ESP8266_NOWIFI = 1, RAM_ESP32 = 2 };
static RamProfile ram_profile = RAM_ESP8266_WIFI;

static void applyRamProfile(RamProfile p) {
  ram_profile = (p <= RAM_ESP32) ? p : RAM_ESP8266_WIFI;
  if (ram_profile == RAM_ESP32) {
    g_mock_free_heap = 327680;       // ~320 KiB free DRAM (unlocked ESP32 target)
    sim_active_max_cols_xz = 16;
    sim_active_max_pool_slots = 1024;
  } else if (ram_profile == RAM_ESP8266_NOWIFI) {
    g_mock_free_heap = 66208;        // measured nosdk8266 free DRAM heap at boot
    sim_active_max_cols_xz = 12;
    sim_active_max_pool_slots = 252;
  } else {
    g_mock_free_heap = 31000;        // stock ESP8266 + NonOS SDK + Wi-Fi/LwIP
    sim_active_max_cols_xz = 12;
    sim_active_max_pool_slots = 252;
  }
}
static void setRamProfile(RamProfile p) { applyRamProfile(p); }

// One SSD1306 on two mock pins: ACKs its address during the boot probe (bit-banged I2C), nothing else.
struct SimPanel {
  int sda = -1, scl = -1; uint8_t addr = 0x3C; bool on = false;
  int prevSda = 1, prevScl = 1, bits = 0; uint8_t byte = 0; bool active = false, ackPhase = false;
  void step() {
    if (!on) return;
    const int s = mockPinLine(sda), c = mockPinLine(scl);
    if (prevScl && c && prevSda && !s) { active = true; bits = 0; byte = 0; ackPhase = false; }
    else if (prevScl && c && !prevSda && s) { active = false; if (ackPhase) { g_mock_pin_pull[sda] = 0; ackPhase = false; } }
    else if (active && !prevScl && c && bits < 8) { byte = (uint8_t)((byte << 1) | s); ++bits; }
    else if (active && prevScl && !c) {
      if (ackPhase) { g_mock_pin_pull[sda] = 0; ackPhase = false; active = false; }
      else if (bits == 8) { if (byte == (uint8_t)(addr << 1)) { g_mock_pin_pull[sda] = 1; ackPhase = true; } else active = false; }
    }
    prevSda = mockPinLine(sda); prevScl = mockPinLine(scl);
  }
};
static SimPanel sim_panel;
static void onPins() { sim_panel.step(); }

static Screen screen = SCREEN_TFT;
static std::string root, eeprom_path;
static uint8_t eeprom_saved[sizeof(EEPROM.mem)];
static uint32_t clock_base = 0;
static bool clock_set = false;
static int restarts_at_boot = 0;
static void (*log_sink)(const char* text, size_t n) = nullptr;   // the firmware's serial output

static void mkdirs(const std::string& p) {
  std::string cur;
  for (size_t i = 0; i < p.size(); ++i) { cur += p[i]; if ((p[i] == '/' || p[i] == '\\') && cur.size() > 1) mockMkdir(cur); }
  mockMkdir(p);
}
static void flushSerial() {
  if (!Serial.out.empty()) { if (log_sink) log_sink(Serial.out.data(), Serial.out.size()); Serial.out.clear(); }
}
static void saveEeprom() {
  if (memcmp(eeprom_saved, EEPROM.mem, sizeof eeprom_saved) == 0) return;
  memcpy(eeprom_saved, EEPROM.mem, sizeof eeprom_saved);
  if (FILE* f = fopen(eeprom_path.c_str(), "wb")) { fwrite(EEPROM.mem, 1, sizeof EEPROM.mem, f); fclose(f); }
}

// data_dir: where the flash file system (worlds, logs) and eeprom.bin live; made if missing.
// now_ms: the caller's clock (any start value).
static void boot(Screen s, const char* data_dir, uint32_t now_ms) {
  screen = s;
  root = data_dir; if (!root.empty() && root.back() == '/') root.pop_back();
  mkdirs(root + "/fs");
  g_fs_root = root + "/fs";
  eeprom_path = root + "/eeprom.bin";
  if (FILE* f = fopen(eeprom_path.c_str(), "rb")) { (void)!fread(EEPROM.mem, 1, sizeof EEPROM.mem, f); fclose(f); }
  memcpy(eeprom_saved, EEPROM.mem, sizeof eeprom_saved);
  applyRamProfile(ram_profile);
  g_mock_millis = 1000; clock_base = now_ms; clock_set = true;
  for (int p = 0; p < 40; ++p) { g_mock_pin_mode[p] = INPUT; g_mock_pin_level[p] = 0; g_mock_pin_pull[p] = 0; }
  sim_panel = SimPanel();
  if (s == SCREEN_OLED) { sim_panel.on = true; sim_panel.sda = MINESPCLONE_OLED_I2C_SDA; sim_panel.scl = MINESPCLONE_OLED_I2C_SCL; }
  if (s == SCREEN_DUAL) { sim_panel.on = true; sim_panel.sda = MINESPCLONE_SSD1306_SDA; sim_panel.scl = MINESPCLONE_SSD1306_SCL; }
  g_mock_pin_changed = onPins;
  restarts_at_boot = ESP.restarts;
  appSetup();
  if (cfg.cols_xz > activeMaxColsXZ()) { cfg.cols_xz = (uint8_t)activeMaxColsXZ(); saveConfig(); }
  flushSerial(); saveEeprom();
}

// One pass of the firmware's loop(). Call it as often as you like (a frontend calls it once per frame or more).
static void step(uint32_t now_ms) {
  const uint32_t real = 1000u + (now_ms - clock_base);
  if ((int32_t)(real - g_mock_millis) > 0) g_mock_millis = real;   // delay() inside the firmware may run ahead
  appLoop();
  flushSerial(); saveEeprom();
}
// The firmware asked for a restart (Reset, settings resets, display changes). The frontend boots again.
static bool needRestart() { return ESP.restarts != restarts_at_boot; }

// ---- input, as the web controller sends it (server.h): key bits, look, mine / place / menu, block.
// V63gr: input also ends the demo camera, as any web socket message does in server.h (it never did here).
static void userInput() { player.auto_demo = false; player.last_input_ms = millis(); }
static void setKeys(uint16_t mask) { ws_ctrl.key_mask = mask; if (mask) userInput(); else player.last_input_ms = millis(); }
static void look(int dx, int dy) {                     // like pointer lock: dx right, dy up, already scaled
  if (app_state != STATE_PLAYING) return;
  ws_ctrl.pending_dyaw += dx * 0.001f; ws_ctrl.pending_dpitch += dy * 0.001f; userInput();
}
static void mine() { if (app_state == STATE_PLAYING) { ws_ctrl.mine_req = true; userInput(); } }
static void place() { if (app_state == STATE_PLAYING) { ws_ctrl.place_req = true; userInput(); } }
static void pick() { if (app_state == STATE_PLAYING && player.target.hit && player.target.block_id != BLOCK_AIR && player.target.block_id != BLOCK_WATER && player.target.block_id != BLOCK_BEDROCK) { player.selected_block = player.target.block_id; userInput(); } }
static void menu() {                                   // M: in play the pause menu, in menus back to the main menu
  if (app_state == STATE_PLAYING) { AdminCommand c = {}; c.action = 6; queueAdmin(c); }
  else Serial.in.push_back('m');
}
static void block(int n) {
  if (n == 1) player.selected_block = BLOCK_COBBLESTONE;
  else if (n == 2) player.selected_block = BLOCK_PLANKS;
  else if (n == 3) player.selected_block = BLOCK_GRASS;
  else if (n == 4) player.selected_block = BLOCK_GLASS;    // V63hk
  else if (n == 5) player.selected_block = BLOCK_CACTUS;
}
static void serialType(const char* s) { while (*s) Serial.in.push_back(*s++); }   // the serial console

// ---- what is on the screens, as 0xAARRGGBB pixels.
// TFT 128x128; OLED 128x64 drawn like the usual two-colour panel (rows 0..15 yellow, the rest blue).
static const int OUT_W = 128;
static int outHeight() { return screen == SCREEN_TFT ? 128 : screen == SCREEN_OLED ? 64 : 128 + 8 + 64; }
static inline uint32_t rgb565to888(uint16_t c) {
  const uint32_t r = (c >> 11) & 31, g = (c >> 5) & 63, b = c & 31;
  return 0xFF000000u | ((r << 3 | r >> 2) << 16) | ((g << 2 | g >> 4) << 8) | (b << 3 | b >> 2);
}
static void drawTft(uint32_t* out) {
  // setSwapBytes(true) on the device means "the image data is plain RGB565": the mock keeps it as is
  for (int i = 0; i < 128 * 128; ++i) out[i] = rgb565to888(lcd.fb[i]);
}
// Grey (multi-bit) OLED: on the board, oled2 shows its N bit planes one after another, plane k at contrast
// cur.contrast[k], and the eye averages them. Here each pixel's brightness is that average, in absolute terms:
// sum over the planes whose bit is set (and that Show plane leaves on) of contrast / 255, divided by N. So each
// plane's contrast setting changes the picture as it would on the panel: lower plane 0 and its share dims.
// Planes 1.. only hold the game pages (V63fx); the HUD pages come from plane 0 in every plane.
static float oledLevel(int py, int px) {           // physical page-buffer coordinates
  const uint8_t* page0 = oled.page;
  const int pg = py >> 3; const uint8_t mask = (uint8_t)(1u << (py & 7));
  const bool b0 = page0 && (page0[pg * 128 + px] & mask);
  if (!oled2::sessionRunning() || oled2::sessionBits() < 2) return b0 ? 1.0f : 0.0f;
  const int lo = oled2::gamePageLo(), nb = oled2::sessionBits();
  const bool game = pg >= lo && pg < lo + (int)oled2::GAME_PAGES;
  float on = 0.0f;
  for (int k = 0; k < nb; ++k) {
    if (!(oled2::cur.show_mask & (1u << k))) continue;   // a hidden plane's time slot stays dark
    bool b = b0;
    if (k > 0 && game) { const uint8_t* pk = oled2::bufs[0][k]; b = pk && (pk[(pg - lo) * 128 + px] & mask); }
    if (b) on += (float)oled2::cur.contrast[k] / 255.0f;
  }
  return on / (float)nb;
}
// The level above is light (linear: what the planes and their contrast add up to). Screens show sRGB, so each
// pixel's colour goes to linear light, is scaled by the level and comes back gamma encoded: a pixel at a quarter
// of the light looks like it would on the panel, not like a quarter of the sRGB value.
static inline float srgbToLinear(float c) { return c <= 0.04045f ? c / 12.92f : powf((c + 0.055f) / 1.055f, 2.4f); }
static inline float linearToSrgb(float l) { return l <= 0.0031308f ? l * 12.92f : 1.055f * powf(l, 1.0f / 2.4f) - 0.055f; }
static uint32_t lit(uint32_t rgb, float level) {
  if (level <= 0.0f) return 0xFF000000u;
  if (level >= 1.0f) return 0xFF000000u | rgb;
  uint32_t out = 0xFF000000u;
  for (int sh = 16; sh >= 0; sh -= 8) {
    const float c = linearToSrgb(srgbToLinear((float)((rgb >> sh) & 255) / 255.0f) * level);
    out |= (uint32_t)(c * 255.0f + 0.5f) << sh;
  }
  return out;
}
static void drawOled(uint32_t* out) {
  for (int y = 0; y < 64; ++y) for (int x = 0; x < 128; ++x) {
    // the panel is mounted rotated (setRotation(2)): the mock stores physical pages, so turn it back for viewing
    const float v = oledLevel(63 - y, 127 - x);
    out[y * 128 + x] = lit(y < 16 ? 0xFFD23Cu : 0x5AC8FFu, v);   // the usual two-colour panel: yellow band, blue body
  }
}
static void render(uint32_t* out) {                    // OUT_W x outHeight()
  if (screen == SCREEN_TFT) drawTft(out);
  else if (screen == SCREEN_OLED) drawOled(out);
  else {
    drawOled(out);
    for (int i = 128 * 64; i < 128 * 72; ++i) out[i] = 0xFF202020u;
    drawTft(out + 128 * 72);
  }
}

}  // namespace devhost
