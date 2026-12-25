// V63bs boot display detection. Runs the real bit-banged I2C probe (device_platform.h) against simulated SSD1306
// panels wired to the mock GPIO, then checks the chosen mode, pins, address, the TFT chip select and the
// per-display output mode kept in EEPROM. Build and run from the project root, once per build mode:
//   for m in 0 1 2 3; do g++ -std=gnu++17 -w -O1 -DMINESPCLONE_DISPLAY=$m -Itests/ui/mock -I. \
//     tests/cpp/display_detect_test.cpp -o /tmp/display_detect_$m -lm && /tmp/display_detect_$m || break; done
#define ESP8266 1
#define ARDUINO_ARCH_ESP8266 1
#include "../ui/mock/Arduino.h"
#include "../../firmware/minespclone/src/app/device_platform.h"
#include "../../firmware/minespclone/src/core/engine.h"
#include "../../firmware/minespclone/src/app/device_session.h"
#include "../../firmware/minespclone/src/ui/device_ui.h"
#include <cstdio>

static int fails = 0;
#define CHECK(c) do { if (!(c)) { ++fails; std::printf("FAIL line %d: %s\n", __LINE__, #c); } } while (0)

// One SSD1306 on its own two pins: watches START, clocks in the address byte and pulls SDA low on the 9th clock
// when the byte is its address with the write bit. It never answers anything else.
struct SimPanel {
  int sda = -1, scl = -1; uint8_t addr = 0x3C; bool on = false;
  int prevSda = 1, prevScl = 1, bits = 0; uint8_t byte = 0; bool active = false, ackPhase = false;
  int acks = 0, starts = 0;
  int stuck = 0;                    // V63em: holds SDA low for this many more SCL rising edges (a panel stuck mid-byte)
  void reset() { prevSda = prevScl = 1; bits = 0; byte = 0; active = ackPhase = false; acks = starts = 0; stuck = 0; }
  void step() {
    if (!on) return;
    const int s = mockPinLine(sda), c = mockPinLine(scl);
    if (stuck > 0) {
      if (!prevScl && c) --stuck;
      g_mock_pin_pull[sda] = stuck > 0 ? 1 : 0;
      prevSda = mockPinLine(sda); prevScl = mockPinLine(scl);
      return;
    }
    if (prevScl && c && prevSda && !s) { active = true; bits = 0; byte = 0; ackPhase = false; ++starts; }
    else if (prevScl && c && !prevSda && s) { active = false; if (ackPhase) { g_mock_pin_pull[sda] = 0; ackPhase = false; } }
    else if (active && !prevScl && c && bits < 8) { byte = (uint8_t)((byte << 1) | s); ++bits; }
    else if (active && prevScl && !c) {
      if (ackPhase) { g_mock_pin_pull[sda] = 0; ackPhase = false; active = false; }       // after the ACK clock
      else if (bits == 8) {
        if (byte == (uint8_t)(addr << 1)) { g_mock_pin_pull[sda] = 1; ackPhase = true; ++acks; }
        else active = false;                                                                // not us: NACK
      }
    }
    prevSda = mockPinLine(sda); prevScl = mockPinLine(scl);
  }
};
// One simulated panel per wiring; at most one is switched on per boot (a board has one OLED).
// W_SWAPPED: the dual pair with SDA/SCL swapped (D6/D4, the pre-V63bs wiring, no longer supported since V63cq).
enum { W_HEADER, W_DUAL, W_I2S, W_I2C, W_SUPPORTED, W_SWAPPED = W_SUPPORTED, W_COUNT };
static SimPanel panel[W_COUNT];
static const int PIN_SDA[W_COUNT] = {MINESPCLONE_OLED_SPECIAL_SDA, MINESPCLONE_SSD1306_SDA, MINESPCLONE_OLED_I2S_SDA, MINESPCLONE_OLED_I2C_SDA, MINESPCLONE_SSD1306_SCL};
static const int PIN_SCL[W_COUNT] = {MINESPCLONE_OLED_SPECIAL_SCL, MINESPCLONE_SSD1306_SCL, MINESPCLONE_OLED_I2S_SCL, MINESPCLONE_OLED_I2C_SCL, MINESPCLONE_SSD1306_SDA};
static const uint8_t WIRING_OF[W_COUNT] = {WIRING_SPI_HEADER, WIRING_DUAL, WIRING_I2S_HEADER, WIRING_I2C_DEFAULT, WIRING_NONE};
static const char* const W_NAME[W_COUNT] = {"D7/D6 header", "D4/D6 dual", "RX/D4 i2s", "D2/D1 i2c", "D6/D4 swapped"};
// TFT safety: CS may only go low once the other wirings are done (the I2C-default pair is CS/DC and goes last),
// and the TFT's SCK is never touched.
static bool cs_seen_low = false, cs_low_early = false, sck_moved = false;
static int last_line[40];
static void onPins() {
  for (SimPanel& p : panel) p.step();
  if (mockPinLine(LCD_CS) == 0) cs_seen_low = true;
  for (int p = 0; p < 40; ++p) {
    const int l = mockPinLine(p);
    if (l != last_line[p]) {
      if (cs_seen_low && p != LCD_CS && p != LCD_DC) cs_low_early = true;
      if (p == LCD_SCK) sck_moved = true;
      last_line[p] = l;
    }
  }
}
static int totalAcks() { int n = 0; for (SimPanel& p : panel) n += p.acks; return n; }

static void boot(int wiring, uint8_t addr) {
  for (int p = 0; p < 40; ++p) { g_mock_pin_mode[p] = INPUT; g_mock_pin_level[p] = 0; g_mock_pin_pull[p] = 0; }
  for (int w = 0; w < W_COUNT; ++w) {
    panel[w].reset(); panel[w].on = (w == wiring) && PIN_SDA[w] >= 0; panel[w].addr = addr;
    panel[w].sda = PIN_SDA[w] < 0 ? 39 : PIN_SDA[w]; panel[w].scl = PIN_SCL[w] < 0 ? 38 : PIN_SCL[w];
  }
  g_display.oled_sda = g_display.oled_scl = -1; g_display.oled_addr = 0x3C; cs_seen_low = cs_low_early = sck_moved = false;
  for (int p = 0; p < 40; ++p) last_line[p] = mockPinLine(p);
  g_mock_pin_changed = onPins;
  displayDetect();
  g_mock_pin_changed = nullptr;
  for (int p = 0; p < 40; ++p) CHECK(g_mock_pin_pull[p] == 0);      // every simulated panel let go of the bus
  CHECK(!cs_low_early); CHECK(!sck_moved);
}

int main() {
  std::printf("[DETECT] build MINESPCLONE_DISPLAY=%d\n", MINESPCLONE_DISPLAY);
  for (int w = -1; w < W_SUPPORTED; ++w) {
    for (uint8_t addr : {(uint8_t)0x3C, (uint8_t)0x3D, (uint8_t)0x27}) {
      if (w < 0 && addr != 0x3C) continue;
      if (w >= 0 && PIN_SDA[w] < 0) continue;                        // wiring not probed on this chip
      boot(w, addr);
      const bool answers = w >= 0 && addr != 0x27;
      uint8_t wantWiring = answers ? WIRING_OF[w] : WIRING_NONE;
      uint8_t want = !answers ? DISPLAY_TFT : WIRING_OF[w] == WIRING_DUAL ? DISPLAY_DUAL : DISPLAY_OLED;
      int sda = answers ? PIN_SDA[w] : -1, scl = answers ? PIN_SCL[w] : -1; uint8_t wantAddr = answers ? addr : 0x3C;
#if MINESPCLONE_DISPLAY == 1
      want = DISPLAY_TFT;
#elif MINESPCLONE_DISPLAY == 2
      want = DISPLAY_OLED;
      if (!answers) { const bool i2c = MINESPCLONE_OLED_I2C_SDA >= 0; wantWiring = i2c ? WIRING_I2C_DEFAULT : WIRING_SPI_HEADER;
                      sda = i2c ? MINESPCLONE_OLED_I2C_SDA : MINESPCLONE_OLED_SPECIAL_SDA; scl = i2c ? MINESPCLONE_OLED_I2C_SCL : MINESPCLONE_OLED_SPECIAL_SCL; }
#elif MINESPCLONE_DISPLAY == 3
      want = DISPLAY_DUAL;
      if (wantWiring != WIRING_DUAL) { wantWiring = WIRING_DUAL; sda = MINESPCLONE_SSD1306_SDA; scl = MINESPCLONE_SSD1306_SCL; wantAddr = 0x3C; }
#endif
      std::printf("[DETECT] %-12s 0x%02X -> %-8s %-24s SDA %2d SCL %2d 0x%02X%s acks %d\n", w < 0 ? "nothing" : W_NAME[w], addr,
                  displayModeName(), displayWiringName(g_display.wiring), (int)g_display.oled_sda, (int)g_display.oled_scl,
                  (unsigned)g_display.oled_addr, displayOled2BitCapable() ? " 2-bit" : "", totalAcks());
      CHECK(g_display.mode == want);
      CHECK(g_display.wiring == wantWiring);
      if (want != DISPLAY_TFT) { CHECK(g_display.oled_sda == sda); CHECK(g_display.oled_scl == scl); CHECK(g_display.oled_addr == wantAddr); }
      CHECK(totalAcks() == (answers ? 1 : 0));                     // exactly the right panel answered, once
      CHECK(displayOled2BitCapable() == (want == DISPLAY_OLED && wantWiring == WIRING_SPI_HEADER));
      CHECK(displayOledI2sCapable() == (want == DISPLAY_OLED && wantWiring == WIRING_I2S_HEADER));   // V64ab
    }
  }
  // D6/D4 is the dual pair swapped: no probe may make that panel answer, so the board falls back to TFT only.
  boot(W_SWAPPED, 0x3C); CHECK(totalAcks() == 0);
#if MINESPCLONE_DISPLAY == 0
  CHECK(g_display.wiring == WIRING_NONE && g_display.mode == DISPLAY_TFT);
#endif
  boot(W_DUAL, 0x3C);   CHECK(panel[W_DUAL].acks == 1 && totalAcks() == 1 && g_display.wiring == WIRING_DUAL);

  // Helper predicates.
  g_display.mode = DISPLAY_OLED; CHECK(displayOledOnly() && displayHasOled() && !displayHasTft());
  g_display.mode = DISPLAY_DUAL; CHECK(!displayOledOnly() && displayHasOled() && displayHasTft());
  g_display.mode = DISPLAY_TFT;  CHECK(!displayOledOnly() && !displayHasOled() && displayHasTft());

  // One saved output mode per display kind: save on the OLED, then on the TFT, and each comes back.
  setDefaultConfig();
  g_display.mode = DISPLAY_OLED; g_display.output_on_oled = true;  g_output.output_mode = 7; saveConfig();          // OLED: Grid
  g_display.mode = DISPLAY_TFT;  g_display.output_on_oled = false; loadConfig(); CHECK(g_output.output_mode == 0);   // TFT never saved: Normal
  g_output.output_mode = 4; saveConfig();                                                                  // TFT: Raysteps
  g_display.output_on_oled = true;  loadConfig(); CHECK(g_output.output_mode == 7);
  g_display.output_on_oled = false; loadConfig(); CHECK(g_output.output_mode == 4);
  // A V63br-era EEPROM (no TFT marker) keeps its OLED mode and gives the TFT the default.
  EEPROM.write(sizeof(DeviceConfigV1) + 17, 0xFF); EEPROM.commit();
  g_display.output_on_oled = false; loadConfig(); CHECK(g_output.output_mode == 0);
  g_display.output_on_oled = true;  loadConfig(); CHECK(g_output.output_mode == 7);
  // V63fj: an EEPROM from before 8x8 Bayer was removed (marker 0x5D) is converted: 8x8 -> 4x4, later modes one down.
  CHECK(EEPROM.read(sizeof(DeviceConfigV1) + 14) == 0x5E);
  for (int old = 0; old < 14; ++old) {
    EEPROM.write(sizeof(DeviceConfigV1) + 14, 0x5D); EEPROM.write(sizeof(DeviceConfigV1) + 11, (uint8_t)old); EEPROM.commit();
    g_display.output_on_oled = true; loadConfig();
    CHECK(g_output.output_mode == (old == 0 ? 0 : old == 1 ? 1 : old - 1));
  }
  { char nm[16]; g_output.output_mode = 1; outputModeName(1, nm, sizeof nm); CHECK(strcmp(nm, "4x4 Bayer") == 0);
    outputModeName(12, nm, sizeof nm); CHECK(strcmp(nm, "4x2 Bayer") == 0); CHECK(OUTPUT_MODE_COUNT == 13 && OUTPUT_MODE_DEFAULT == 1); }

  // Dual wiring: menus go to the SSD1306, the game to the TFT (full colour output list), and the OLED is left alone
  // while playing.
  {
    g_fs_root = "/tmp/mock_fs_detect"; system("rm -rf /tmp/mock_fs_detect && mkdir -p /tmp/mock_fs_detect/logs");
    g_display.mode = DISPLAY_DUAL; g_display.wiring = WIRING_DUAL; g_display.oled_sda = MINESPCLONE_SSD1306_SDA; g_display.oled_scl = MINESPCLONE_SSD1306_SCL;
    g_display.output_on_oled = displayOledOnly(); outputModeSelectForDisplay();
    CHECK(!g_display.output_on_oled && OUTPUT_MODE_COUNT == 9);
    CHECK(oledMenuAttachPanel());
    CHECK(oled.page != nullptr);
    setDefaultConfig(); initTexturesAndPalette(); fs_ready = true;
    const int oledBefore = oled.displays;
    app_state = STATE_MENU_MAIN; menu_dirty = true; g_mock_millis += 500; renderMenuScreen();
    CHECK(oled.displays > oledBefore);                                  // menu reached the panel
    CHECK(initNewWorld());
    app_state = STATE_PLAYING; g_mock_free_heap = 20000;
    // This test bypasses loop(), which prepares the default Plane renderer before renderFrame().
    CHECK(preparePlaneLanes(plane_width));
    const long lcdBefore = lcd.bus_ops; const int oledPlay = oled.displays;
    for (int i = 0; i < 3; ++i) { g_mock_millis += 300; renderFrame(12.0f); }
    std::printf("[DETECT] dual: TFT bus calls during 3 game frames %ld, OLED frames %d\n", lcd.bus_ops - lcdBefore, oled.displays - oledPlay);
    CHECK(lcd.bus_ops - lcdBefore > 128 * 64);                         // the view went to the TFT
    CHECK(oled.displays == oledPlay);
    releasePlaneLanes();
  }

  // V63em: bus recovery. A panel stuck mid-byte (SDA held low) is freed with at most 9 clocks and a STOP, after which
  // it answers the probe; one that never lets go is reported, and no line is left driven.
  {
    boot(W_HEADER, 0x3C);
    SimPanel& p = panel[W_HEADER];
    const int sda = PIN_SDA[W_HEADER], scl = PIN_SCL[W_HEADER];
    g_mock_pin_changed = onPins;
    p.reset(); p.stuck = 5; g_mock_pin_pull[sda] = 1;
    CHECK(!displayI2cProbe(sda, scl, 0x3C));               // the probe alone gives up on a held line
    CHECK(displayI2cRecover(sda, scl) && p.stuck == 0 && g_mock_pin_pull[sda] == 0);
    CHECK(displayI2cProbe(sda, scl, 0x3C) && p.acks == 1);
    p.reset(); CHECK(displayI2cRecover(sda, scl));         // a free bus: just a STOP
    p.stuck = 9; g_mock_pin_pull[sda] = 1; CHECK(displayI2cRecover(sda, scl) && p.stuck == 0);   // 9 clocks is the limit
    p.stuck = 100; g_mock_pin_pull[sda] = 1; CHECK(!displayI2cRecover(sda, scl) && p.stuck == 91);
    g_mock_pin_changed = nullptr;
    p.stuck = 0; g_mock_pin_pull[sda] = 0;
    CHECK(g_mock_pin_mode[sda] != OUTPUT && g_mock_pin_mode[scl] != OUTPUT);   // released (pull-ups) afterwards
  }

  std::printf(fails ? "[DETECT] %d failed checks\n" : "[DETECT] ok\n", fails);
  return fails ? 1 : 0;
}
