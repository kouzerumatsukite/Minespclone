// V63dz/V63ea: Experimental > OLED Special Mode on an OLED-only board, I2C transport (the host has no SPI FIFO).
// Menu rows; the tuning demo: HUD rows with up/down (wrapping), left/right changes applied live (plane contrast sent
// with each plane, bit depth restarts with more planes, setup commands D5/D9/DB sent), the picture in rows 16..63 and
// the white HUD in rows 0..15, the menu blocked while it runs, Select -> "Apply settings?" with Yes (saved to
// /oled2.cfg, used by gameplay), No (changes dropped) and Cancel (back to the demo); the panel is initialised again
// and the canvas is back on the panel buffer after each exit; the gameplay toggle is saved; a dual board cannot start.
//   g++ -std=gnu++17 -w -O0 -Itests/ui/mock -I. tests/ui/oled2_menu_test.cpp -o /tmp/oled2 && /tmp/oled2
#define ESP8266 1
#define ARDUINO_ARCH_ESP8266 1
#define OLED2_TEST_HUD_HOOK 1   // V63fy: lets the order/timing checks write the HUD pages with every plane
#include "mock/Arduino.h"
#include "../../firmware/minespclone/src/app/device_platform.h"
#include "../../firmware/minespclone/src/core/engine.h"
#include "../../firmware/minespclone/src/app/device_session.h"
#include "../../firmware/minespclone/src/ui/device_ui.h"
#include "../../firmware/minespclone/src/app/device_app.h"
static int fails = 0;
#define CHECK(c) do { if (!(c)) { ++fails; printf("FAIL line %d: %s\n", __LINE__, #c); } } while (0)

static int rowOf(MenuItemId id) {   // menuRowOfItem() answers 0 for a missing item
  for (int i = 0; i < menuItemCountForState(); ++i) if (menuTftItemIdForIndex(i) == id) return i;
  return -1;
}
static void selectRow(MenuItemId id) {
  const int row = rowOf(id);
  CHECK(row >= 0);
  menu_cursor = (int8_t)row;
  handleMenuAction(0, 0, true);
}
static unsigned levelAt(int x, int y) {
  const oled2::Planes p = oled2::planesOf(0);
  unsigned v = 0;
  // V63fx: HUD rows exist only in plane 0; every plane sends plane 0's HUD pages, so the level there is that bit in all planes.
  for (int k = 0; k < p.n; ++k) v = (v << 1) | ((y < oled2::HUD_ROWS ? p.c[0] : p.c[k])->pixel(x, y) ? 1U : 0U);
  return v;
}
static bool sentCommand(uint8_t a, uint8_t b) {   // the pair a b appears in the mock's command log
  for (int i = 0; i + 1 < oled.ncmds && i < 255; ++i) if (oled.cmds[i] == a && oled.cmds[i + 1] == b) return true;
  return false;
}
static void key(int nav, int adj, bool sel) { handleMenuAction(nav, adj, sel); }
// V63ia: in the tuning demo Up/Down pick the row (Down = next) and Left/Right change the value (Right = +1).
static void row(int d) { handleMenuAction(d, 0, false); }
static void val(int d) { handleMenuAction(0, d, false); }

// V63fk: the defaults these tests were written against (V63fj); settingsDefault() is now the owner's tuned setup.
static oled2::Settings oldDefaults() {
  oled2::Settings s = oled2::settingsDefault();
  s.demo = oled2::D_BANDS; s.plane_t10 = 0; s.mux_sync = oled2::MUX_PULSE; s.precharge1 = 1; s.precharge2 = 15; s.osc = 8; s.vcomh = 3;
  s.mux_low = 2; s.scan_flip = 1; s.write_rev = 0; s.release_page = 8; s.disp_offset = 0; s.start_line = 0;
  return s;
}
int main() {
  g_fs_root = "/tmp/mock_fs_oled2"; system("rm -rf /tmp/mock_fs_oled2 && mkdir -p /tmp/mock_fs_oled2");
  setDefaultConfig(); fs_ready = true;
  g_display.mode = DISPLAY_TFT; app_state = STATE_MENU_EXPERIMENTAL;
  CHECK(rowOf(MENU_ITEM_EXP_OLED_SPECIAL) < 0);                          // TFT board: no row

  g_display.mode = DISPLAY_OLED; g_display.wiring = WIRING_I2C_DEFAULT; g_display.output_on_oled = true;
  g_display.oled_sda = MINESPCLONE_OLED_I2C_SDA; g_display.oled_scl = MINESPCLONE_OLED_I2C_SCL;
  CHECK(oledMenuAttachPanel());
  app_state = STATE_MENU_EXPERIMENTAL;
  CHECK(rowOf(MENU_ITEM_EXP_OLED_SPECIAL) == 1);
  selectRow(MENU_ITEM_EXP_OLED_SPECIAL);
  CHECK(app_state == STATE_MENU_OLED_SPECIAL && menuItemCountForState() == 5);   // V63ia: + Grey Settings
  // V63ee: SPI Probe needs the D7/D6 wiring (and an ESP8266): here it says n/a and does nothing.
  { char b[20]; CHECK(strcmp(mvO2Probe(b, sizeof b), "n/a") == 0);
    const int i0 = oled.inits; selectRow(MENU_ITEM_OLED2_PROBE);
    CHECK(!oled2::probeActive() && oled.inits == i0 && app_state == STATE_MENU_OLED_SPECIAL); }
  { char t[20]; strncpy(t, menuTitleForState(), sizeof t); CHECK(strcmp(t, "OLED SPECIAL") == 0); }

  // ---- demo start (defaults: 2 bit, I2C, 255/128) -------------------------------------------------------------------
  oled2::saved = oldDefaults(); oled2::live = oled2::saved; oled2::settings_loaded = true;   // V63fk: see oldDefaults()
  oled2::test_hud_every_plane = true;                                   // V63fy: the HUD-skip checks turn it off
  const int inits0 = oled.inits, d0 = oled.displays; oled.ncmds = 0;
  selectRow(MENU_ITEM_OLED2_DEMO);
  CHECK(oled2::demoActive() && oled2::sessionActive() && oled2::cur.bits == 2);
  CHECK(oled.displays == d0 + 2 * 8);                                    // V63fw: 8 page writes per plane
  CHECK(oled.bright_at[d0 & 255] == 255 && oled.bright_at[(d0 + 8) & 255] == 128);
  CHECK(sentCommand(0xD5, 0x80) && sentCommand(0xD9, 0xF1) && sentCommand(0xDB, 0x40));
  CHECK(sentCommand(0xA8, 0x01) && sentCommand(0xA8, 0x3F));                     // V63ed: mux pulse on I2C too
  { bool clean = false;                                                          // V63el: clean state first
    for (int i = 0; i + 5 < oled.ncmds && i < 250; ++i)
      if (oled.cmds[i] == 0x2E && oled.cmds[i + 1] == 0x23 && oled.cmds[i + 2] == 0x00 && oled.cmds[i + 3] == 0xD6 && oled.cmds[i + 4] == 0x00) clean = true;
    CHECK(clean); }
  for (int b = 0; b < 4; ++b) CHECK(levelAt(b * 32 + 16, 40) == (unsigned)b);    // shade bands
  { // V63fj: FS Dither in grey: rows diffused to the 2^N levels keep the tone on average (then the demo redraws)
    const oled2::Planes p = oled2::planesOf(0); static uint16_t px[128]; static int16_t err[260]; int lastY = 1 << 20;
    for (unsigned g : {40u, 100u, 170u, 230u}) {
      const uint16_t c = (uint16_t)(((g >> 3) << 11) | ((g >> 2) << 5) | (g >> 3)); for (auto& v : px) v = c;
      const int tone = deviceOledScreens::ditherTone(c, 0); long sum = 0; lastY = 1 << 20;
      for (int y = 20; y < 52; ++y) greyDiffuseRow(p, px, y, &lastY, err, 0, false);
      for (int y = 20; y < 52; ++y) for (int x = 0; x < 128; ++x) sum += levelAt(x, y);
      const double avg = sum * 255.0 / 3.0 / (32 * 128);
      CHECK(avg > tone - 6 && avg < tone + 6);
    }
    oled2::demoDrawAllSets(); }
  CHECK(levelAt(10, 3) == 0 || levelAt(10, 3) == 3);                             // HUD rows are white or black only
  { int lit = 0; for (int y = 0; y < 16; ++y) for (int x = 0; x < 128; ++x) { const unsigned l = levelAt(x, y); CHECK(l == 0 || l == 3); lit += l == 3; } CHECK(lit > 40); }
  // The menu does not draw over it; a service pass refreshes both planes.
  menu_dirty = true; const int d1 = oled.displays; renderMenuScreen();
  CHECK(!menu_dirty && oled.displays == d1);
  oled2::service(); CHECK(oled.displays == d1 + 2 * 8);

  // ---- HUD: up/down move rows and wrap, left/right change the value ------------------------------------------------
  CHECK(oled2::g_demo.demo_row == oled2::R_DEMO);
  row(-1); CHECK(oled2::g_demo.demo_row == oled2::R_RESET);                   // up from the first row wraps
  row(1); CHECK(oled2::g_demo.demo_row == oled2::R_DEMO);
  val(1); CHECK(oled2::live.demo == oled2::D_GRADIENT);                 // demo 1
  row(1); CHECK(oled2::g_demo.demo_row == oled2::R_BITS);
  { const int i0 = oled.inits;
    val(1); CHECK(oled2::cur.bits == 3 && oled2::sessionActive());      // restart with 3 planes
    CHECK(oled.inits == i0); }                                                   // V63eb: I2C restart keeps the panel
  { const int d2 = oled.displays; oled2::service(); CHECK(oled.displays == d2 + 3 * 8); CHECK(oled.bright_at[(d2 + 16) & 255] == 64); }
  row(1); row(1); CHECK(oled2::g_demo.demo_row == oled2::R_PLANE1);
  val(-1); CHECK(oled2::live.contrast[1] == 127 && oled2::cur.contrast[1] == 127);   // V63ej: 1 per press
  // V63ez: every lab move is logged: the row with its value, and each value change before -> after.
  CHECK(Serial.out.find("[OLED2] lab row: Plane 1 = 128") != std::string::npos);
  CHECK(Serial.out.find("[OLED2] lab Plane 1: 128 -> 127") != std::string::npos);
  { const int d3 = oled.displays; oled2::service(); CHECK(oled.bright_at[(d3 + 8) & 255] == 127); }
  for (int i = 0; i < 20 && oled2::g_demo.demo_row != oled2::R_PRE1; ++i) row(1);
  CHECK(oled2::g_demo.demo_row == oled2::R_PRE1);
  oled.ncmds = 0; val(1); CHECK(oled2::cur.precharge1 == 2 && sentCommand(0xD9, 0xF2));
  // Fewer bits hide a plane row the cursor is on: it moves to a visible row.
  oled2::g_demo.demo_row = oled2::R_PLANE2; key(0, 0, false);
  oled2::g_demo.demo_row = oled2::R_BITS; val(-1); val(-1);         // 3 -> 2 -> 1 bit
  CHECK(oled2::cur.bits == 1);
  oled2::g_demo.demo_row = oled2::R_PLANE2; val(1);                           // row hidden: adjust lands elsewhere
  CHECK(oled2::rowVisible(oled2::g_demo.demo_row, oled2::live));
  oled2::g_demo.demo_row = oled2::R_BITS; val(1); CHECK(oled2::cur.bits == 2);
  // V63hv: a plane's page. A value key on "Plane 1 rows" opens it (logged), Left/Right stay on the page, a nudge goes
  // out with plane 1's commands, a value key on Back returns to "Plane 1 rows".
  oled2::g_demo.demo_row = oled2::R_PSUB1; val(1);
  CHECK(oled2::g_demo.demo_row == oled2::rowMuxHigh(1) && Serial.out.find("[OLED2] lab row: P1 Mux high") != std::string::npos);
  row(1); CHECK(oled2::g_demo.demo_row == oled2::pageRow(1, oled2::PG_OFFSET));
  val(1); CHECK(oled2::live.offset_adj[1] == 1 && oled2::cur.offset_adj[1] == 1 && oled2::live.offset_adj[0] == 0);
  CHECK(Serial.out.find("[OLED2] lab P1 Offset: +0 (D3 00) -> +1 (D3 01)") != std::string::npos);
  val(-1); CHECK(oled2::live.offset_adj[1] == 0);
  row(1); row(1); CHECK(oled2::g_demo.demo_row == oled2::pageRow(1, oled2::PG_TIME));   // V63hv: Time before Back
  { const uint16_t pt = oled2::live.plane_t10, up = oled2::planeTimeStep(pt, 1);   // from "same": one step above Plane time
    char was[16], now[16]; oled2::planeTimeText(pt, was, sizeof was); oled2::planeTimeText(up, now, sizeof now);
    val(1); CHECK(oled2::live.plane_t10k[1] == up && oled2::cur.plane_t10k[1] == up && oled2::live.plane_t10k[0] == oled2::PT_SAME);
    CHECK(Serial.out.find(std::string("[OLED2] lab P1 Time: same ") + was + " -> " + now) != std::string::npos);
    val(-1); CHECK(oled2::live.plane_t10k[1] == oled2::planeTimeStep(up, -1)); }   // its own time
  oled2::g_demo.demo_row = oled2::pageRow(1, oled2::PG_TIME); oled2::live.plane_t10k[1] = oled2::PT_SAME;
  row(1); CHECK(oled2::g_demo.demo_row == oled2::pageRow(1, oled2::PG_BACK));
  row(1); CHECK(oled2::g_demo.demo_row == oled2::rowMuxHigh(1));                   // wraps on the page
  row(-1); val(-1); CHECK(oled2::g_demo.demo_row == oled2::R_PSUB1);                // Back
  row(1); CHECK(oled2::g_demo.demo_row == oled2::R_MUX_LOW);                         // the main list again
  // Moving demo: blocking transport draws a new frame each pass.
  oled2::g_demo.demo_row = oled2::R_DEMO; while (oled2::live.demo != oled2::D_MOTION_RIGHT) val(1);
  { const uint32_t f0 = oled2::g_demo.demo_frame; oled2::service(); oled2::service(); CHECK(oled2::g_demo.demo_frame == f0 + 2); }

  // ---- Select -> plain 1-bit prompt (grey session stopped, panel set up again); Cancel goes back to the demo ---------
  { const int i1 = oled.inits, d6 = oled.displays;
    key(0, 0, true);
    CHECK(oled2::g_demo.dialog && oled2::g_demo.dialog_sel == 0 && oled2::demoActive() && !oled2::sessionActive());
    CHECK(oled.inits == i1 + 1 && oled_menu_canvas.pixels == oled.framebuffer());
    CHECK(oled.displays > d6 && oled.bright_at[(oled.displays - 1) & 255] == oled.bright);   // one plain 1-bit frame
    int lit = 0; for (int y = 0; y < 64; ++y) for (int x = 0; x < 128; ++x) lit += oled_menu_canvas.pixel(x, y);
    CHECK(lit > 200);                                                            // title, summary and options drawn
    menu_dirty = true; const int d7 = oled.displays; renderMenuScreen(); CHECK(oled.displays == d7);   // menu still blocked
  }
  key(0, 1, false); key(0, 1, false); CHECK(oled2::g_demo.dialog_sel == 2);
  CHECK(Serial.out.find("[OLED2] lab: Apply settings?") != std::string::npos && Serial.out.find("[OLED2] lab dialog: Cancel") != std::string::npos);
  key(0, 0, true); CHECK(!oled2::g_demo.dialog && oled2::demoActive() && oled2::sessionActive() && oled2::cur.bits == 2);
  // No: changes dropped, back to the menu, panel set up again.
  key(0, 0, true); key(0, 1, false); CHECK(oled2::g_demo.dialog_sel == 1);
  key(0, 0, true);
  CHECK(!oled2::demoActive() && !oled2::sessionActive());
  CHECK(oled2::live.bits == 2 && oled2::live.precharge1 == 1 && oled2::saved.precharge1 == 1);
  CHECK(oled.inits > inits0 && oled_menu_canvas.pixels == oled.framebuffer());
  CHECK(app_state == STATE_MENU_OLED_SPECIAL && menu_dirty);
  { const int d4 = oled.displays; renderMenuScreen(); CHECK(oled.displays == d4 + 1); }
  { File f = LittleFS.open(oled2::CFG_PATH, "r"); CHECK(!f); }

  // Yes: saved to the file and used for gameplay.
  selectRow(MENU_ITEM_OLED2_DEMO);
  oled2::g_demo.demo_row = oled2::R_BITS; val(1); CHECK(oled2::cur.bits == 3);
  key(0, 0, true); key(0, 0, true);                                              // dialog, Yes
  CHECK(!oled2::demoActive() && oled2::saved.bits == 3);
  { File f = LittleFS.open(oled2::CFG_PATH, "r"); CHECK((bool)f); if (f) { uint8_t h[5]; CHECK(f.read(h, 5) == 5 && h[0] == 'O' && h[1] == '2' && h[2] == 15 && h[4] == 48); f.close(); } }   // V63hv: 48 B; V64ai: version 15
  // Reload from the file.
  oled2::saved = oled2::settingsDefault(); oled2::settings_loaded = false; oled2::settingsLoad(); CHECK(oled2::saved.bits == 3);
  // V64ai: a version 14 file: an SPI user keeps their SPI speed through the I2C speed row (10 MHz -> 3.2 MHz row ->
  // 10 MHz); an I2C user's index moves past the new 1.25 MHz entry (old 11 = 2 MHz -> 12 = 2 MHz).
  { const oled2::Settings keep = oled2::saved; const bool gp = oled2::gameplay;
    auto load14 = [&](const oled2::Settings& v) {
      File f = LittleFS.open(oled2::CFG_PATH, "w"); const uint8_t h[5] = {'O', '2', 14, (uint8_t)(gp ? 1 : 0), (uint8_t)sizeof v};
      f.write(h, 5); f.write((const uint8_t*)&v, sizeof v); f.close();
      oled2::saved = oled2::settingsDefault(); oled2::settings_loaded = false; oled2::settingsLoad(); };
    oled2::Settings v = keep; v.transport = oled2::T_SPI; v.spi_clock = oled2::SPI_CLOCK_DEFAULT; v.i2c_clock = 3; load14(v);
    CHECK(oled2::saved.i2c_clock == oled2::I2C_CLOCK_3200 && oled2::SPI_CLOCKS[oled2::saved.spi_clock] == 10000000UL);
    v = keep; v.transport = oled2::T_I2C; v.i2c_clock = 11; load14(v);
    CHECK(oled2::saved.i2c_clock == oled2::I2C_CLOCK_2000 && oled2::i2cClockHz(oled2::saved.i2c_clock) == 2000000UL);
    oled2::saved = keep; oled2::live = keep; CHECK(oled2::settingsSave()); }
  // V63eh: a version 2 file keeps its settings but the SPI speed (old clock list) starts at the default (10 MHz since V63fg);
  // V63ei: its plane time (us) becomes 10 us units.
  { oled2::Settings v2 = oled2::saved; v2.spi_clock = 4; v2.transport = oled2::T_SPI; v2.plane_t10 = 11500;   // 11500 us in the old units
    v2.scan_flip = 0;                                                            // V63en: padding in old files -> default
    v2.write_rev = 1; v2.release_page = 3;                                      // V63et: not in a 22-byte file
    File f = LittleFS.open(oled2::CFG_PATH, "w"); const bool gp = oled2::gameplay; const uint8_t h[5] = {'O', '2', 2, (uint8_t)(gp ? 1 : 0), oled2::SETTINGS_V5_SIZE};
    f.write(h, 5); f.write((const uint8_t*)&v2, oled2::SETTINGS_V5_SIZE); f.close();
    oled2::saved = oled2::settingsDefault(); oled2::settings_loaded = false; oled2::settingsLoad();
    CHECK(oled2::saved.bits == 3 && oled2::saved.transport == oled2::T_SPI && oled2::saved.spi_clock == oled2::SPI_CLOCK_DEFAULT && oled2::saved.plane_t10 == 1150 && oled2::saved.scan_flip == oled2::settingsDefault().scan_flip &&
          oled2::saved.write_rev == oled2::settingsDefault().write_rev && oled2::saved.release_page == oled2::settingsDefault().release_page);
    CHECK(oled2::SPI_CLOCKS[oled2::SPI_CLOCK_DEFAULT] == 10000000UL && oled2::gameplay == gp);   // V63fg: 10 MHz default
    { const oled2::Settings o = oldDefaults();   // V63fk: the fields a 22-byte file lacks back to what the rest expects
      oled2::saved.scan_flip = o.scan_flip; oled2::saved.write_rev = o.write_rev; oled2::saved.release_page = o.release_page;
      oled2::saved.disp_offset = o.disp_offset; oled2::saved.start_line = o.start_line; }
    oled2::saved.transport = oled2::T_I2C; oled2::saved.plane_t10 = 0; oled2::live = oled2::saved; CHECK(oled2::settingsSave()); }
  // V63ff: a version 7 file (V63ex..V63fe) keeps its SPI speed: old index 4 (2 MHz) -> the same 2 MHz in the new list.
  { oled2::Settings v7 = oled2::saved; v7.spi_clock = 4; v7.transport = oled2::T_SPI;
    v7.show_mask = 0x11;                                                        // V63fi: not in a 26-byte file
    File f = LittleFS.open(oled2::CFG_PATH, "w"); const uint8_t h[5] = {'O', '2', 7, (uint8_t)(oled2::gameplay ? 1 : 0), oled2::SETTINGS_V8_SIZE};
    f.write(h, 5); f.write((const uint8_t*)&v7, oled2::SETTINGS_V8_SIZE); f.close();
    oled2::saved = oled2::settingsDefault(); oled2::settings_loaded = false; oled2::settingsLoad();
    CHECK(oled2::saved.transport == oled2::T_SPI && oled2::spiClockHz(oled2::saved.spi_clock) == 2000000UL && oled2::saved.show_mask == 0xFF);
    oled2::saved.transport = oled2::T_I2C; oled2::saved.spi_clock = oled2::SPI_CLOCK_DEFAULT; oled2::live = oled2::saved; CHECK(oled2::settingsSave()); }
  // V63fi: Show plane is saved (version 9) and comes back for gameplay.
  { oled2::saved.show_mask = 0xF5; oled2::live = oled2::saved; CHECK(oled2::settingsSave());
    oled2::saved = oled2::settingsDefault(); oled2::settings_loaded = false; oled2::settingsLoad(); CHECK(oled2::saved.show_mask == 0xF5);
    oled2::saved.show_mask = 0xFF; oled2::live = oled2::saved; CHECK(oled2::settingsSave()); }

  // V63fl: a version 9 file (spare byte 0) loads with the 400 kHz I2C default; a session uses its I2C speed and the
  // menus get 400 kHz back afterwards.
  { oled2::Settings v9 = oled2::saved; v9.i2c_clock = 0;
    File f = LittleFS.open(oled2::CFG_PATH, "w"); const uint8_t h[5] = {'O', '2', 9, (uint8_t)(oled2::gameplay ? 1 : 0), oled2::SETTINGS_V10_SIZE};   // V63gs: 28 B files
    f.write(h, 5); f.write((const uint8_t*)&v9, oled2::SETTINGS_V10_SIZE); f.close();
    oled2::saved = oled2::settingsDefault(); oled2::settings_loaded = false; oled2::settingsLoad();
    CHECK(oled2::saved.i2c_clock == oled2::I2C_CLOCK_DEFAULT);
    oled2::Settings fast = oled2::saved; fast.i2c_clock = 8;
    CHECK(oled2::sessionBegin(fast, false) && oled.i2c_hz == 1000000UL);
    CHECK(Serial.out.find("[OLED2] I2C clock 1000 kHz") != std::string::npos);
    oled2::sessionEnd(); CHECK(oled.i2c_hz == 400000UL && !oled2::sessionActive());
    oled2::live = oled2::saved; CHECK(oled2::settingsSave()); }
  // V63hv: a version 11 file (one Mux high, then the spare byte) gives every plane that Mux high.
  { oled2::Settings v11 = oled2::saved; v11.mux_high[0] = 48; v11.mux_high[1] = 0;
    File f = LittleFS.open(oled2::CFG_PATH, "w"); const uint8_t h[5] = {'O', '2', 11, (uint8_t)(oled2::gameplay ? 1 : 0), oled2::SETTINGS_V11_SIZE};
    f.write(h, 5); f.write((const uint8_t*)&v11, oled2::SETTINGS_V11_SIZE); f.close();
    const oled2::Settings keep = oled2::saved;
    oled2::saved = oled2::settingsDefault(); oled2::settings_loaded = false; oled2::settingsLoad();
    CHECK(oled2::saved.mux_high[0] == 48 && oled2::saved.mux_high[1] == 48 && oled2::saved.mux_high[2] == 48 && oled2::saved.mux_high[3] == 48);
    oled2::saved = keep; oled2::live = oled2::saved; CHECK(oled2::settingsSave()); }
  // V63hv: a version 12 file (Mux high per plane, no nudges) keeps its Mux highs, nudges 0.
  { oled2::Settings v12 = oled2::saved; v12.mux_high[0] = 64; v12.mux_high[1] = 48; v12.offset_adj[1] = 5; v12.start_adj[2] = 7;
    File f = LittleFS.open(oled2::CFG_PATH, "w"); const uint8_t h[5] = {'O', '2', 12, (uint8_t)(oled2::gameplay ? 1 : 0), oled2::SETTINGS_V12_SIZE};
    f.write(h, 5); f.write((const uint8_t*)&v12, oled2::SETTINGS_V12_SIZE); f.close();
    const oled2::Settings keep = oled2::saved;
    oled2::saved = oled2::settingsDefault(); oled2::settings_loaded = false; oled2::settingsLoad();
    CHECK(oled2::saved.mux_high[0] == 64 && oled2::saved.mux_high[1] == 48 && oled2::saved.offset_adj[1] == 0 && oled2::saved.start_adj[2] == 0);
    oled2::saved = keep; oled2::live = oled2::saved; CHECK(oled2::settingsSave()); }
  // V63hv: a version 13 file (no per-plane time) keeps its nudges, every plane on "same".
  { oled2::Settings v13 = oled2::saved; v13.offset_adj[1] = 5; v13.plane_t10k[1] = 300;
    File f = LittleFS.open(oled2::CFG_PATH, "w"); const uint8_t h[5] = {'O', '2', 13, (uint8_t)(oled2::gameplay ? 1 : 0), oled2::SETTINGS_V13_SIZE};
    f.write(h, 5); f.write((const uint8_t*)&v13, oled2::SETTINGS_V13_SIZE); f.close();
    const oled2::Settings keep = oled2::saved;
    oled2::saved = oled2::settingsDefault(); oled2::settings_loaded = false; oled2::settingsLoad();
    CHECK(oled2::saved.offset_adj[1] == 5 && oled2::saved.plane_t10k[1] == oled2::PT_SAME && !oled2::planeTimeOwn(oled2::saved));
    // and a version 14 file keeps a plane's own time
    oled2::saved.plane_t10k[1] = 300; oled2::live = oled2::saved; CHECK(oled2::settingsSave());
    oled2::saved = oled2::settingsDefault(); oled2::settings_loaded = false; oled2::settingsLoad(); CHECK(oled2::saved.plane_t10k[1] == 300);
    oled2::saved = keep; oled2::live = oled2::saved; CHECK(oled2::settingsSave()); }
  // V63fk: the default (owner's) setup runs: Park with the HUD rows parked, pages from the bottom, release at page 4.
  { const oled2::Settings keep = oled2::saved;
    CHECK(oled2::sessionBegin(oled2::settingsDefault(), false) && oled2::cur.bits == 2 && oled2::cur.mux_sync == oled2::MUX_PARK);
    oled.ncmds = 0; const int d9 = oled.displays; oled2::present(); oled2::present();
    CHECK(oled.displays > d9 && sentCommand(0xA8, 0x0F));                       // parked at 16 rows
    oled2::sessionEnd(); oled2::saved = keep; }
  // Gameplay toggle (saved) and a session with the saved settings, ended by the first menu frame.
  selectRow(MENU_ITEM_OLED2_GAMEPLAY);
  CHECK(oled2::gameplay);
  { char b[24]; CHECK(strcmp(mvO2Gameplay(b, sizeof b), "ON 3b I2C") == 0); }
  oled2::gameplay = false; oled2::settings_loaded = false; oled2::settingsLoad(); CHECK(oled2::gameplay);
  CHECK(oled2::sessionBegin(oled2::saved, false) && oled2::cur.bits == 3 && !oled2::demoActive());
  { const int d5 = oled.displays; oledMenuPresent(); CHECK(oled.displays == d5 + 3 * 8); }   // 1-bit flush -> 3 planes, 8 pages each
  menu_dirty = true; renderMenuScreen();
  CHECK(!oled2::sessionActive() && oled_menu_canvas.pixels == oled.framebuffer());
  selectRow(MENU_ITEM_OLED2_GAMEPLAY); CHECK(!oled2::gameplay);

  // ---- V63ec: game demos ------------------------------------------------------------------------------------------
  {
    initTexturesAndPalette();
    const PlayerState p0 = player;
    CHECK(subchunk_pool == nullptr);
    selectRow(MENU_ITEM_OLED2_DEMO);
    oled2::g_demo.demo_row = oled2::R_DEMO;
    while (oled2::live.demo != oled2::D_GAME_LIVE) val(1);
    oled2::service();
    CHECK(oled2::g_demo.game_world && subchunk_pool != nullptr && active_pool_slots <= 24);
    CHECK(oled2::g_demo.game_renders >= 1);
    { bool seen[8] = {}; int kinds = 0; for (int y = 16; y < 64; ++y) for (int x = 0; x < 128; ++x) { const unsigned l = levelAt(x, y); if (!seen[l]) { seen[l] = true; ++kinds; } } CHECK(kinds >= 2); }
    { const uint32_t r0 = oled2::g_demo.game_renders, f0 = oled2::g_demo.demo_frame; const float y0 = player.yaw;
      oled2::service(); oled2::service();
      CHECK(oled2::g_demo.game_renders == r0 + 2 && oled2::g_demo.demo_frame == f0 + 2 && player.yaw != y0); }
    // Screenshot: a new spot, rendered once; HUD moves do not render again; a new bit depth does.
    val(1); oled2::service();
    CHECK(oled2::live.demo == oled2::D_GAME_SHOT && oled2::g_demo.game_world && oled2::g_demo.game_world_demo == oled2::D_GAME_SHOT);
    { const uint32_t r1 = oled2::g_demo.game_renders;
      oled2::service(); oled2::service(); row(1); oled2::service(); row(-1); oled2::service();
      CHECK(oled2::g_demo.game_renders == r1);
      oled2::g_demo.demo_row = oled2::R_BITS; val(1); oled2::service();
      CHECK(oled2::cur.bits == 4 || oled2::cur.bits == 3);
      CHECK(oled2::g_demo.game_renders > r1); oled2::g_demo.demo_row = oled2::R_DEMO; }
    // Another demo: the demo world is released and the player is back.
    val(1); oled2::service();
    CHECK(oled2::live.demo == oled2::D_CHECKER && !oled2::g_demo.game_world && subchunk_pool == nullptr);   // V63gp: Checker after Screenshot
    CHECK(player.x == p0.x && player.z == p0.z && player.yaw == p0.yaw);
    // Many random spots: every one loads (or falls back to the centre).
    { int ok = 0; for (uint32_t i = 0; i < 30; ++i) { oled2::g_demo.game_rng = i * 7919U + 1U; ok += oled2::gameWorldBegin(oled2::D_GAME_SHOT); oled2::gameWorldEnd(); }
      CHECK(ok == 30); CHECK(subchunk_pool == nullptr && player.x == p0.x); }
    // Failure (a world already in memory): the body says so, nothing is touched.
    static SubChunk fake[1]; subchunk_pool = fake;
    val(-1); val(-1); oled2::service();
    CHECK(oled2::live.demo == oled2::D_GAME_LIVE && !oled2::g_demo.game_world && oled2::g_demo.game_failed_demo == oled2::D_GAME_LIVE);
    CHECK(subchunk_pool == fake);
    { int lit = 0; for (int y = 28; y < 48; ++y) for (int x = 0; x < 128; ++x) lit += levelAt(x, y) != 0; CHECK(lit > 60); }
    subchunk_pool = nullptr;
    key(0, 0, true); key(0, 1, false); key(0, 0, true);                                // prompt, No
    CHECK(!oled2::demoActive() && !oled2::g_demo.game_world && subchunk_pool == nullptr);
  }

  // V63ej: held Left/Right auto-repeats (after 500 ms, then every 75 ms, events >= 90 ms apart); plane brightness
  // steps by 1 and speeds up while held (x1 for 7 repeats, then x4, then x16); rows that restart things do not repeat.
  // V63ia: Left/Right change the value in the demo (Right = +1, Left = -1).
  { auto tick = [](uint16_t mask, uint32_t ms) { ws_ctrl.key_mask = mask; g_mock_millis += ms; updateMenuInput(); };
    tick(0, 200);
    selectRow(MENU_ITEM_OLED2_DEMO); CHECK(oled2::demoActive());
    oled2::g_demo.demo_row = oled2::R_PLANE1; const int c0 = oled2::live.contrast[1];
    tick(1u << 3, 100); CHECK(oled2::live.contrast[1] == c0 + 1);                   // press: +1
    tick(1u << 3, 300); CHECK(oled2::live.contrast[1] == c0 + 1);                   // held 300 ms: no repeat yet
    for (int i = 0; i < 9; ++i) tick(1u << 3, 100);                                // 400..1200 ms: 8 repeats
    const int c1 = oled2::live.contrast[1]; CHECK(c1 == c0 + 1 + 7 * 1 + 1 * 4);   // repeats at 500..1200 ms: 7 x1, then x4
    tick(0, 100); tick(1u << 2, 100); CHECK(oled2::live.contrast[1] == c1 - 1);      // fresh press: 1 again
    tick(0, 100);
    oled2::g_demo.demo_row = oled2::R_BITS; const uint8_t b0 = oled2::live.bits;           // Bit depth: once per press
    tick(1u << 2, 100); const uint8_t b1 = oled2::live.bits; CHECK(b1 != b0);
    for (int i = 0; i < 12; ++i) tick(1u << 2, 100);
    CHECK(oled2::live.bits == b1);
    tick(0, 100);
    // V63ek Park on I2C: each plane is A8 3F + contrast, the plane, then A8 01 (parked until the next plane).
    oled2::g_demo.demo_row = oled2::R_MUX;
    for (int i = 0; i < 4 && oled2::live.mux_sync != oled2::MUX_PARK; ++i) val(1);
    CHECK(oled2::live.mux_sync == oled2::MUX_PARK && oled2::cur.mux_sync == oled2::MUX_PARK);
    { oled2::service(); oled.ncmds = 0; const int d6 = oled.displays; oled2::present();
      // V63ep/V63eq: with the C8h beam the head also resets the start line; the park is A8 01 alone. The default
      // 400 us hold is too short for the delayed start line, so none is sent.
      const int nb = oled2::cur.bits; CHECK(oled.displays == d6 + 8 * nb && oled.ncmds == nb * 7);
      CHECK(oled2::cur.scan_flip == 1 && oled.first_at[d6 & 255] == oled2::rev8(oled_menu_canvas.pixels[7 * 128]));   // V63en: sent mirrored
      for (int k = 0; k < nb && oled.ncmds == nb * 7; ++k) {
        const uint8_t* c = oled.cmds + k * 7;
        CHECK(c[0] == 0xA8 && c[1] == 0x3F && c[2] == 0x40 && c[3] == 0x81 && c[4] == oled2::cur.contrast[k] &&
              c[5] == 0xA8 && c[6] == 0x01);
      }
      // A 20 ms hold: before each plane (already parked) the start line 7Eh goes out, then full mux + line 0.
      oled2::cur.mux_hold_us = 20000; oled.ncmds = 0; oled2::present();
      CHECK(oled.ncmds == nb * 8);
      for (int k = 0; k < nb && oled.ncmds == nb * 8; ++k) {
        const uint8_t* c = oled.cmds + k * 8;
        CHECK(c[0] == 0x7E && c[1] == 0xA8 && c[2] == 0x3F && c[3] == 0x40 && c[6] == 0xA8 && c[7] == 0x01);
      }
      oled2::cur.mux_hold_us = oled2::live.mux_hold_us; }
    // V63es: Park+write on I2C: per plane the write first (no command before it once parked, apart from the start
    // line), then contrast + full mux + start line 0, then the park.
    { oled2::cur.mux_sync = oled2::MUX_PARKW; oled2::cur.scan_flip = 1; oled2::present();   // first round parks the panel
      oled.ncmds = 0; const int d8 = oled.displays; oled2::present();
      const int nb = oled2::cur.bits; CHECK(oled.displays == d8 + 8 * nb && oled.ncmds == nb * 8);
      for (int k = 0; k < nb && oled.ncmds == nb * 8; ++k) {
        const uint8_t* c = oled.cmds + k * 8;
        CHECK(c[0] == 0x7E && c[1] == 0x81 && c[2] == oled2::cur.contrast[k] && c[3] == 0xA8 && c[4] == 0x3F && c[5] == 0x40 &&
              c[6] == 0xA8 && c[7] == 0x01);
      }
      oled2::cur = oled2::live; }
    // V63gs: Mux high 48 with the owner's Park (Beam Up, offset 16, start 48, Mux low 16) on I2C: once parked, each
    // plane is A8 2F D3 00 40 + contrast, then the park with its own mapping, A8 0F D3 10 70.
    { oled2::cur.mux_sync = oled2::MUX_PARK; oled2::cur.scan_flip = 0; for (int k = 0; k < oled2::MAX_PLANES; ++k) oled2::cur.mux_high[k] = 48; oled2::cur.mux_low = 16;
      oled2::cur.disp_offset = 16; oled2::cur.start_line = 48; oled2::cur.mux_hold_us = 20000; oled2::cur.release_page = 0;
      oled2::present(); oled.ncmds = 0; oled2::present();
      const int nb = oled2::cur.bits; CHECK(oled.ncmds == nb * 12);
      for (int k = 0; k < nb && oled.ncmds == nb * 12; ++k) {
        const uint8_t* c = oled.cmds + k * 12;
        CHECK(c[0] == 0xA8 && c[1] == 0x2F && c[2] == 0xD3 && c[3] == 0 && c[4] == 0x40 && c[5] == 0x81 &&
              c[6] == oled2::cur.contrast[k] && c[7] == 0xA8 && c[8] == 0x0F && c[9] == 0xD3 && c[10] == 16 && c[11] == 0x70);
      }
      // Park+write: the unpark carries the same mapping after the contrast.
      oled2::cur.mux_sync = oled2::MUX_PARKW; oled2::cur.release_page = 8; oled2::present(); oled.ncmds = 0; oled2::present();
      CHECK(oled.ncmds == nb * 12);
      for (int k = 0; k < nb && oled.ncmds == nb * 12; ++k) {
        const uint8_t* c = oled.cmds + k * 12;
        CHECK(c[0] == 0x81 && c[1] == oled2::cur.contrast[k] && c[2] == 0xA8 && c[3] == 0x2F && c[4] == 0xD3 && c[5] == 0 &&
              c[6] == 0x40 && c[7] == 0xA8 && c[8] == 0x0F && c[9] == 0xD3 && c[10] == 16 && c[11] == 0x70);
      }
      // Mux sync Off: nothing per plane but the contrast (the setup holds A8 2F, D3 00, 40).
      oled2::cur.mux_sync = oled2::MUX_OFF; oled.ncmds = 0; oled2::present();
      CHECK(oled.ncmds == nb * 2 && oled.cmds[0] == 0x81);
      oled.ncmds = 0; oled2::sendSetup(); CHECK(sentCommand(0xA8, 0x2F) && sentCommand(0xD3, 0x00));
      // V63hv: plane 0 on all 64 rows (game + HUD), the others on 48. Park: plane 0 is A8 3F D3 10 70 + contrast, the
      // others A8 2F D3 00 40 + contrast, each then parked; Mux sync Off sends the same per plane without the park.
      oled2::cur.mux_high[0] = 64; oled2::cur.mux_sync = oled2::MUX_PARK; oled2::cur.release_page = 0;
      oled2::present(); oled.ncmds = 0; oled2::present();
      CHECK(oled.ncmds == nb * 12);
      for (int k = 0; k < nb && oled.ncmds == nb * 12; ++k) {
        const uint8_t* c = oled.cmds + k * 12;
        const uint8_t a8 = k ? 0x2F : 0x3F, d3 = k ? 0 : 16, sl = k ? 0x40 : 0x70;
        CHECK(c[0] == 0xA8 && c[1] == a8 && c[2] == 0xD3 && c[3] == d3 && c[4] == sl && c[5] == 0x81 &&
              c[6] == oled2::cur.contrast[k] && c[7] == 0xA8 && c[8] == 0x0F && c[9] == 0xD3 && c[10] == 16 && c[11] == 0x70);
      }
      oled2::cur.mux_sync = oled2::MUX_OFF; oled.ncmds = 0; oled2::present();
      CHECK(oled.ncmds == nb * 7);
      for (int k = 0; k < nb && oled.ncmds == nb * 7; ++k) {
        const uint8_t* c = oled.cmds + k * 7;
        CHECK(c[0] == 0xA8 && c[1] == (k ? 0x2F : 0x3F) && c[2] == 0xD3 && c[3] == (k ? 0 : 16) && c[4] == (k ? 0x40 : 0x70) && c[5] == 0x81);
      }
      oled.ncmds = 0; oled2::sendSetup(); CHECK(sentCommand(0xD3, 16) && !sentCommand(0xA8, 0x2F));   // plane 0's mapping
      oled2::cur = oled2::live; }
    // V63gs: the SPI stream slots for the same setup (host: buildStreams only, no SPI): head, unpark and the park hold
    // exactly those commands (no delayed transaction with Beam Up), and the 7-command slots fit at the fastest clock.
    { uint8_t* keep = oled2::stream_buf; static uint8_t sb[4096]; oled2::stream_buf = sb;
      const oled2::Settings back = oled2::cur;
      for (int k = 0; k < oled2::MAX_PLANES; ++k) oled2::cur.mux_high[k] = 48; oled2::cur.mux_low = 16; oled2::cur.scan_flip = 0; oled2::cur.disp_offset = 16; oled2::cur.start_line = 48;
      oled2::cur.mux_hold_us = 20000; oled2::cur.spi_clock = oled2::SPI_CLOCK_COUNT - 1;   // 80 MHz: the longest holds
      static uint8_t want[128]; const uint8_t addr = g_display.oled_addr;
      for (int mode = 0; mode < 2; ++mode) {
        oled2::cur.mux_sync = mode ? oled2::MUX_PARKW : oled2::MUX_PARK; oled2::cur.release_page = mode ? 8 : 0;
        CHECK(oled2::buildStreams());
        for (int k = 0; k < oled2::cur.bits; ++k) {
          const uint8_t* got = mode ? oled2::stream.unpark[k] : oled2::stream.head[k];
          const uint16_t gotLen = mode ? oled2::stream.unparkLen[k] : oled2::stream.headLen[k];
          const uint8_t hc[7] = {0xA8, 0x2F, 0xD3, 0x00, 0x40, 0x81, oled2::cur.contrast[k]};
          const uint8_t uc[7] = {0x81, oled2::cur.contrast[k], 0xA8, 0x2F, 0xD3, 0x00, 0x40};
          const uint16_t n = oled2::buildCommands(want, sizeof want, addr, mode ? uc : hc, 7);
          CHECK(n && gotLen == n && memcmp(got, want, n) == 0);
        }
        const uint8_t lc[5] = {0xA8, 0x0F, 0xD3, 16, 0x70}; const uint16_t n = oled2::buildCommands(want, sizeof want, addr, lc, 5);
        CHECK(n && oled2::stream.preLen == n && memcmp(oled2::stream.pre, want, n) == 0 && oled2::stream.midLen == 0);
      }
      oled2::cur = back; oled2::stream_buf = keep; }
    // V63et: I2C page by page: reversed order writes bands 56..0; a Park+write release at page 3 unparks after 3 bands.
    { oled2::cur.mux_sync = oled2::MUX_OFF; oled2::cur.write_rev = 1;
      const int d9 = oled.displays; oled2::present();
      bool ok = oled.displays == d9 + 8 * oled2::cur.bits;
      for (int j = 0; j < 8 && ok; ++j) ok = oled.disp_y[(d9 + j) & 255] == 56 - 8 * j && oled.disp_h[(d9 + j) & 255] == 8;
      CHECK(ok);
      oled2::cur.write_rev = oled2::WM_PAGES_FWD; const int dfw = oled.displays; oled2::present();   // V63ew: pages 0..7
      ok = oled.displays == dfw + 8 * oled2::cur.bits;
      for (int j = 0; j < 8 && ok; ++j) ok = oled.disp_y[(dfw + j) & 255] == 8 * j;
      CHECK(ok);
      oled2::cur.mux_sync = oled2::MUX_PARKW; oled2::cur.write_rev = oled2::WM_PAGES_FWD; oled2::cur.release_page = 3; oled2::present();
      oled.ncmds = 0; const int da = oled.displays; oled2::present();
      int at81 = -1; for (int i = 0; i < oled.ncmds; ++i) if (oled.cmds[i] == 0x81) { at81 = i; break; }
      CHECK(at81 >= 0 && oled.cmd_disp[at81] == da + 3 && oled.disp_y[(da + 3) & 255] == 24);
      // V63eu: Park with release 2: no command before the first page; the unpark after 2 bands; the park after the plane.
      oled2::cur.mux_sync = oled2::MUX_PARK; oled2::cur.release_page = 2; oled2::present();
      oled.ncmds = 0; const int db = oled.displays; oled2::present();
      at81 = -1; for (int i = 0; i < oled.ncmds; ++i) if (oled.cmds[i] == 0x81) { at81 = i; break; }
      CHECK(at81 >= 0 && oled.cmd_disp[at81] == db + 2 && oled.cmds[at81 + 2] == 0xA8 && oled.cmds[at81 + 3] == 0x3F);
      CHECK(oled.cmd_disp[0] == db + 2);                                   // nothing was sent before the first band
      oled2::cur = oled2::live; }
    // V63er: Show plane on I2C: a hidden plane is sent black outside the HUD pages, the drawing buffer comes back intact,
    // and the mask is not kept after the demo.
    { oled2::cur.scan_flip = 0; oled2::cur.mux_sync = oled2::MUX_OFF;
      uint8_t* fb = oled_menu_canvas.pixels; for (int i = 0; i < 1024; ++i) fb[i] = (uint8_t)(i * 7 + 1) | 1;
      static uint8_t before[1024]; memcpy(before, fb, 1024);
      oled2::cur.show_mask = 2; const int d7 = oled.displays; oled2::present();
      const bool page0Hud = oled2::hudPages() & 1;
      CHECK(oled.first_at[d7 & 255] == (page0Hud ? before[0] : 0));                 // plane 0 hidden
      CHECK(memcmp(fb, before, 1024) == 0);
      // V63fv: mirrored (C8h) too: pages go out one by one, the HUD pages are at the other end, buffer intact.
      oled2::cur.scan_flip = 1; oled2::cur.write_rev = oled2::WM_PAGES_FWD; const int d8 = oled.displays; oled2::present();
      CHECK(oled.displays >= d8 + 8);
      { const uint8_t hp0 = oled2::hudPages(); const bool mirroredPage0Hud = (hp0 & 0x80) != 0;
        CHECK(mirroredPage0Hud || oled.first_at[d8 & 255] == 0); }
      CHECK(memcmp(fb, before, 1024) == 0);
      oled2::cur = oled2::live; }
    // V63fy: I2C writes the HUD pages only when they changed (with plane 0); otherwise 6 game pages per plane.
    { oled2::test_hud_every_plane = false; oled2::cur.scan_flip = 0; oled2::cur.mux_sync = oled2::MUX_OFF; oled2::cur.write_rev = oled2::WM_PAGES_FWD;
      oled2::cur.show_mask = 0xFF;
      const int nb = oled2::cur.bits; const uint8_t hp = oled2::hudPages();
      oled2::hud_sent_valid = false; int d = oled.displays; oled2::present();
      CHECK(oled.displays == d + 8 + 6 * (nb - 1));
      d = oled.displays; oled2::present();                               // HUD unchanged: no HUD page at all
      bool noHud = oled.displays == d + 6 * nb;
      for (int i = d; i < oled.displays && noHud; ++i) noHud = !((hp >> (oled.disp_y[i & 255] / 8)) & 1);
      CHECK(noHud);
      const bool was = oled_menu_canvas.pixel(3, 3); oled_menu_canvas.setPixel(3, 3, !was);   // a HUD pixel changes
      d = oled.displays; oled2::present(); CHECK(oled.displays == d + 8 + 6 * (nb - 1));
      d = oled.displays; oled2::present(); CHECK(oled.displays == d + 6 * nb);
      oled_menu_canvas.setPixel(3, 3, was);
      oled2::test_hud_every_plane = true; oled2::cur = oled2::live; }
    // Sweep: every row, every mux mode, both write orders: step each value up and down and render (ASan build).
    for (uint8_t mm = 0; mm <= oled2::MUX_PARKW; ++mm)
      for (int wr = 0; wr <= 2; ++wr) {
        oled2::live.mux_sync = mm; oled2::live.write_rev = (uint8_t)wr; oled2::demoApply(oled2::CH_HEADS);   // 0..2
        for (int i = 0; i < 2 * oled2::R_COUNT; ++i) {
          row(1); oled2::service();
          if (oled2::g_demo.demo_row == oled2::R_TRANSPORT || oled2::g_demo.demo_row == oled2::R_RESET || oled2::g_demo.demo_row == oled2::R_DEMO) continue;
          val(1); oled2::service(); val(-1); oled2::service();
        }
      }
    oled2::live = oled2::saved; oled2::demoApply(oled2::CH_HEADS);
    key(0, 0, true); key(0, 1, false); key(0, 0, true);                              // prompt, No
    CHECK(!oled2::demoActive() && oled2::saved.show_mask == oled2::settingsDefault().show_mask);   // V63fi: "No" kept the saved mask
    CHECK(menuRowRepeats(MENU_ITEM_RENDER_FOV) && menuRowRepeats(MENU_ITEM_DISPLAY_BRIGHTNESS));
    CHECK(!menuRowRepeats(MENU_ITEM_OLED2_GAMEPLAY) && !menuRowRepeats(MENU_ITEM_OLED2_DEMO));
    CHECK(oled2::rowRepeats(oled2::R_PLANE0) && oled2::rowRepeats(oled2::R_PLANE_TIME) && !oled2::rowRepeats(oled2::R_TRANSPORT) &&
          !oled2::rowRepeats(oled2::R_DEMO) && !oled2::rowRepeats(oled2::R_RESET));
  }

  // V63el: every panel (re)init cleans the controller state and restores the library contrast.
  { oled.ncmds = 0; oled.bright = 33; oled.brightness_cfg = 127; CHECK(platformBeginSsd1306Menu());
    CHECK(oled.ncmds >= (int)SSD1306_CLEAN_LEN && oled.bright == 127);
    uint8_t want[SSD1306_CLEAN_LEN]; memcpy_P(want, SSD1306_CLEAN_CMDS, sizeof want);
    CHECK(memcmp(oled.cmds, want, sizeof want) == 0); }

  // V63fx: a canvas over game pages only: HUD-page writes are dropped, reads there are black, game rows land in place.
  { static uint8_t g[oled2::GAME_PLANE_BYTES + 2]; g[oled2::GAME_PLANE_BYTES] = 0xA5; g[oled2::GAME_PLANE_BYTES + 1] = 0x5A;
    for (int flip = 0; flip <= 1; ++flip) {
      OledMenuCanvas c; const uint8_t lo = flip ? 0 : 2;
      c.bindPages(g, flip != 0, lo, (uint8_t)(lo + oled2::GAME_PAGES - 1)); c.clear();
      c.fillRect(0, 0, 128, 64, true); c.setPixel(5, 3, true); c.drawTextClippedSmall(0, 1, "HUD TEXT", true, 128);
      CHECK(!c.pixel(5, 3) && !c.pixel(0, 15) && c.pixel(0, 16) && c.pixel(127, 63));
      bool allSet = true; for (unsigned i = 0; i < oled2::GAME_PLANE_BYTES; ++i) allSet &= g[i] == 0xFF; CHECK(allSet);
      CHECK(g[oled2::GAME_PLANE_BYTES] == 0xA5 && g[oled2::GAME_PLANE_BYTES + 1] == 0x5A);   // nothing past the 768 B
      c.clear(); CHECK(g[0] == 0 && g[oled2::GAME_PLANE_BYTES - 1] == 0 && g[oled2::GAME_PLANE_BYTES] == 0xA5);
    } }

  // V63fu: the pool leaves room for grey gameplay's buffers (they are allocated on the first gameplay frame).
  {
    CHECK(!oled2::sessionActive() && subchunk_pool == nullptr);
    const oled2::Settings keepSaved = oled2::saved; const bool keepGp = oled2::gameplay;
    const EngineConfig keepCfg = cfg; const uint32_t keepHeap = g_mock_free_heap;
    oled2::settings_loaded = true; cfg.play_mode = 0;
    oled2::saved = oled2::settingsDefault(); oled2::saved.transport = oled2::T_I2C; oled2::saved.show_mask = 0xFF;
    oled2::gameplay = false; CHECK(oled2::gameplayHeapReserve() == 0);
    oled2::gameplay = true; oled2::gameplay_failed = true;
    oled2::saved.bits = 2; CHECK(oled2::gameplayHeapReserve() == 1U * (oled2::GAME_PLANE_BYTES + 16U));   // V63fx: 768 B planes
    CHECK(!oled2::gameplay_failed);                                    // a world start is a fresh try
    oled2::saved.bits = 4; CHECK(oled2::gameplayHeapReserve() == 3U * (oled2::GAME_PLANE_BYTES + 16U));
    oled2::saved.show_mask = 0x01; CHECK(oled2::gameplayHeapReserve() == 3U * (oled2::GAME_PLANE_BYTES + 16U));   // V63fv: no hidden-plane scratch
    oled2::saved.show_mask = 0xFF; oled2::saved.bits = 2;
    cfg.play_mode = 1; CHECK(oled2::gameplayHeapReserve() == 0); cfg.play_mode = 0;          // server mode: no grey
    g_display.mode = DISPLAY_DUAL; CHECK(oled2::gameplayHeapReserve() == 0); g_display.mode = DISPLAY_OLED;
    // Auto pool: fewer slots with grey gameplay on, and the reserve is what it held back.
    cfg.max_pool_slots = 0; cfg.cols_xz = 5;
    g_mock_free_heap = (uint32_t)(POOL_ALLOCATION_FREE_HEAP_FLOOR_BYTES + 30U * sizeof(SubChunk) + 64U);
    oled2::gameplay = false; CHECK(resetPoolAndGrid()); const int plain = active_pool_slots; CHECK(pool_display_reserve == 0);
    releaseWorldMemoryAfterSave();
    oled2::gameplay = true; CHECK(resetPoolAndGrid()); const int grey = active_pool_slots;
    CHECK(pool_display_reserve == oled2::GAME_PLANE_BYTES + 16U);
    CHECK(grey < plain && (size_t)(plain - grey) * sizeof(SubChunk) >= pool_display_reserve - 64U);
    releaseWorldMemoryAfterSave();
    oled2::saved = keepSaved; oled2::gameplay = keepGp; oled2::gameplay_failed = false; cfg = keepCfg; g_mock_free_heap = keepHeap;
  }

  g_display.mode = DISPLAY_DUAL; CHECK(!oled2::sessionBegin(oled2::saved, true)); g_display.mode = DISPLAY_OLED;
  system("rm -rf /tmp/mock_fs_oled2");
  printf("[OLED2-MENU] %s (%d failed)\n", fails ? "FAIL" : "ok", fails);
  return fails ? 1 : 0;
}
