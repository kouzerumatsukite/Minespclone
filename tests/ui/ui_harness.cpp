// Host harness that compiles the REAL ESP8266 firmware headers (same include order as minespclone.ino)
// against mock Arduino/LittleFS/WiFi/web/display headers in tests/ui/mock.
#define ESP8266 1
#define MINESPCLONE_VERSION "VTEST"
#define ARDUINO_ARCH_ESP8266 1
#include "mock/Arduino.h"
#include "../../firmware/minespclone/src/minespclone_app.h"

// ---------------------------------------------------------------------------------------------
// Characterization test for the TFT menu: records what the CURRENT hard-coded menu code does, so a
// later table-driven refactor can be compared against it line by line.
//   ./ui_harness            -> prints the snapshot
//   ./ui_harness --check G  -> compares the snapshot with golden file G (exit 1 on difference)
// ---------------------------------------------------------------------------------------------
#include <string>
#include <vector>
#include <fstream>
#include <filesystem>
#include <sstream>
#include <sys/stat.h>

static std::string out;
static void P(const char* f, ...) __attribute__((format(printf, 1, 2)));
static void P(const char* f, ...) { char b[1024]; va_list a; va_start(a, f); vsnprintf(b, sizeof b, f, a); va_end(a); out += b; }
static std::string esc(const char* t) {
  std::string r; if (!t) return "<null>";
  for (const char* c = t; *c; ++c) { if (*c == '\033') r += "<ESC>"; else if (*c == '\n') r += "\\n"; else r += *c; }
  return r;
}
struct StateInfo { AppState s; const char* name; };
static const StateInfo kStates[] = {
  {STATE_MENU_MAIN, "MAIN"}, {STATE_MENU_PLAY, "PLAY"}, {STATE_MENU_NEW_WORLD, "NEW_WORLD"},
  {STATE_MENU_ENGINE, "ENGINE"}, {STATE_MENU_RENDER, "RENDER"}, {STATE_MENU_DISPLAY, "DISPLAY"}, {STATE_MENU_WIFI, "WIFI"},
  {STATE_MENU_LOG_SETTINGS, "LOG_SETTINGS"}, {STATE_MENU_LOG_FILES, "LOG_FILES"},
  {STATE_MENU_LOG_WIPE_CONFIRM, "LOG_WIPE_CONFIRM"}, {STATE_MENU_LOG_CATEGORIES, "LOG_CATEGORIES"},
  {STATE_MENU_LOG_STORAGE, "LOG_STORAGE"}, {STATE_MENU_LOG_TRIM_CONFIRM, "LOG_TRIM_CONFIRM"},
  {STATE_MENU_WIFI_MODE, "WIFI_MODE"},   // V63cg
  {STATE_MENU_OTHERS, "OTHERS"}, {STATE_MENU_EXPERIMENTAL, "EXPERIMENTAL"},   // V63ct
  {STATE_MENU_ERASE_CONFIRM, "ERASE_CONFIRM"},   // V63cu
  {STATE_MENU_LOG_CONVERT, "LOG_CONVERT"},       // V63gf
  {STATE_MENU_CHUNK_LOADING, "CHUNK_LOADING"},   // V64i
};
static const char* stateName(int s) { for (auto& k : kStates) if ((int)k.s == s) return k.name; return s == STATE_PLAYING ? "PLAYING" : s == STATE_SPLASH ? "SPLASH" : "?"; }

static EngineConfig g_cfg0; static ViewSelection g_view0; static uint8_t g_mode0, g_plane0, g_order0, g_features0; static uint32_t g_seed0;
static void resetWorld() {
  cfg = g_cfg0; renderer_mode = g_mode0; plane_width = g_plane0; worldSeed = g_seed0; g_log.limit_index = LOG_LIMIT_DEFAULT; g_log.limit_pending = 0xFF;
  view_selection = g_view0; stream_order_view = g_order0; res_features = g_features0;
  g_menu.show_log = false; g_menu.show_file_log = false; g_wifi_session.ui_page = 0; g_menu.history_scroll = 0;
  g_menu.show_mem_diag = false;   // V63ga
  logconv::cancel(); logconv::st = logconv::State{}; log_pick_mode = false;   // V63gf
  usbhost::end(); usb_host_enabled = false;   // V63gm: the Experimental row turns the host on
  menu_erase_level = 0;   // V63cu: the reset confirmation never carries over between snapshot actions
  g_log.px1_window_index = LOG_PX1_WINDOW_DEFAULT;   // V63dg
  g_log.px1_table_index = LOG_PX1_TABLE_DEFAULT;     // V63dh
  if (px1bench::running()) px1bench::cleanup(false);   // V63dk
  px1bench::st = px1bench::State{};
  g_mock_millis = 5000; g_mock_free_heap = 20000;
}
static void dumpCfg() {
  P("    cfg slot=%u mode=%u preset=%u cols=%u ground=%u water=%u pool=%u fov=%u steps=%u fog=%u cross=%u interlace=%u rmode=%u plane=%u unk=%u order=%u seed=%08lX\n",
    (unsigned)cfg.world_slot, (unsigned)cfg.play_mode, (unsigned)cfg.world_preset, (unsigned)cfg.cols_xz, (unsigned)cfg.base_ground,
    (unsigned)cfg.water_level, (unsigned)cfg.max_pool_slots, (unsigned)cfg.fov_pct, (unsigned)cfg.max_ray_steps, (unsigned)cfg.fog_enabled,
    (unsigned)cfg.show_crosshair, (unsigned)cfg.interlaced_lcd, (unsigned)renderer_mode, (unsigned)plane_width,
    (unsigned)unknown_fog, (unsigned)stream_order_view, (unsigned long)worldSeed);   // V64b: unk = Unknown chunks Fog; V64d: order = Load order View
}

static void snapshotItems(const char* label) {
  DeviceMenuItem items[8] = {}; char values[8][20] = {}; int count = 0;
  menuBuildItems(items, values, count);
  menuAssignTftDescriptions(items, count);   // renderMenuScreenTft() does the same right after building
  P("[%s] count=%d title=\"%s\"\n", label, count, esc(menuTitleForState()).c_str());
  for (int i = 0; i < count; ++i) {
    if (i >= menu_window_base + MENU_WINDOW) {
      menu_cursor = (int8_t)i;
      menuBuildItems(items, values, count);
      menuAssignTftDescriptions(items, count);
    }
    const MenuItemId id = menuTftItemIdForIndex(i);
    const int k = i - menu_window_base;
    P("  %d id=%d label=\"%s\" value=%s desc=\"%s\"\n", i, (int)id, esc(items[k].label).c_str(),
      items[k].value ? ("\"" + esc(items[k].value) + "\"").c_str() : "-", esc(items[k].tftDescription).c_str());
  }
}


#if MINESPCLONE_OLED_MENU_PREVIEW
// OLED view of the same shared menu table: description rows, marquee travel and a framebuffer hash per page/cursor.
static uint32_t fnv(const uint8_t* d, size_t n) { uint32_t h = 2166136261u; for (size_t i = 0; i < n; ++i) { h ^= d[i]; h *= 16777619u; } return h; }
static void oledSection() {
  P("\n## OLED view (shared descriptions, 2-row marquee)\n");
  for (auto& st : kStates) {
    if (st.s == STATE_MENU_WIFI) continue;
    resetWorld(); app_state = st.s; menu_cursor = 0; if (st.s == STATE_MENU_LOG_FILES) menuLogRefreshFiles();
    const int n = menuItemCountForState();
    for (int c = 0; c < (n > 0 ? n : 1); ++c) {
      menu_cursor = (int8_t)c; menu_dirty = true; g_mock_millis += 100000;   // new time base per frame
      renderOledMenuScreen();
      DeviceMenuItem items[8] = {}; char values[8][20] = {}; int count = 0;
      menuBuildItems(items, values, count); menuAssignTftDescriptions(items, count);
      char plain[160], r1[96], r2[96];
      menuPlainDescription(items[c - menu_window_base], plain, sizeof plain);   // V63ao: one description line with a marquee
      snprintf(r1, sizeof r1, "%s", plain); r2[0] = 0;
      const uint32_t h0 = fnv(oled_menu_canvas.pixels, OLED_MENU_FB_SIZE);
      const int maxT = oled_menu_marquee.maxT;
      oled_menu_marquee.t = maxT; menu_dirty = true; renderOledMenuScreen();
      const uint32_t h1 = fnv(oled_menu_canvas.pixels, OLED_MENU_FB_SIZE);
      P("[%s c%d] row1=\"%s\" (%dpx) row2=\"%s\" (%dpx) maxT=%d hash_start=%08X hash_end=%08X\n", st.name, c, r1,
        OledMenuCanvas::textWidthSmall(r1), r2, OledMenuCanvas::textWidthSmall(r2), maxT, (unsigned)h0, (unsigned)h1);
    }
  }
  // Marquee timeline on one long description (time is the mock clock).
  P("\n## Marquee timeline (RENDER page, cursor 3)\n");
  resetWorld(); app_state = STATE_MENU_RENDER; menu_cursor = 3; menu_dirty = true;
  g_mock_millis = 500000; renderOledMenuScreen();
  const uint32_t t0 = g_mock_millis; int redraws = 0;
  for (uint32_t dt = 0; dt <= 8000; dt += 10) {
    g_mock_millis = t0 + dt; menu_dirty = false; oledMenuAnimationTick(g_mock_millis);
    if (menu_dirty) ++redraws;
    if (dt % 500 == 0) P("  +%4ums phase=%d t=%d/%d\n", (unsigned)dt, (int)oled_menu_marquee.phase, oled_menu_marquee.t, oled_menu_marquee.maxT);
  }
  P("  redraws in 8000 ms: %d\n", redraws);

  // Full-screen log viewers on the OLED: saved sessions (select on a file) and the live log.
  P("\n## OLED log viewers\n");
  {
    resetWorld(); app_state = STATE_MENU_LOG_FILES;
    { std::ofstream(g_fs_root + "/logs/session_000003.txt") << "boot ok\nWiFi connected to a long network name here\n[CONFIG] error: bad value\nl4\nl5\nl6\nl7\nl8 and a very long line that wraps past 24 columns\n"; }
    // The mock Dir iterator lists nothing, so the list is filled by hand (newest first, as menuLogRefreshFiles does).
    g_menu.log_file_count = 3; strcpy(g_menu.log_files[0], "session_000003.txt"); strcpy(g_menu.log_files[1], "session_000002.txt"); strcpy(g_menu.log_files[2], "session_000001.txt");
    P("files=%u\n", (unsigned)g_menu.log_file_count);
    for (unsigned f = 0; f < g_menu.log_file_count; ++f) {
      app_state = STATE_MENU_LOG_FILES; g_menu.show_file_log = false; menu_cursor = (int8_t)f;
      handleMenuAction(0, 0, true);
      char lines[5][28]; bool al[5]; unsigned scroll = 0, maxOff = 0;
      menuLogFetchSavedWindow(5, lines, al, scroll, maxOff);
      P("[file %u] open=%d rows=%u maxOffset=%u view_rows=%u\n", f, (int)g_menu.show_file_log, g_menu.saved_log_total_rows, maxOff, menuLogViewRows());
      for (int r = 0; r < 5; ++r) P("    \"%s\"%s\n", lines[r], al[r] ? " ALERT" : "");
      menu_dirty = true; renderOledMenuScreen();
      P("    hash=%08X\n", (unsigned)fnv(oled_menu_canvas.pixels, OLED_MENU_FB_SIZE));
      handleMenuAction(-1, 0, false); P("    scroll after up=%u\n", g_menu.saved_log_scroll);
      handleMenuAction(-1, 0, false); handleMenuAction(-1, 0, false); P("    scroll after 3 ups=%u (max %u)\n", g_menu.saved_log_scroll, maxOff);
      g_menu.saved_log_scroll = 0; handleMenuAction(0, -1, false); P("    scroll after left (page)=%u\n", g_menu.saved_log_scroll);
      handleMenuAction(0, +1, false); P("    scroll after right (page)=%u\n", g_menu.saved_log_scroll);
      handleMenuAction(+1, 0, false); P("    scroll after down at 0=%u\n", g_menu.saved_log_scroll);
      handleMenuAction(0, 0, true); P("    after select: show_file_log=%d path=\"%s\"\n", (int)g_menu.show_file_log, g_menu.log_view_path);
    }
    app_state = STATE_MENU_LOG_SETTINGS; g_menu.show_log = false; menu_cursor = 0;
    handleMenuAction(0, 0, true);
    P("[live] show_log=%d\n", (int)g_menu.show_log);
    for (int i = 0; i < 12; ++i) platformLog("line %d\n", i);
    menu_dirty = true; renderOledMenuScreen();
    P("    live hash=%08X\n", (unsigned)fnv(oled_menu_canvas.pixels, OLED_MENU_FB_SIZE));
    handleMenuAction(0, 0, true); P("    after select: show_log=%d\n", (int)g_menu.show_log);
  }

  // Real call flow: renderMenuScreen() clears menu_dirty BEFORE renderOledMenuScreen(). The special screens (Wi-Fi
  // scan, live log, saved log) must still be drawn, not the plain menu page (bug seen on hardware, V63aq).
  P("\n## OLED special screens through renderMenuScreen\n");
  {
    resetWorld(); app_state = STATE_MENU_WIFI; g_wifi_session.ui_page = 1; g_wifi_ui.scan_state = 2; g_wifi_ui.scan_count = 2; g_wifi_ui.scan_cursor = 0;
    if (!g_wifi_ui.scan_ssids) g_wifi_ui.scan_ssids = (char (*)[32])malloc(12U * 32U);   // V63dt: allocated on scan results
    strcpy(g_wifi_ui.scan_ssids[0], "HomeNet"); strcpy(g_wifi_ui.scan_ssids[1], "Guest"); g_wifi_ui.scan_rssi[0] = -50; g_wifi_ui.scan_rssi[1] = -70; g_wifi_ui.scan_locked[0] = 1; g_wifi_ui.scan_locked[1] = 0;
    menu_dirty = true; g_menu.status_dirty = g_menu.console_dirty = false;
    renderMenuScreen();
    const uint32_t viaMenu = fnv(oled_menu_canvas.pixels, OLED_MENU_FB_SIZE);
    deviceOledScreens::ScanView v{g_wifi_ui.scan_state, g_wifi_ui.scan_count, g_wifi_ui.scan_cursor, g_wifi_ui.scan_ssids, g_wifi_ui.scan_rssi, g_wifi_ui.scan_locked, (unsigned)(millis() / 250U)};
    deviceOledScreens::renderScan(oled_menu_canvas, v);
    const uint32_t direct = fnv(oled_menu_canvas.pixels, OLED_MENU_FB_SIZE);
    P("wifi scan page via renderMenuScreen == direct scan render: %s\n", viaMenu == direct ? "yes" : "NO");
    g_wifi_session.ui_page = 0; menu_dirty = true; renderMenuScreen();
    P("wifi settings page differs from scan page: %s\n", fnv(oled_menu_canvas.pixels, OLED_MENU_FB_SIZE) != direct ? "yes" : "NO");
    resetWorld(); app_state = STATE_MENU_LOG_SETTINGS; g_menu.show_log = true; menu_dirty = true; g_menu.status_dirty = g_menu.console_dirty = false;
    renderMenuScreen(); const uint32_t live = fnv(oled_menu_canvas.pixels, OLED_MENU_FB_SIZE);
    g_menu.show_log = false; menu_dirty = true; renderMenuScreen();
    P("live log screen differs from the Log Settings page: %s\n", live != fnv(oled_menu_canvas.pixels, OLED_MENU_FB_SIZE) ? "yes" : "NO");
  }

  // Keyboard: shift (one-shot, double press = lock), the uppercase typing fix, and the SYM layer.
  P("\n## OLED keyboard shift behaviour\n");
  {
    resetWorld(); app_state = STATE_MENU_WIFI; g_wifi_session.ui_page = 2; g_wifi_session.password_input[0] = 0;
    g_wifi_ui.keyboard_upper = g_wifi_ui.keyboard_numbers = g_wifi_ui.keyboard_symbols = g_wifi_ui.keyboard_lock = false;
    // V63bw: keys are table entries; (2,0) = shift, (3,0) = ?123, (2,c) = third character row column c-1, else (row,col).
    auto press = [&](int r, int c) {
      const int i = (r == 2 && c == 0) ? kb::find(kb::SHIFT) : (r == 3 && c == 0) ? kb::find(kb::MODE)
                  : kb::findChar((uint8_t)r, (uint8_t)(r == 2 ? c - 1 : c));
      g_wifi_ui.keyboard_key = (uint8_t)i; wifiManagerKeyboardAction(); };
    auto state = [&](const char* what) { P("%-34s upper=%d lock=%d num=%d sym=%d text=\"%s\"\n", what, g_wifi_ui.keyboard_upper, g_wifi_ui.keyboard_lock, g_wifi_ui.keyboard_numbers, g_wifi_ui.keyboard_symbols, g_wifi_session.password_input); };
    press(2, 0); state("shift once"); press(0, 0); state("type q (row 1)"); press(0, 0); state("type q again (one-shot used up)");
    press(2, 0); press(2, 0); state("shift twice = caps lock"); press(1, 0); press(1, 1); press(2, 1); state("a s z (rows 2 and 3)");
    press(2, 0); state("shift third time = off"); press(0, 1); state("type w");
    press(3, 0); state("?123"); press(2, 0); state("shift on 123 = SYM one-shot"); press(0, 0); state("type one symbol (returns to 123)");
    press(2, 0); press(2, 0); state("shift twice on 123 -> SYM locked"); press(0, 0); press(0, 1); state("two symbols stay in SYM");
    press(2, 0); state("shift on locked SYM -> 123"); press(3, 0); state("abc");
    // pictures: shift icon states differ
    OledMenuCanvas& cv = oled_menu_canvas; uint32_t h[5];
    deviceOledScreens::KeyboardView kv{false, false, false, false, 0, "Net", "x"};
    deviceOledScreens::renderKeyboard(cv, kv); h[0] = fnv(cv.pixels, OLED_MENU_FB_SIZE);
    kv.upper = true; deviceOledScreens::renderKeyboard(cv, kv); h[1] = fnv(cv.pixels, OLED_MENU_FB_SIZE);
    kv.lock = true; deviceOledScreens::renderKeyboard(cv, kv); h[2] = fnv(cv.pixels, OLED_MENU_FB_SIZE);
    kv.upper = false; kv.lock = false; kv.symbols = true; deviceOledScreens::renderKeyboard(cv, kv); h[3] = fnv(cv.pixels, OLED_MENU_FB_SIZE);
    kv.lock = true; deviceOledScreens::renderKeyboard(cv, kv); h[4] = fnv(cv.pixels, OLED_MENU_FB_SIZE);
    bool distinct = true; for (int i = 0; i < 5; ++i) for (int j = i + 1; j < 5; ++j) if (h[i] == h[j]) distinct = false;
    P("five shift states render differently: %s\n", distinct ? "yes" : "NO");
  }

  // Serial [UI] trace: boot line, page changes, log viewers, setting and action lines.
  P("\n## UI trace (serial)\n");
  {
    resetWorld(); app_state = STATE_MENU_MAIN; g_menu.show_log = g_menu.show_file_log = false; menu_cursor = 0;
    Serial.out.clear();
    uiTrace();
    handleMenuAction(0, 0, true); uiTrace();                      // Main row 0: Play Game
    app_state = STATE_MENU_ENGINE; menu_cursor = (int8_t)menuRowOfItem(MENU_ITEM_ENGINE_REGION_CACHE); uiTrace();
    handleMenuAction(0, +1, false); uiTrace();                    // Region Cache +1
    app_state = STATE_MENU_LOG_SETTINGS; menu_cursor = 0; uiTrace();
    handleMenuAction(0, 0, true); uiTrace();                      // live log
    handleMenuAction(0, 0, true); uiTrace();
    app_state = STATE_MENU_WIFI; menu_cursor = (int8_t)menuRowOfItem(MENU_ITEM_WIFI_SCAN); uiTrace(); handleMenuAction(0, 0, true); uiTrace();   // Scan action
    app_state = STATE_PLAYING; uiTrace(); app_state = STATE_MENU_MAIN; uiTrace();
    std::string t = Serial.out; size_t pos = 0;
    while ((pos = t.find("[UI]", pos)) != std::string::npos) { size_t e = t.find('\n', pos); P("%s\n", t.substr(pos, e - pos).c_str()); pos = e == std::string::npos ? t.size() : e; }
  }
}
#endif

int main(int argc, char** argv) {
  const char* test_tmp = getenv("MINESPCLONE_TEST_TMP");
  const std::string root = std::string(test_tmp ? test_tmp : "/tmp") + "/mock_fs_ui"; g_fs_root = root;
  std::filesystem::remove_all(root);
  std::filesystem::create_directories(root + "/logs");
  { std::ofstream(root + "/logs/session_000001.txt") << "\n--- Minespclone session log ---\n[LOG] a\n"; }
  { std::ofstream(root + "/logs/session_000002.txt") << "second\n"; }
  LittleFS.begin();
  setDefaultConfig(); view_selection = viewFreshSelection(); viewApplyConfig();
  g_view0 = view_selection; g_order0 = stream_order_view; g_features0 = res_features;
  g_cfg0 = cfg; g_mode0 = DEVICE_DEFAULT_RENDERER; g_plane0 = DEVICE_PLANE_WIDTH; resetWorld(); g_seed0 = worldSeed = 0x1234ABCD; g_seed0 = worldSeed;

  P("# Menu characterization snapshot (display=%s, OLED_MENU_PREVIEW=%d)\n", displayModeName(), MINESPCLONE_OLED_MENU_PREVIEW);

#if MINESPCLONE_OLED_MENU_PREVIEW
  oledSection();
  if (argc >= 3 && std::string(argv[1]) == "--check") {
    std::ifstream g(argv[2]); std::stringstream ss; ss << g.rdbuf();
    if (ss.str() == out) { fprintf(stderr, "[UI-OLED] snapshot matches %s (%zu bytes)\n", argv[2], out.size()); return 0; }
    std::ofstream("/tmp/ui_snapshot_oled_actual.txt") << out;
    fprintf(stderr, "[UI-OLED] SNAPSHOT DIFFERS from %s; actual written to /tmp/ui_snapshot_oled_actual.txt\n", argv[2]);
    return 1;
  }
  fputs(out.c_str(), stdout); return 0;
#endif
  // ---- 1. item content per page, including runtime variants -----------------------------------
  P("\n## Items\n");
  for (auto& st : kStates) {
    if (st.s == STATE_MENU_WIFI) { /* WIFI items are built by the manager page code below */ }
    for (int variant = 0; variant < 2; ++variant) {
      resetWorld(); app_state = st.s; menu_cursor = 0;
      char tag[48];
      if (st.s == STATE_MENU_PLAY) { saved_world_exists = variant; snprintf(tag, sizeof tag, "PLAY saved_world_exists=%d", variant); }
      else if (st.s == STATE_MENU_RENDER) { renderer_mode = variant ? 3 : 2; cfg.fog_enabled = variant; snprintf(tag, sizeof tag, "RENDER renderer_mode=%d fog=%d", renderer_mode, variant); }
      else if (st.s == STATE_MENU_ENGINE) { cfg.max_pool_slots = variant ? 28 : 0; snprintf(tag, sizeof tag, "ENGINE pool=%u", (unsigned)cfg.max_pool_slots); }
      else if (st.s == STATE_MENU_LOG_FILES) { menuLogRefreshFiles(); if (variant) g_menu.log_file_count = 0; snprintf(tag, sizeof tag, "LOG_FILES files=%u", (unsigned)g_menu.log_file_count); }
      else { if (variant) continue; snprintf(tag, sizeof tag, "%s", st.name); }
      snapshotItems(tag);
    }
  }

  // ---- 2. navigation / actions: select and adjust on every cursor position --------------------
  P("\n## Actions (select = Enter, adj = Left/Right)\n");
  for (auto& st : kStates) {
    resetWorld(); app_state = st.s; menu_cursor = 0;
    if (st.s == STATE_MENU_LOG_FILES) menuLogRefreshFiles();
    int count = menuItemCountForState();
    for (int c = 0; c < count; ++c) {
      struct Act { const char* name; int nav, adj; bool sel; } acts[] = {{"select", 0, 0, true}, {"adj-", 0, -1, false}, {"adj+", 0, +1, false}};
      for (auto& a : acts) {
        resetWorld(); saved_world_exists = false; app_state = st.s; menu_cursor = (int8_t)c;
        if (st.s == STATE_MENU_LOG_FILES) menuLogRefreshFiles();
        if (st.s == STATE_MENU_LOG_SETTINGS) g_log.record_enabled = false;
        // These start a world (heavy engine work on host); they are recorded as skipped.
        if (a.sel && ((st.s == STATE_MENU_PLAY && c == 2) || (st.s == STATE_MENU_NEW_WORLD && menuTftItemIdForIndex(c) == MENU_ITEM_NEW_WORLD_START))) { P("[%s cursor %d %s] SKIPPED (starts a world)\n", st.name, c, a.name); continue; }
        if (st.s == STATE_MENU_LOG_WIPE_CONFIRM && c == 1 && a.sel) { /* wipes mock /logs; recreate afterwards */ }
        const size_t logBefore = Serial.out.size(); (void)logBefore;
        handleMenuAction(a.nav, a.adj, a.sel);
        P("[%s cursor %d %s] -> state=%s cursor=%d show_log=%d show_file_log=%d dirty=%d\n", st.name, c, a.name, stateName(app_state), (int)menu_cursor,
          (int)g_menu.show_log, (int)g_menu.show_file_log, (int)menu_dirty);
        if (g_menu.show_mem_diag) P("    mem_diag=1\n");   // V63ga
        if (a.adj || (st.s != STATE_MENU_MAIN)) dumpCfg();
        if (st.s == STATE_MENU_LOG_WIPE_CONFIRM && c == 1 && a.sel) { std::filesystem::create_directories(root + "/logs"); { std::ofstream(root + "/logs/session_000001.txt") << "x\n"; } }
      }
    }
  }
  // wrap-around of the cursor
  P("\n## Cursor wrap\n");
  for (auto& st : kStates) {
    resetWorld(); app_state = st.s; menu_cursor = 0; if (st.s == STATE_MENU_LOG_FILES) menuLogRefreshFiles();
    const int n = menuItemCountForState();
    handleMenuAction(-1, 0, false); const int up = menu_cursor;
    menu_cursor = (int8_t)(n - 1); handleMenuAction(+1, 0, false);
    P("[%s] count=%d up-from-0 -> %d, down-from-last -> %d\n", st.name, n, up, (int)menu_cursor);
  }

  // ---- 3. rendering smoke: draw every page and count lit pixels --------------------------------
  P("\n## Render smoke (pixels written to the mock LCD)\n");
  for (auto& st : kStates) {
    if (st.s == STATE_MENU_WIFI) continue;
    resetWorld(); app_state = st.s; menu_cursor = 0; menu_dirty = true; g_menu.status_dirty = true; g_menu.console_dirty = true;
    if (st.s == STATE_MENU_LOG_FILES) menuLogRefreshFiles();
    lcd.drawn = 0; memset(lcd.fb, 0, sizeof lcd.fb);
    renderMenuScreenTft();
    unsigned lit = 0; for (int i = 0; i < 128 * 128; ++i) lit += lcd.fb[i] != 0;
    P("[%s] lit_pixels>0=%s\n", st.name, lit > 200 ? "yes" : "NO");
  }

  if (argc >= 3 && std::string(argv[1]) == "--check") {
    std::ifstream g(argv[2]); std::stringstream ss; ss << g.rdbuf();
    if (ss.str() == out) { fprintf(stderr, "[UI] snapshot matches %s (%zu bytes)\n", argv[2], out.size()); return 0; }
    std::ofstream("/tmp/ui_snapshot_actual.txt") << out;
    fprintf(stderr, "[UI] SNAPSHOT DIFFERS from %s; actual written to /tmp/ui_snapshot_actual.txt\n", argv[2]);
    return 1;
  }
  fputs(out.c_str(), stdout);
  return 0;
}
