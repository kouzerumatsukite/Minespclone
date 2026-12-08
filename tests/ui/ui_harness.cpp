// Host harness that compiles the REAL ESP8266 firmware headers (same include order as minespclone.ino)
// against mock Arduino/LittleFS/WiFi/web/display headers in tests/ui/mock.
#define ESP8266 1
#define ARDUINO_ARCH_ESP8266 1
#include "mock/Arduino.h"
#include "../../firmware/minespclone/device_platform.h"
#include "../../firmware/minespclone/engine.h"
#include "../../firmware/minespclone/device_session.h"
#include "../../firmware/minespclone/device_ui.h"
#include "../../firmware/minespclone/device_app.h"
#include "../../firmware/minespclone/device_scheduler_diagnostics.h"

// ---------------------------------------------------------------------------------------------
// Characterization test for the TFT menu: records what the CURRENT hard-coded menu code does, so a
// later table-driven refactor can be compared against it line by line.
//   ./ui_harness            -> prints the snapshot
//   ./ui_harness --check G  -> compares the snapshot with golden file G (exit 1 on difference)
// ---------------------------------------------------------------------------------------------
#include <string>
#include <vector>
#include <fstream>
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
  {STATE_MENU_LOG_WIPE_CONFIRM, "LOG_WIPE_CONFIRM"},
};
static const char* stateName(int s) { for (auto& k : kStates) if ((int)k.s == s) return k.name; return s == STATE_PLAYING ? "PLAYING" : s == STATE_SPLASH ? "SPLASH" : "?"; }

static EngineConfig g_cfg0; static uint8_t g_mode0, g_plane0; static uint32_t g_seed0;
static void resetWorld() {
  cfg = g_cfg0; renderer_mode = g_mode0; plane_width = g_plane0; worldSeed = g_seed0;
  menu_show_log = false; menu_show_file_log = false; wifi_ui_page = 0; menu_history_scroll = 0;
  g_mock_millis = 5000; g_mock_free_heap = 20000;
}
static void dumpCfg() {
  P("    cfg slot=%u mode=%u preset=%u cols=%u ground=%u water=%u pool=%u fov=%u steps=%u fog=%u cross=%u interlace=%u rmode=%u plane=%u seed=%08lX\n",
    (unsigned)cfg.world_slot, (unsigned)cfg.play_mode, (unsigned)cfg.world_preset, (unsigned)cfg.cols_xz, (unsigned)cfg.base_ground,
    (unsigned)cfg.water_level, (unsigned)cfg.max_pool_slots, (unsigned)cfg.fov_pct, (unsigned)cfg.max_ray_steps, (unsigned)cfg.fog_enabled,
    (unsigned)cfg.show_crosshair, (unsigned)cfg.interlaced_lcd, (unsigned)renderer_mode, (unsigned)plane_width, (unsigned long)worldSeed);
}

static void snapshotItems(const char* label) {
  DeviceMenuItem items[8] = {}; char values[8][20] = {}; int count = 0;
  menuBuildItems(items, values, count);
  menuAssignTftDescriptions(items, count);   // renderMenuScreenTft() does the same right after building
  P("[%s] count=%d title=\"%s\"\n", label, count, esc(menuTitleForState()).c_str());
  for (int i = 0; i < count; ++i) {
    const MenuItemId id = menuTftItemIdForIndex(i);
    P("  %d id=%d label=\"%s\" value=%s desc=\"%s\"\n", i, (int)id, esc(items[i].label).c_str(),
      items[i].value ? ("\"" + esc(items[i].value) + "\"").c_str() : "-", esc(items[i].tftDescription).c_str());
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
      menuPlainDescription(items[c], plain, sizeof plain);   // V63ao: one description line with a marquee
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
    menu_log_file_count = 3; strcpy(menu_log_files[0], "session_000003.txt"); strcpy(menu_log_files[1], "session_000002.txt"); strcpy(menu_log_files[2], "session_000001.txt");
    P("files=%u\n", (unsigned)menu_log_file_count);
    for (unsigned f = 0; f < menu_log_file_count; ++f) {
      app_state = STATE_MENU_LOG_FILES; menu_show_file_log = false; menu_cursor = (int8_t)f;
      handleMenuAction(0, 0, true);
      char lines[5][28]; bool al[5]; unsigned scroll = 0, maxOff = 0;
      menuLogFetchSavedWindow(5, lines, al, scroll, maxOff);
      P("[file %u] open=%d rows=%u maxOffset=%u view_rows=%u\n", f, (int)menu_show_file_log, menu_saved_log_total_rows, maxOff, menuLogViewRows());
      for (int r = 0; r < 5; ++r) P("    \"%s\"%s\n", lines[r], al[r] ? " ALERT" : "");
      menu_dirty = true; renderOledMenuScreen();
      P("    hash=%08X\n", (unsigned)fnv(oled_menu_canvas.pixels, OLED_MENU_FB_SIZE));
      handleMenuAction(-1, 0, false); P("    scroll after up=%u\n", menu_saved_log_scroll);
      handleMenuAction(-1, 0, false); handleMenuAction(-1, 0, false); P("    scroll after 3 ups=%u (max %u)\n", menu_saved_log_scroll, maxOff);
      menu_saved_log_scroll = 0; handleMenuAction(0, -1, false); P("    scroll after left (page)=%u\n", menu_saved_log_scroll);
      handleMenuAction(0, +1, false); P("    scroll after right (page)=%u\n", menu_saved_log_scroll);
      handleMenuAction(+1, 0, false); P("    scroll after down at 0=%u\n", menu_saved_log_scroll);
      handleMenuAction(0, 0, true); P("    after select: show_file_log=%d path=\"%s\"\n", (int)menu_show_file_log, menu_log_view_path);
    }
    app_state = STATE_MENU_LOG_SETTINGS; menu_show_log = false; menu_cursor = 0;
    handleMenuAction(0, 0, true);
    P("[live] show_log=%d\n", (int)menu_show_log);
    for (int i = 0; i < 12; ++i) platformLog("line %d\n", i);
    menu_dirty = true; renderOledMenuScreen();
    P("    live hash=%08X\n", (unsigned)fnv(oled_menu_canvas.pixels, OLED_MENU_FB_SIZE));
    handleMenuAction(0, 0, true); P("    after select: show_log=%d\n", (int)menu_show_log);
  }
}
#endif

int main(int argc, char** argv) {
  const std::string root = "/tmp/mock_fs_ui"; g_fs_root = root;
  system(("rm -rf " + root + " && mkdir -p " + root + "/logs").c_str());
  { std::ofstream(root + "/logs/session_000001.txt") << "\n--- Minespclone session log ---\n[LOG] a\n"; }
  { std::ofstream(root + "/logs/session_000002.txt") << "second\n"; }
  LittleFS.begin();
  setDefaultConfig(); g_cfg0 = cfg; g_mode0 = renderer_mode; g_plane0 = plane_width; g_seed0 = worldSeed = 0x1234ABCD; g_seed0 = worldSeed;

  P("# Menu characterization snapshot (TFT build: MINESPCLONE_SSD1306_MENU=%d, OLED_MENU_PREVIEW=%d)\n", MINESPCLONE_SSD1306_MENU, MINESPCLONE_OLED_MENU_PREVIEW);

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
      else if (st.s == STATE_MENU_RENDER) { renderer_mode = variant ? 1 : 0; cfg.fog_enabled = variant; snprintf(tag, sizeof tag, "RENDER renderer_mode=%d fog=%d", variant ? 1 : 0, variant); }
      else if (st.s == STATE_MENU_ENGINE) { cfg.max_pool_slots = variant ? 28 : 0; snprintf(tag, sizeof tag, "ENGINE pool=%u", (unsigned)cfg.max_pool_slots); }
      else if (st.s == STATE_MENU_LOG_FILES) { menuLogRefreshFiles(); if (variant) menu_log_file_count = 0; snprintf(tag, sizeof tag, "LOG_FILES files=%u", (unsigned)menu_log_file_count); }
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
        if (st.s == STATE_MENU_LOG_SETTINGS) menu_log_record_enabled = false;
        // These start a world (heavy engine work on host); they are recorded as skipped.
        if (a.sel && ((st.s == STATE_MENU_PLAY && c == 2) || (st.s == STATE_MENU_NEW_WORLD && c == 5))) { P("[%s cursor %d %s] SKIPPED (starts a world)\n", st.name, c, a.name); continue; }
        if (st.s == STATE_MENU_LOG_WIPE_CONFIRM && c == 1 && a.sel) { /* wipes mock /logs; recreate afterwards */ }
        const size_t logBefore = Serial.out.size(); (void)logBefore;
        handleMenuAction(a.nav, a.adj, a.sel);
        P("[%s cursor %d %s] -> state=%s cursor=%d show_log=%d show_file_log=%d dirty=%d\n", st.name, c, a.name, stateName(app_state), (int)menu_cursor,
          (int)menu_show_log, (int)menu_show_file_log, (int)menu_dirty);
        if (a.adj || (st.s != STATE_MENU_MAIN)) dumpCfg();
        if (st.s == STATE_MENU_LOG_WIPE_CONFIRM && c == 1 && a.sel) { system(("mkdir -p " + root + "/logs").c_str()); { std::ofstream(root + "/logs/session_000001.txt") << "x\n"; } }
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
    resetWorld(); app_state = st.s; menu_cursor = 0; menu_dirty = true; menu_status_dirty = true; menu_console_dirty = true;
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
