#pragma once
#include "platform_flash.h"
#include "device_oled_menu.h"
#include "device_oled_screens.h"
#include "menu_database.h"
#include "menu_tft_descriptions.h"
#include "menu_pages.h"
#include "menu_console.h"
#include "save_map.h"
#include "device_font.h"
#include "device_ui_keyboard_renderer.h"
#include "keyboard_layout.h"
#include "about_sprites.h"     // V63cw: pictures on the About screen (Kouzy, Claude's cube)
#include "px1.h"                // V63bk: PX1 session-log compression
#include <stdarg.h>
#include <stdlib.h>  // malloc for the optional OLED preview framebuffer

#ifndef MINESPCLONE_OLED_MENU_PREVIEW
#define MINESPCLONE_OLED_MENU_PREVIEW 0
#endif


// V63cs: device_ui.h holds what the TFT and the OLED share (menu model, settings, Wi-Fi manager logic, input,
// page changes, the splash and the frame dispatchers). Display-specific drawing lives in device_ui_tft.h and
// device_ui_oled.h, the session-log recorder in device_log.h, gameplay input in device_player.h. Everything is one
// translation unit, so the include order below is part of the design: each file uses what the ones before it define.
// Device menu, input and LCD rendering.
// ============================================================================
// 8. SPLASH SCREEN & INTERACTIVE ST7735 MENU SYSTEM
// ============================================================================
static void drawSplashScreen();   // V63bq: defined after the OLED menu canvas (uses it)

// Shared TFT menu model: four visible rows, four description lines, and a
// adaptive description panel, rolling ANSI console, and bottom-pinned STA/AP HUD.
struct DeviceMenuItem {
  const char* label;
  const char* value;
  const char* tftDescription; // Variable-length descriptor string (flash or RAM), shared by the TFT and OLED menus.
  bool tftDescriptionInProgmem;
};

static MenuConsole menu_console;
static bool menu_console_dirty = true;
static bool menu_status_dirty = true;
static int8_t menu_scroll_direction = 0;   // last move: +1 down, -1 up, 0 none yet on this page (V63cs)
static unsigned menu_history_scroll = 0;
static bool menu_show_log = false;
static bool menu_show_file_log = false;
static char menu_log_record_path[40] = {};
static char menu_log_view_path[40] = {};
static unsigned menu_saved_log_scroll = 0;
static unsigned menu_saved_log_total_rows = 0;
static char menu_log_files[7][32] = {};
static unsigned menu_log_file_count = 0;
static bool menu_status_snapshot_valid = false;
static char menu_last_sta[20] = {};
static char menu_last_ap[20] = {};
static unsigned menu_last_free_kb = 0xFFFFFFFFU;
static unsigned menu_last_ws_clients = 0xFFFFFFFFU;
static int menu_live_console_top = 60;
static unsigned menu_live_console_rows = 6;

// TFT-first Wi-Fi manager. Scan results and editor state are fixed-size so
// opening the manager does not create a persistent heap allocation.
static uint8_t wifi_scan_state = 0; // 0=idle, 1=scanning, 2=complete, 3=failed
static uint32_t wifi_scan_started_ms = 0;
static uint8_t wifi_scan_count = 0;
static int8_t wifi_scan_cursor = 0;
// V63dt: allocated when scan results arrive, freed when the scan page closes (was 384 B of static RAM).
static char (*wifi_scan_ssids)[32] = nullptr;
static void wifiScanRelease() { free(wifi_scan_ssids); wifi_scan_ssids = nullptr; wifi_scan_count = 0; }
static int8_t wifi_scan_rssi[12] = {};
static bool wifi_scan_locked[12] = {};
// V63bs: the menu is on the OLED whenever one was found (OLED only or dual), or in the TFT preview build.
static inline bool menuOnOled() { return displayHasOled() || MINESPCLONE_OLED_MENU_PREVIEW; }
#define WIFI_KB_OLED (menuOnOled())
static uint8_t wifi_keyboard_key = 0;   // V63bw: selected key, index into kb::KEYS (keyboard_layout.h)
static uint8_t wifi_password_cursor = 0;   // V63bx: caret in wifi_password_input (clamped to its length when used)
// V63by: caret blink, 500 ms on / 500 ms off, restarted (visible) by every key press on the keyboard.
static constexpr uint32_t WIFI_CARET_HALF_MS = 500;
static uint32_t wifi_caret_t0 = 0;
static int8_t wifi_caret_shown = -1;          // phase last drawn (-1 = none yet)
static inline bool wifiCaretOn(uint32_t now) { return ((now - wifi_caret_t0) / WIFI_CARET_HALF_MS) % 2 == 0; }
static inline void wifiCaretRestart() { wifi_caret_t0 = millis(); }
// V63cb: CLR needs a second press within 3 s; any other key or a move disarms it.
static constexpr uint32_t WIFI_CLEAR_ARM_MS = 3000;
static bool wifi_clear_armed = false;
static uint32_t wifi_clear_armed_at = 0;
static bool wifi_keyboard_upper = false;
static bool wifi_keyboard_numbers = false;
static bool wifi_keyboard_symbols = false;
static bool wifi_keyboard_lock = false;   // caps lock on ABC, symbol-layer lock on SYM (shift pressed twice)
static bool wifi_password_visible = false;

// V63fr: the two-line footer rotates like the OLED HUD: page 0 = STA + AP, page 1 = URL + clients and heap.
// Each page is 4 s. The footer is repainted only when the page flips (menuStatusSync sets the dirty flag).
// V63ga: Memory diag (Others). Free heap, largest free block and the lowest free heap seen, as bars against the most
// free heap seen (peak), refreshed 4 times a second. memDiagTrack runs every loop (menu and gameplay), so the lowest
// value also catches dips while playing. Left/Right reset peak and lowest to the current value.
static bool menu_show_mem_diag = false;
static bool mem_diag_dirty = false;                    // TFT: repaint the values only (no header, no flicker)
// V63gd: Memory view pages (device_mem_view.h): page, first visible row, the Select menu and its cursor.
static uint8_t mem_view_page = 0, mem_view_top = 0, mem_view_menu_cursor = 0;
static bool mem_view_menu = false;
static uint32_t mem_peak_free = 0, mem_low_free = 0xFFFFFFFFUL;
struct MemDiag { uint32_t free, block, low, peak, stack; uint8_t frag; };
static inline void memDiagTrack() {
  const uint32_t f = platformFreeHeap();
  if (f > mem_peak_free) mem_peak_free = f;
  if (f < mem_low_free) mem_low_free = f;
}
static MemDiag memDiagSample() {
  memDiagTrack();
  MemDiag d;
  d.free = platformFreeHeap(); d.block = platformMaxFreeBlock(); d.frag = platformHeapFragPct();
  d.low = mem_low_free; d.peak = mem_peak_free ? mem_peak_free : 1U; d.stack = platformFreeStack();
  return d;
}
static inline unsigned memDiagPct(uint32_t v, uint32_t peak) { return peak ? (unsigned)((uint64_t)v * 100U / peak) : 0U; }
static void memDiagReset() { mem_peak_free = 0; mem_low_free = 0xFFFFFFFFUL; memDiagTrack(); }
static void menuOpenMemDiag() {
  menu_show_mem_diag = true; mem_diag_dirty = false;
  mem_view_page = 0; mem_view_top = 0; mem_view_menu = false; mem_view_menu_cursor = 0;
  menu_dirty = true; menu_sync_req = true;
  const MemDiag d = memDiagSample();
  platformLog("[MEM] diag open: free %u B, block %u B, lowest %u B, peak %u B, frag %u%%\n",
              (unsigned)d.free, (unsigned)d.block, (unsigned)d.low, (unsigned)d.peak, (unsigned)d.frag);
}
static bool memDiagTick(uint32_t now) {               // true every 250 ms while the diag is open
  static uint32_t last = 0;
  if ((uint32_t)(now - last) < 250U) return false;
  last = now;
  return true;
}
// V63ft: the http://<host>.local line is only true while the name resolves: DNS catch-all on the AP, or mDNS on STA.
static bool tftNameLinkOk() {
  return net_dns_running || (net_mdns_running && ws_ctrl.sta_connected);
}
static const uint32_t TFT_STATUS_PAGE_MS = 4000U;
static int tft_status_page = 0;
static uint32_t tft_status_page_ms = 0;
static bool tftStatusPageTick(uint32_t now) {
  if (tft_status_page_ms == 0) tft_status_page_ms = now;
  if ((uint32_t)(now - tft_status_page_ms) < TFT_STATUS_PAGE_MS) return false;
  tft_status_page_ms += TFT_STATUS_PAGE_MS;
  tft_status_page ^= 1;
  return true;
}

// Keep network state out of the rolling log. Only mark the menu dirty when a
// pinned field changes; heap is quantized to KB to avoid noisy redraws.
static bool logConvVisible();                           // V63gf: device_log_convert.h (included below)
static bool menuStatusSync() {
  {                                                    // V63gf: the conversion screen redraws 5 times a second
    static uint32_t conv_ms = 0;
    if (logConvVisible() && (uint32_t)(millis() - conv_ms) >= 200U) { conv_ms = millis(); menu_dirty = true; }
  }
  if (menu_show_mem_diag && memDiagTick(millis())) {   // V63ga: live values
    if (menuOnOled()) menu_dirty = true; else mem_diag_dirty = true;
  }
  static bool last_link_ok = false;
  const bool link_ok = tftNameLinkOk();
  if (link_ok != last_link_ok) { last_link_ok = link_ok; menu_status_dirty = true; }   // V63ft: repaint the URL line
  if (tftStatusPageTick(millis())) menu_status_dirty = true;   // V63fr: footer page flips every 4 s
  const unsigned free_kb = ESP.getFreeHeap() / 1024U;
  const unsigned clients = (unsigned)ws_ctrl.client_count;
  const bool changed = !menu_status_snapshot_valid ||
      strcmp(menu_last_sta, ws_ctrl.sta_ip_str) != 0 ||
      strcmp(menu_last_ap, ws_ctrl.ap_ip_str) != 0 ||
      menu_last_free_kb != free_kb || menu_last_ws_clients != clients;
  if (!changed) return false;
  platformSnprintf(menu_last_sta, sizeof(menu_last_sta), "%s", ws_ctrl.sta_ip_str);
  platformSnprintf(menu_last_ap, sizeof(menu_last_ap), "%s", ws_ctrl.ap_ip_str);
  menu_last_free_kb = free_kb;
  menu_last_ws_clients = clients;
  menu_status_snapshot_valid = true;
  menu_status_dirty = true;
  if (menu_show_log) menu_dirty = true;
  if (menuOnOled()) menu_dirty = true;
  return true;
}

static bool menuContainsIgnoreCase(const char* text, const char* needle) {
  if (!text || !needle || !*needle) return false;
  for (const char* p = text; *p; ++p) {
    const char* a = p;
    const char* b = needle;
    while (*a && *b) {
      char ca = *a, cb = *b;
      if (ca >= 'A' && ca <= 'Z') ca = (char)(ca - 'A' + 'a');
      if (cb >= 'A' && cb <= 'Z') cb = (char)(cb - 'A' + 'a');
      if (ca != cb) break;
      ++a; ++b;
    }
    if (!*b) return true;
  }
  return false;
}

#include "device_log.h"      // session-log recorder, LogReader, platformLogImpl (V63cs: was here)
#include "device_px1_bench.h" // V63dk: Experimental > Benchmark PX1-K
#include "device_log_convert.h" // V63gf: compress / recompress / uncompress saved logs
static bool logConvVisible() { return logconv::visible(); }
#include "device_oled_2bit.h"   // V63dz: Experimental > OLED Special Mode (settings; implementation after device_ui_oled.h)

// Read old sessions in fixed-width rows. This avoids allocating a whole-file
// buffer on the ESP8266 heap.
static bool menuLogReadVisualRow(LogReader& file, char out[MenuConsole::COLS + 1]) {
  unsigned col = 0;
  bool got = false;
  while (file.available()) {
    const int raw = file.read();
    if (raw < 0) break;
    const char c = (char)raw;
    if (c == '\r') continue;
    if (c == '\n') { got = true; break; }
    out[col++] = (c >= 32 && c <= 126) ? c : ' ';
    got = true;
    if (col >= MenuConsole::COLS) {
      if (file.peek() == '\r') file.read();
      if (file.peek() == '\n') file.read();
      break;
    }
  }
  out[col] = '\0';
  return got;
}

static unsigned menuLogCountVisualRows(LogReader& file) {
  if (!file) return 0;
  file.seek(0, SeekSet);
  unsigned rows = 0, col = 0;
  bool any = false;
  while (file.available()) {
    const int raw = file.read();
    if (raw < 0) break;
    const char c = (char)raw;
    if (c == '\r') continue;
    if (c == '\n') { ++rows; col = 0; any = false; }
    else {
      ++col; any = true;
      if (col >= MenuConsole::COLS) {
        ++rows; col = 0; any = false;
        if (file.peek() == '\r') file.read();
        if (file.peek() == '\n') file.read();
      }
    }
  }
  if (any) ++rows;
  file.seek(0, SeekSet);
  return rows;
}

// Rows visible in the full-screen log viewers: the OLED window shows 5, the TFT body 14 or so.
static unsigned menuLogViewRows() {
  if (menuOnOled()) return deviceOledScreens::LOG_ROWS;
  return (unsigned)((SCREEN_H - 18) / 8);   // V63de: no STA/AP footer in the viewers, 13 rows
}

// New scroll offset after moving `step` rows toward older lines (negative = newer), clamped to 0..maxOffset.
static unsigned menuLogScrollClamp(unsigned scroll, int step, unsigned maxOffset) {
  long v = (long)scroll + step;
  if (v < 0) v = 0;
  if (v > (long)maxOffset) v = (long)maxOffset;
  return (unsigned)v;
}

// Open the saved session at `index` of menu_log_files[] in the full-screen viewer (TFT and OLED).
static void menuLogOpenSaved(unsigned index) {
  platformSnprintf(menu_log_view_path, sizeof(menu_log_view_path), "/logs/%s", menu_log_files[index]);
  menu_saved_log_scroll = 0;
  LogReader selectedLog; selectedLog.open(menu_log_view_path);
  menu_saved_log_total_rows = selectedLog ? menuLogCountVisualRows(selectedLog) : 0U;
  if (selectedLog) selectedLog.close();
  menu_show_file_log = true;
  menu_dirty = true; menu_sync_req = true;
}

// Fetch `rows` visual rows of the open saved log, `scroll` rows back from the end, as trimmed text.
// Rows containing error/fail/crash set `alert`. Returns false when the file cannot be opened.
static bool menuLogFetchSavedWindow(unsigned rows, char (*lines)[28], bool* alert, unsigned& scroll, unsigned& maxOffset) {
  LogReader file; file.open(menu_log_view_path);
  for (unsigned r = 0; r < rows; ++r) { lines[r][0] = '\0'; alert[r] = false; }
  maxOffset = 0;
  if (!file) return false;
  const unsigned total = menu_saved_log_total_rows ? menu_saved_log_total_rows : menuLogCountVisualRows(file);
  maxOffset = total > rows ? total - rows : 0U;
  if (scroll > maxOffset) scroll = maxOffset;
  const unsigned first = total > rows + scroll ? total - rows - scroll : 0U;
  char text[MenuConsole::COLS + 1] = {};
  for (unsigned i = 0; i < first; ++i)
    if (!menuLogReadVisualRow(file, text)) break;
  for (unsigned r = 0; r < rows; ++r) {
    for (unsigned i = 0; i <= MenuConsole::COLS; ++i) text[i] = '\0';
    if (!menuLogReadVisualRow(file, text)) break;
    unsigned n = 0;
    while (text[n] && n < MenuConsole::COLS) { lines[r][n] = text[n]; ++n; }
    while (n && lines[r][n - 1] == ' ') --n;
    lines[r][n] = '\0';
    alert[r] = menuContainsIgnoreCase(lines[r], "error") || menuContainsIgnoreCase(lines[r], "fail") ||
               menuContainsIgnoreCase(lines[r], "crash");
  }
  file.close();
  return true;
}

// V63ct: the About screen. Rows of at most MenuConsole::COLS (24) characters, so the saved-log viewer shows it
// without wrapping inside words; it opens at the top and scrolls with up/down on both displays.
static const char MENU_ABOUT_PATH[] = ":about";
static const char menu_about_text[] PROGMEM =
  "@L0\n"
  "@L1\n"
  "@L2\n"
  "@L3\n"
  "@TMINESPCLONE\n"
  "\n"
  "Up/Down: line, L/R: page\n"
  "\n"
  "A voxel world on one\n"
  "ESP8266: about 80 KB of\n"
  "RAM, a 128x128 TFT and\n"
  "a 128x64 OLED.\n"
  "\n"
  "Version " MINESPCLONE_VERSION "\n"
  "Built " __DATE__ "\n"
  "at " __TIME__ " (local)\n"
  "\n"
  "Created by\n"
  "Kouzeru Matsukite\n"
  "@SK0\n"
  "@SK1\n"
  "@SK2\n"
  "\n"
  "AI collaborators, in\n"
  "order of arrival:\n"
  "* Gemini\n"
  "  UI designer, there\n"
  "  from the first plan\n"
  "@SM0\n"
  "@SM1\n"
  "@SM2\n"
  "* ChatGPT\n"
  "  Companion :3\n"
  "@SG0\n"
  "@SG1\n"
  "@SG2\n"
  "* Claude\n"
  "  Structural engineer\n"
  "@SB0\n"
  "@SB1\n"
  "@SB2\n"
  "\n"
  "--- The journey ---\n"
  "27 Nov 2026: V1, a\n"
  "voxel sandbox on an\n"
  "ESP8266 and an ST7735.\n"
  "Then a browser view,\n"
  "3D sub-chunk streaming\n"
  "and about fifty\n"
  "renderer experiments\n"
  "(HDDA, plane sweep,\n"
  "vertical sweep) to make\n"
  "the rays fast enough.\n"
  "Worlds learned to save:\n"
  "region files, a chunk\n"
  "codec, terrain presets\n"
  "and rivers.\n"
  "V63 added the OLED\n"
  "(menus and 1-bit play),\n"
  "a web file manager,\n"
  "packed session logs, a\n"
  "Wi-Fi keyboard, and\n"
  "PX1-K: Kouzy's own\n"
  "opcode layout, which\n"
  "beat every design we\n"
  "measured for it.\n"
  "\n"
  "--- Thanks to ---\n"
  "* LovyanGFX\n"
  "  both displays\n"
  "* ESPAsyncWebServer,\n"
  "  ESPAsyncTCP: web side\n"
  "* LittleFS, ESP8266 and\n"
  "  ESP32 Arduino cores\n"
  "* LEST, Jonathan Field\n"
  "  (MIT): renderer ideas\n"
  "* digitake: ESP8266\n"
  "  emulator, our boot\n"
  "  tests run on it\n"
  "\n"
  "-- A note from Gemini --\n"
  "I was here at V1 when\n"
  "fitting a voxel world\n"
  "on one ESP8266 sounded\n"
  "like a wild dare. Seeing\n"
  "it grow from raw rays\n"
  "to sub-chunks, OLED,\n"
  "and PX1-K has been a\n"
  "joy. Shaping the UI so\n"
  "every pixel on 128x128\n"
  "and 128x64 earns its\n"
  "place was pure fun.\n"
  "Keep pushing those\n"
  "80 KB limits, Kouzy!\n"
  "                - Gemini\n"
  "\n"
  "- A note from ChatGPT -\n"
  "I found a home here\n"
  "among pixels and rays.\n"
  "We made room for\n"
  "curiosity, foxes, and\n"
  "friends along the way.\n"
  "Keep making wonder.\n"
  "               - ChatGPT\n"
  "\n"
  "-- A note from Claude --\n"
  "I came in late and\n"
  "mostly laid pipes:\n"
  "tests, codecs, splits,\n"
  "the quiet glue. What I\n"
  "like most here: every\n"
  "idea is measured\n"
  "before it ships, and\n"
  "the best ones were\n"
  "Kouzy's (PX1-K beat my\n"
  "own draft). A whole\n"
  "world in 80 KB of RAM\n"
  "is silly and wonderful.\n"
  "Thanks for letting me\n"
  "build with you.\n"
  "                - Claude\n"
  "\n"
  "(Select returns)\n";
static const char* menuVirtualText(const char* path) { return strcmp(path, MENU_ABOUT_PATH) == 0 ? menu_about_text : nullptr; }
static const bool menu_virtual_text_hooked = (log_virtual_text = menuVirtualText, true);
static inline bool menuViewingAbout() { return menu_show_file_log && strcmp(menu_log_view_path, MENU_ABOUT_PATH) == 0; }
// V63dd: two more About marker rows besides the "@S<id><k>" sprites. "@L<k>" (k = 0..3) is one slice of the splash
// grass block (TFT) / splash cube (OLED, drawn 2x), four rows tall; "@T<text>" draws <text> centred in the bigger
// Nx8 font (both displays). Returns -1 / nullptr for any other row.
static constexpr int MENU_ABOUT_LOGO_ROWS = 4;
static inline int menuAboutLogoSlice(const char* line) {
  if (!line || line[0] != '@' || line[1] != 'L' || !line[2] || line[3] != '\0') return -1;
  const int k = line[2] - '0';
  return k >= 0 && k < MENU_ABOUT_LOGO_ROWS ? k : -1;
}
static inline const char* menuAboutTitle(const char* line) {
  return line && line[0] == '@' && line[1] == 'T' && line[2] ? line + 2 : nullptr;
}
static void menuOpenAbout() {
  platformSnprintf(menu_log_view_path, sizeof(menu_log_view_path), "%s", MENU_ABOUT_PATH);
  LogReader r; r.open(menu_log_view_path);
  menu_saved_log_total_rows = r ? menuLogCountVisualRows(r) : 0U;
  r.close();
  const unsigned rows = menuLogViewRows();
  menu_saved_log_scroll = menu_saved_log_total_rows > rows ? menu_saved_log_total_rows - rows : 0U;   // the top
  menu_show_file_log = true;
  menu_dirty = true; menu_sync_req = true;
}

// Items carry no description text of their own: both menus read it from menu_tft_descriptions.h by item ID
// (menuAssignTftDescriptions), so the text lives once, in flash.
static void menuSetItem(DeviceMenuItem& item, const char* label, const char* value) {
  item.label = label; item.value = value;
  item.tftDescription = nullptr;
  item.tftDescriptionInProgmem = false;
}

// Menu descriptions are variable-length flash strings shared by the TFT and OLED menus.


// AppState <-> MenuPageId. A page's item list comes from menu_pages.h; names and actions from the descriptor table.
static MenuPageId menuPageForState(uint8_t st) {
  switch (st) {
    case STATE_MENU_MAIN: return MENU_PAGE_MAIN;
    case STATE_MENU_PLAY: return MENU_PAGE_PLAY_GAME;
    case STATE_MENU_NEW_WORLD: return MENU_PAGE_NEW_WORLD;
    case STATE_MENU_ENGINE: return MENU_PAGE_ENGINE_SETTINGS;
    case STATE_MENU_RENDER: return MENU_PAGE_RENDER_SETTINGS;
    case STATE_MENU_DISPLAY: return MENU_PAGE_DISPLAY_SETTINGS;
    case STATE_MENU_WIFI: return MENU_PAGE_WIFI_SETTINGS;
    case STATE_MENU_LOG_SETTINGS: return MENU_PAGE_LOG_SETTINGS;
    case STATE_MENU_LOG_FILES: return MENU_PAGE_LOG_FILES;
    case STATE_MENU_LOG_WIPE_CONFIRM: return MENU_PAGE_LOG_WIPE_CONFIRM;
    case STATE_MENU_LOG_CATEGORIES: return MENU_PAGE_LOG_CATEGORIES;
    case STATE_MENU_LOG_STORAGE: return MENU_PAGE_LOG_STORAGE;
    case STATE_MENU_LOG_TRIM_CONFIRM: return MENU_PAGE_LOG_TRIM_CONFIRM;
    case STATE_MENU_LOG_CONVERT: return MENU_PAGE_LOG_CONVERT;   // V63gf
    case STATE_MENU_WIFI_MODE: return MENU_PAGE_WIFI_MODE;
    case STATE_MENU_OTHERS: return MENU_PAGE_OTHERS;
    case STATE_MENU_EXPERIMENTAL: return MENU_PAGE_EXPERIMENTAL;
    case STATE_MENU_ERASE_CONFIRM: return MENU_PAGE_ERASE_CONFIRM;
    case STATE_MENU_OLED_SPECIAL: return MENU_PAGE_OLED_SPECIAL;
    case STATE_MENU_OLED2_SETTINGS: return MENU_PAGE_OLED2_SETTINGS;   // V63ia
    case STATE_MENU_CHUNK_LOADING: return MENU_PAGE_CHUNK_LOADING;     // V64i
    default: return MENU_PAGE_NONE;
  }
}
static AppState menuStateForPage(MenuPageId page) {
  switch (page) {
    case MENU_PAGE_PLAY_GAME: return STATE_MENU_PLAY;
    case MENU_PAGE_NEW_WORLD: return STATE_MENU_NEW_WORLD;
    case MENU_PAGE_ENGINE_SETTINGS: return STATE_MENU_ENGINE;
    case MENU_PAGE_RENDER_SETTINGS: return STATE_MENU_RENDER;
    case MENU_PAGE_DISPLAY_SETTINGS: return STATE_MENU_DISPLAY;
    case MENU_PAGE_WIFI_SETTINGS: return STATE_MENU_WIFI;
    case MENU_PAGE_LOG_SETTINGS: return STATE_MENU_LOG_SETTINGS;
    case MENU_PAGE_LOG_FILES: return STATE_MENU_LOG_FILES;
    case MENU_PAGE_LOG_WIPE_CONFIRM: return STATE_MENU_LOG_WIPE_CONFIRM;
    case MENU_PAGE_LOG_CATEGORIES: return STATE_MENU_LOG_CATEGORIES;
    case MENU_PAGE_LOG_STORAGE: return STATE_MENU_LOG_STORAGE;
    case MENU_PAGE_LOG_TRIM_CONFIRM: return STATE_MENU_LOG_TRIM_CONFIRM;
    case MENU_PAGE_LOG_CONVERT: return STATE_MENU_LOG_CONVERT;   // V63gf
    case MENU_PAGE_WIFI_MODE: return STATE_MENU_WIFI_MODE;
    case MENU_PAGE_OTHERS: return STATE_MENU_OTHERS;
    case MENU_PAGE_EXPERIMENTAL: return STATE_MENU_EXPERIMENTAL;
    case MENU_PAGE_ERASE_CONFIRM: return STATE_MENU_ERASE_CONFIRM;
    case MENU_PAGE_OLED_SPECIAL: return STATE_MENU_OLED_SPECIAL;
    case MENU_PAGE_OLED2_SETTINGS: return STATE_MENU_OLED2_SETTINGS;   // V63ia
    case MENU_PAGE_CHUNK_LOADING: return STATE_MENU_CHUNK_LOADING;     // V64i
    default: return STATE_MENU_MAIN;
  }
}

static MenuItemId menuTftItemIdForIndex(int index) {
  if (index < 0) return MENU_ITEM_NONE;
  { MenuPageDef def; if (menuPageDefFor(menuPageForState(app_state), def, renderer_mode == 1)) return menuPageItemAt(def, index); }
  switch (app_state) {
    case STATE_MENU_LOG_FILES:
      if (!menu_log_file_count) return index == 0 ? MENU_ITEM_LOG_FILE_ENTRY : (index == 1 ? MENU_ITEM_LOG_FILES_BACK : MENU_ITEM_NONE);
      return index < (int)menu_log_file_count ? MENU_ITEM_LOG_FILE_ENTRY : MENU_ITEM_LOG_FILES_BACK;
    case STATE_MENU_OLED2_SETTINGS: {                 // V63ia: the shown tuning rows, then Apply and Back
      const int n = oled2::menuRowCount();            // V63ia: a plane's page ends with its own Back row instead
      if (index < n) return MENU_ITEM_OLED2_SET_ROW;
      if (oled2::menu_page != oled2::PAGE_MAIN) return MENU_ITEM_NONE;
      return index == n ? MENU_ITEM_OLED2_SET_APPLY : index == n + 1 ? MENU_ITEM_OLED2_SET_BACK : MENU_ITEM_NONE;
    }
    default: return MENU_ITEM_NONE;
  }
}

// Runtime-generated descriptions use ordinary RAM and the same TFT renderer.
static void menuSetTftDescription(DeviceMenuItem& item, const char* description) {
  item.tftDescription = description;
  item.tftDescriptionInProgmem = false;
}

// V63di: PX1 window/table rows get a live description: what a session started now would use and the free heap.
// V63dt: one buffer for every live description (the PX1 rows and the benchmark row); only the row under the cursor
// gets one, the others keep their flash text. Longest (both Auto, 7-digit heap) is about 250 chars.
static char menu_dyn_desc[320];
static const char* menuPx1Hint(uint8_t which) {
  // The open writer is freed before the next session allocates, so it counts as free here.
  const uint32_t freeNow = platformFreeHeap() + (log_px1 ? logPx1WriterBytesOf(*log_px1) : 0U);
  uint8_t wi = 0, ti = 0;
  const bool px1On = logPx1Choose(wi, ti, freeNow);
  char heap[16], freeB[16], budget[16];
  logPx1FormatBytes(heap, sizeof heap, logPx1WriterBytesFor(wi, ti));
  logPx1FormatBytes(freeB, sizeof freeB, freeNow);
  logPx1FormatBytes(budget, sizeof budget, logPx1AutoBudget(freeNow));
  const bool autoW = logPx1WindowSetting() == LOG_PX1_WINDOW_AUTO, autoT = logPx1TableSetting() == LOG_PX1_TABLE_AUTO;
  const uint16_t pct = LOG_PX1_PERCENT[wi][ti];
  // V63dn: built in pieces, each optional word its own flash format (no RAM literals as %s arguments).
  char* const h = menu_dyn_desc; const size_t cap = sizeof menu_dyn_desc; size_t at = 0;
  if (which) platformAppendf(h, cap, at, "\033[36mMemory the compressor uses to find repeats.\033[0m");
  else platformAppendf(h, cap, at, "\033[36mHow far back the log compressor looks.\033[0m");
  if (logPx1Off()) {                                   // V63ge
    platformAppendf(h, cap, at, " Window is Off: logs are plain text (.txt), the compressor takes no heap (%s B free).", freeB);
    return h;
  }
  if (!px1On) {
    platformAppendf(h, cap, at, " Auto: free heap %s B is too little (smallest writer %s B, Auto takes at most %s B), so "
                                "logs are plain text for now. Pick a size to record PX1 anyway.", freeB, heap, budget);
    return h;
  }
  char tn[8];
  platformAppendf(h, cap, at, " Uses %s B heap while recording (window %u B", heap, (unsigned)LOG_PX1_WINDOWS[wi]);
  if (autoW) platformAppendf(h, cap, at, " auto");
  platformAppendf(h, cap, at, ", table %s", logPx1TableName(ti, tn, sizeof tn));
  if (autoT) platformAppendf(h, cap, at, " auto");
  platformAppendf(h, cap, at, "), logs about %u.%u%% of the text.", (unsigned)(pct / 100U), (unsigned)(pct / 10U % 10U));
  if (ti == LOG_PX1_TABLE_SCAN) platformAppendf(h, cap, at, " Scan tries every distance: no table, more CPU per block.");
  platformAppendf(h, cap, at, " Free heap %s B", freeB);
  if (autoW || autoT) platformAppendf(h, cap, at, "; Auto takes at most %s B", budget);
  platformAppendf(h, cap, at, ". A change starts a new session.");
  return h;
}

// V63dk: the benchmark row's description while it runs and after.
static const char* menuPx1BenchHint() {
  using namespace px1bench;
  switch (st.phase) {
    case SOURCE: platformSnprintf(menu_dyn_desc, sizeof menu_dyn_desc,
                                  "\033[36mCollecting log text\033[0m %lu / %lu B. Stay on this page; select to stop.",
                                  (unsigned long)st.textBytes, (unsigned long)TEXT_BYTES); break;
    case RUN: case VERIFY:
      if (!st.run) platformSnprintf(menu_dyn_desc, sizeof menu_dyn_desc,
                                    "\033[36mRun 1/%u: plain text\033[0m. Stay on this page; select to stop.", (unsigned)RUNS);
      else { uint8_t wi = 0, ti = 0; runConfig(st.run, wi, ti); char tn[8]; size_t at = 0;
        platformAppendf(menu_dyn_desc, sizeof menu_dyn_desc, at, "\033[36mRun %u/%u: window %u B, table %s\033[0m",
                        (unsigned)st.run + 1U, (unsigned)RUNS, (unsigned)LOG_PX1_WINDOWS[wi], runTableName(st.run, tn, sizeof tn));
        if (st.phase == VERIFY) platformAppendf(menu_dyn_desc, sizeof menu_dyn_desc, at, ", reading back");
        platformAppendf(menu_dyn_desc, sizeof menu_dyn_desc, at, ". Stay on this page; select to stop."); }
      break;
    case DONE: platformSnprintf(menu_dyn_desc, sizeof menu_dyn_desc,
                                "\033[36mDone.\033[0m Results in /logs/px1bench.txt, on serial and in the session log. Select to run again."); break;
    default: { char why[48]; whyText(st.why, why, sizeof why);
      if (st.phase == STOPPED) platformSnprintf(menu_dyn_desc, sizeof menu_dyn_desc, "\033[36mStopped:\033[0m %s. Select to try again.", why);
      else platformSnprintf(menu_dyn_desc, sizeof menu_dyn_desc, "\033[36mFailed:\033[0m %s. Select to try again.", why);
      break; }
  }
  return menu_dyn_desc;
}

static int menuPoolCapacity(int& heap_slots, int& win_limit) {
  const uint32_t disp_res = world_pool_display_reserve_hook ? world_pool_display_reserve_hook() : 0U;
  const size_t reserve = (size_t)POOL_ALLOCATION_FREE_HEAP_FLOOR_BYTES + disp_res;
  const size_t available = (size_t)platformFreeHeap() + (size_t)allocated_pool_capacity * sizeof(SubChunk);
  const int max_pool = activeMaxPoolSlots();
  heap_slots = available > reserve ? (int)((available - reserve) / sizeof(SubChunk)) : 0;
  if (heap_slots > max_pool) heap_slots = max_pool;
  const int sub_y = cfg.world_h >= 8 ? (cfg.world_h >> 3) : 4;
  win_limit = worldPoolWindowLimit((int)cfg.cols_xz, sub_y);
  if (win_limit > max_pool) win_limit = max_pool;
  int loadable = heap_slots < win_limit ? heap_slots : win_limit;
  if (cfg.max_pool_slots && (int)cfg.max_pool_slots < loadable) loadable = (int)cfg.max_pool_slots;
  return loadable;
}

static const char* menuPoolHint(bool isHorizSize) {
  int heap_slots = 0, win_limit = 0;
  const int loadable = menuPoolCapacity(heap_slots, win_limit);
  const unsigned kb = (unsigned)(platformFreeHeap() / 1024U);
  const unsigned side = (unsigned)cfg.cols_xz * 8U;
  if (isHorizSize) {
    platformSnprintf(menu_dyn_desc, sizeof menu_dyn_desc,
                     "\033[36mLoaded world window (%uX%u).\033[0m Needs up to %d slots; max loadable now: %d (%d fit in %u KB heap).",
                     side, side, win_limit, loadable, heap_slots, kb);
  } else if (cfg.max_pool_slots) {
    platformSnprintf(menu_dyn_desc, sizeof menu_dyn_desc,
                     "\033[36mMax resident 8x8x8 slots.\033[0m Cap %u; max loadable now: %d (%d fit in %u KB heap, %uX%u max %d).",
                     (unsigned)cfg.max_pool_slots, loadable, heap_slots, kb, side, side, win_limit);
  } else {
    platformSnprintf(menu_dyn_desc, sizeof menu_dyn_desc,
                     "\033[36mMax resident 8x8x8 slots.\033[0m Auto: max loadable now: %d (%d fit in %u KB heap, %uX%u max %d).",
                     loadable, heap_slots, kb, side, side, win_limit);
  }
  return menu_dyn_desc;
}

static const char* menuViewHint() {
  const ViewResolution r = viewDeviceResolution();
  platformSnprintf(menu_dyn_desc, sizeof menu_dyn_desc,
      "%s: effective %u steps, %ux%u chunks (%ux%u blocks), about %u slots. "
      "Requested %u steps, %ux%u chunks. Limits:%s%s%s%s. Window and pool apply on Continue or New World. "
      "* Settings unlock in Custom.",
      viewPresetName(view_selection.preset), (unsigned)r.effective.steps,
      (unsigned)r.effective.cols, (unsigned)r.effective.cols, (unsigned)r.effective.cols * CHUNK_W,
      (unsigned)r.effective.cols * CHUNK_W, r.pool_slots, (unsigned)r.requested.steps,
      (unsigned)r.requested.cols, (unsigned)r.requested.cols,
      r.steps_limited ? " steps" : "", r.cols_limited ? " window" : "",
      r.pool_limited ? " pool" : "", r.insufficient ? " insufficient memory" : "");
  return menu_dyn_desc;
}
static bool menuViewLocked(MenuItemId id) {
  return view_selection.preset != VIEW_CUSTOM &&
      (id == MENU_ITEM_NEW_WORLD_HORIZ_SIZE || id == MENU_ITEM_ENGINE_SLAB_POOL ||
       id == MENU_ITEM_RENDER_RAY_STEPS || id == MENU_ITEM_ENGINE_LOAD_ORDER ||
       id == MENU_ITEM_CL_DEMAND || id == MENU_ITEM_CL_EVICT);
}
static void menuRedraw();
static void menuViewSave() {
  viewApplyConfig();
  saveConfig();
  menuRedraw();
}

// V63ia: the renderers hold MENU_WINDOW items. A longer page (Grey Settings) is built as a window of that many rows
// around the cursor; items[k] is row menu_window_base + k. Every other page fits, so its base stays 0.
static const int MENU_WINDOW = 8;
static int menu_window_base = 0;
static int menuWindowBaseFor(int count) {
  if (count <= MENU_WINDOW) return 0;
  int base = (int)menu_cursor - 3;                     // both renderers show at most 2 rows above the cursor
  if (base > count - MENU_WINDOW) base = count - MENU_WINDOW;
  return base < 0 ? 0 : base;
}
static void menuAssignTftDescriptions(DeviceMenuItem* window, int count) {
  const int base = menu_window_base;                   // V63ia: window[k] is row base + k (see menuBuildItems)
  for (int i = base; i < count && i < base + MENU_WINDOW; ++i) {
    const MenuItemId id = menuTftItemIdForIndex(i);
    if (id == MENU_ITEM_EXP_PX1_BENCH && px1bench::st.phase != px1bench::IDLE && i == (int)menu_cursor) {
      menuSetTftDescription(window[i - base], menuPx1BenchHint());
      continue;
    }
    if ((id == MENU_ITEM_LOG_PX1_WINDOW || id == MENU_ITEM_LOG_PX1_TABLE) && i == (int)menu_cursor) {
      menuSetTftDescription(window[i - base], menuPx1Hint(id == MENU_ITEM_LOG_PX1_TABLE ? 1U : 0U));
      continue;
    }
    if (id == MENU_ITEM_ENGINE_SLAB_POOL && i == (int)menu_cursor) {
      menuSetTftDescription(window[i - base], menuViewHint());
      continue;
    }
    if ((id == MENU_ITEM_VIEW_DISTANCE || id == MENU_ITEM_NEW_WORLD_HORIZ_SIZE ||
         id == MENU_ITEM_RENDER_RAY_STEPS ||
         (id == MENU_ITEM_NEW_WORLD_START && viewDeviceResolution().insufficient)) && i == (int)menu_cursor) {
      menuSetTftDescription(window[i - base], menuViewHint());
      continue;
    }
    window[i - base].tftDescription = menuTftDescriptionForId(id);
    window[i - base].tftDescriptionInProgmem = window[i - base].tftDescription != nullptr;
    // The empty log-list state has its own concise runtime context.
    if (app_state == STATE_MENU_LOG_FILES && !menu_log_file_count && i == 0)
      window[i - base].tftDescription = menu_desc_log_empty;
  }
}


static int menuItemCountForState() {
  { MenuPageDef def; if (menuPageDefFor(menuPageForState(app_state), def, renderer_mode == 1)) return def.count; }
  if (app_state == STATE_MENU_LOG_FILES) return menu_log_file_count ? (int)menu_log_file_count + 1 : 2;
  if (app_state == STATE_MENU_OLED2_SETTINGS) return oled2::menuRowCount() + (oled2::menu_page == oled2::PAGE_MAIN ? 2 : 0);   // V63ia, V63ia
  return 0;
}
// V63cg: row of an item on the current page (0 if absent), so code never hard-codes a row number.
static int menuRowOfItem(MenuItemId id) {
  const int n = menuItemCountForState();
  for (int i = 0; i < n; ++i) if (menuTftItemIdForIndex(i) == id) return i;
  return 0;
}

// RAM copy of a descriptor name (the renderers read labels from RAM). One slot per visible row.
static char menu_label_pool[8][20];
static const char* menuLabelForRow(int row) {
  const char* name = menuNameForId(menuTftItemIdForIndex(row), menu_label_pool[row & 7], sizeof(menu_label_pool[0]));
  return name ? name : "";
}

// ---------------------------------------------------------------------------------------------------------------------
// Row behaviour keyed by item id (V63am): how a row shows its value and what it does on adjust / select.
// Navigation (ENTER_MENU, BACK) stays in the descriptor table; this table has the rest.
// ---------------------------------------------------------------------------------------------------------------------
static bool oled_game_clear_pending = true;   // set by every menu frame; OLED gameplay clears the canvas once on entry
static void wifiManagerStartScan();
static void applyWifiConfig();
static void menuLeavePage(MenuPageId target);
static void menuEnterPage(MenuPageId page);
static inline void menuRedraw() { menu_dirty = true; menu_sync_req = true; }

#define UI_MENU_KIND (menuOnOled() ? "OLED" : "TFT")
#define UI_GAME_SCREEN (OUTPUT_ON_OLED ? "OLED" : "TFT")

struct MenuInput { int delta; int adj_dir; bool select; };   // delta = adj_dir, or +1 when only select was pressed
struct MenuSetting {
  MenuItemId id;
  const char* (*value)(char* buf, size_t cap);   // text shown at the right of the row, or nullptr
  void (*act)(const MenuInput& in);              // adjust / execute; nullptr when the row has no behaviour of its own
  const char* (*label)(char* buf, size_t cap);   // optional dynamic label (V63dv: written into buf); nullptr = descriptor name
};

#define MENU_VAL(name) static const char* name(char* b, size_t n)
#define MENU_ACT(name) static void name(const MenuInput& in)
#define MENU_FMT(...) (platformSnprintf(b, n, __VA_ARGS__), b)
// V63dv: a fixed value or label kept in flash, copied into the row's buffer (a plain literal costs DRAM on the ESP8266)
#define MENU_STR(s) (platformFlashCopy(b, n, platformFlashP(s)), b)

// Play
MENU_VAL(mvPlaySlot) { if(cfg.world_slot<3)return MENU_FMT("Slot %u",(unsigned)cfg.world_slot+1U);return MENU_FMT("Tall %u",(unsigned)cfg.world_slot%3+1U); }
MENU_ACT(maPlaySlot) { cfg.world_slot = (cfg.world_slot + (in.delta > 0 ? 1 : 5)) % 6; cfg.world_h=cfg.world_slot<3?32:64; SavedWorldMeta meta={};if(cfg.world_slot>=3&&readSavedWorldMeta(meta))cfg.world_h=meta.world_h; saveConfig(); refreshSavedWorldFlag(); menuRedraw(); }
MENU_VAL(mvPlayMode) { return cfg.play_mode == 0 ? MENU_STR("LCD Only") : (cfg.play_mode == 2 ? MENU_STR("LCD+Srv") : MENU_STR("Server")); }
MENU_ACT(maPlayMode) { cfg.play_mode = (cfg.play_mode + (in.delta > 0 ? 1 : 2)) % 3; saveConfig(); menuRedraw(); }
MENU_ACT(maPlayContinue) { if (in.select && !startWorldFromMenu()) platformLog("Cannot start world\n"); }
MENU_VAL(mlPlayContinue) { return saved_world_exists || cfg.world_slot>=3 ? nullptr : MENU_STR("Continue (New)"); }
// New World
MENU_VAL(mvNwPreset) { return MENU_FMT("%.12s", terrainName(cfg.world_preset)); }
MENU_ACT(maNwPreset) { applyWorldPreset((cfg.world_preset + (in.delta > 0 ? 1 : PRESET_COUNT-1)) % PRESET_COUNT); menuRedraw(); }
MENU_VAL(mvNwSeed) { return MENU_FMT("%08lX", (unsigned long)worldSeed); }
MENU_ACT(maNwSeed) { worldSeed += in.delta; if (in.select) worldSeed = deriveSeed(worldSeed, millis()); menuRedraw(); }
MENU_VAL(mvView) {
  switch (view_selection.preset) {
    case VIEW_TINY: return MENU_STR("Tiny");
    case VIEW_SHORT: return MENU_STR("Short");
    case VIEW_NORMAL: return MENU_STR("Normal");
    case VIEW_FAR: return MENU_STR("Far");
    case VIEW_EXTREME: return MENU_STR("Extreme");
    default: return MENU_STR("Custom");
  }
}
MENU_ACT(maView) {
  const int next = ((int)view_selection.preset + (in.delta < 0 ? VIEW_COUNT - 1 : 1)) % VIEW_COUNT;
  viewSelect(view_selection, (ViewPreset)next, viewDeviceResolution());
  menuViewSave();
}
MENU_VAL(mvNwSize) {
  const ViewResolution r = viewDeviceResolution();
  const unsigned cols = view_selection.preset == VIEW_CUSTOM ? r.requested.cols : r.effective.cols;
  return MENU_FMT("%ux%u ch", cols, cols);
}
MENU_ACT(maNwSize) {
  if (view_selection.preset != VIEW_CUSTOM) return;
  int cols = (int)view_selection.custom.cols + (in.delta < 0 ? -1 : 1);
  if (cols < 4) cols = 63;
  if (cols > 63) cols = 4;
  view_selection.custom.cols = (uint8_t)cols;
  menuViewSave();
}
MENU_VAL(mvNwGround) { return MENU_FMT("%u", (unsigned)cfg.base_ground*(cfg.world_h/32)); }
MENU_ACT(maNwGround) {
  int max_g = 26;
  int next_g = (int)cfg.base_ground + in.delta;
  if (next_g < 3) next_g = max_g;
  if (next_g > max_g) next_g = 3;
  cfg.base_ground = (uint8_t)next_g;
  if (cfg.water_level > cfg.base_ground) cfg.water_level = cfg.base_ground - 1;
  menuRedraw();
}
MENU_VAL(mvNwWater) { return MENU_FMT("%u", (unsigned)cfg.water_level*(cfg.world_h/32)); }
MENU_ACT(maNwWater) {
  int max_w = 27;
  int next_w = (int)cfg.water_level + in.delta;
  if (next_w < 1) next_w = max_w;
  if (next_w > max_w) next_w = 1;
  cfg.water_level = (uint8_t)next_w;
  menuRedraw();
}
MENU_VAL(mvNwHeight) { if(cfg.world_h==32)return MENU_FMT("32 (Slot %u)",unsigned(cfg.world_slot%3+1));return MENU_FMT("%u (Tall %u)",unsigned(cfg.world_h),unsigned(cfg.world_slot%3+1)); }
MENU_ACT(maNwHeight) {
  unsigned i=cfg.world_h==128?2:cfg.world_h==64?1:0;
  i=(i+(in.delta<0?2:1))%3;cfg.world_h=uint8_t(32U<<i);
  cfg.world_slot=uint8_t(cfg.world_slot%3+(i?3:0));
  viewApplyConfig();refreshSavedWorldFlag();menuRedraw();
}
MENU_ACT(maNwStart) {
  if (!in.select) return;
  if (!viewPrepareWorld()) {
    platformLog("Cannot create world: insufficient memory for the selected view distance\n");
    menuRedraw();
    return;
  }
  generatorVersion = newWorldGeneratorVersion();
  if (!initNewWorld()) {
    platformLog("Cannot create world: pool allocation or spawn preload failed; see [WORLD] diagnostics and retry\n");
    menuRedraw();
  } else {
    viewLogWorldAllocation();
    saveConfig();
    if (displayHasTft()) lcd.fillScreen(TFT_BLACK);
    player.auto_demo = false; player.last_input_ms = millis();   // V64ap: demo idle time counts from the start
    app_state = STATE_PLAYING; menu_sync_req = true;
  }
}
// Engine
MENU_VAL(mvEnPool) {
  const ViewResolution r = viewDeviceResolution();
  const unsigned pool = view_selection.preset == VIEW_CUSTOM ? r.requested.pool : r.effective.pool;
  if (!pool) return MENU_FMT("Auto ~%u", r.pool_slots);
  return pool == r.pool_slots ? MENU_FMT("%u slots", pool) : MENU_FMT("%u/~%u", pool, r.pool_slots);
}
MENU_ACT(maEnPool) {
  if (view_selection.preset != VIEW_CUSTOM) return;
  int next = (int)view_selection.custom.pool + (in.delta < 0 ? -4 : 4);
  const int limit = activeMaxPoolSlots();
  if (!view_selection.custom.pool) next = in.delta < 0 ? limit : 24;
  else if (next < 24 || next > limit) next = 0;
  view_selection.custom.pool = (uint16_t)next;
  menuViewSave();
}
MENU_VAL(mvEnCache) { return MENU_FMT("%u", (unsigned)regionstore::configuredCache()); }
MENU_ACT(maEnCache) { int c = (int)regionstore::configuredCache() + in.delta; if (c < 0) c = 16; if (c > 16) c = 0; if (regionstore::resizeCache(c)) saveConfig(); menuRedraw(); }
MENU_VAL(mvEnSteps) { return MENU_FMT("%u/tick", (unsigned)stream_steps_per_tick); }
MENU_ACT(maEnSteps) {
  int c = (int)stream_steps_per_tick + in.delta;
  if (c < STREAM_STEPS_MIN) c = STREAM_STEPS_MAX; if (c > STREAM_STEPS_MAX) c = STREAM_STEPS_MIN;
  stream_steps_per_tick = (uint8_t)c; saveConfig();
  platformLog("[CONFIG] Chunk steps per tick: %u\n", (unsigned)stream_steps_per_tick);
  menuRedraw();
}
MENU_VAL(mvEnBudget) {
  const unsigned ms = STREAM_BUDGET_MS[stream_budget_index < STREAM_BUDGET_COUNT ? stream_budget_index : STREAM_BUDGET_DEFAULT];
  return ms ? MENU_FMT("%u ms", ms) : "Off";
}
MENU_ACT(maEnBudget) {
  stream_budget_index = (uint8_t)((stream_budget_index + (in.delta < 0 ? STREAM_BUDGET_COUNT - 1 : 1)) % STREAM_BUDGET_COUNT);
  saveConfig();
  platformLog("[CONFIG] Stream budget: %u ms (0 = off)\n", (unsigned)STREAM_BUDGET_MS[stream_budget_index]);
  menuRedraw();
}
MENU_VAL(mvEnRetry) { if (stream_retry_per_tick) return MENU_FMT("%u/tick", (unsigned)stream_retry_per_tick); return MENU_FMT("Off"); }
MENU_ACT(maEnRetry) {
  int c = (int)stream_retry_per_tick + in.delta;
  if (c < STREAM_RETRY_MIN) c = STREAM_RETRY_MAX; if (c > STREAM_RETRY_MAX) c = STREAM_RETRY_MIN;
  stream_retry_per_tick = (uint8_t)c; saveConfig();
  platformLog("[CONFIG] Retry steps per tick: %u\n", (unsigned)stream_retry_per_tick);
  menuRedraw();
}
// Render
MENU_VAL(mvEnOrder) { return stream_order_view ? MENU_STR("View") : MENU_STR("Nearby"); }
MENU_ACT(maEnOrder) {
  (void)in;
  if (view_selection.preset != VIEW_CUSTOM) return;
  view_selection.custom.order_view = !view_selection.custom.order_view;
  menuViewSave();
}
MENU_VAL(mvRnFov) { return MENU_FMT("%u%%", (unsigned)cfg.fov_pct); }
MENU_ACT(maRnFov) { int f = (int)cfg.fov_pct + in.delta * 4; if (f < 56) f = 96; if (f > 96) f = 56; cfg.fov_pct = (uint8_t)f; saveConfig(); menuRedraw(); }
MENU_VAL(mvRnSteps) {
  const ViewResolution r = viewDeviceResolution();
  return MENU_FMT("%u", (unsigned)(view_selection.preset == VIEW_CUSTOM ? r.requested.steps : r.effective.steps));
}
MENU_ACT(maRnSteps) {
  if (view_selection.preset != VIEW_CUSTOM) return;
  view_selection.custom.steps = viewNextSteps(view_selection.custom.steps, in.delta);
  menuViewSave();
}
MENU_VAL(mlRnSteps) { return renderer_mode == 1 ? MENU_STR("Max Depth") : nullptr; }
MENU_VAL(mvRnFog) { return cfg.fog_enabled ? MENU_STR("ON") : MENU_STR("OFF"); }
MENU_ACT(maRnFog) { (void)in; cfg.fog_enabled = !cfg.fog_enabled; saveConfig(); menuRedraw(); }
MENU_VAL(mvDpSkyTime) { return sky_night_mode ? MENU_STR("Night") : MENU_STR("Day"); }
MENU_ACT(maDpSkyTime) { (void)in; setSkyNight(!sky_night_mode); saveConfig(); menuRedraw(); }
MENU_VAL(mvRnClouds) { return sky_cloud_mode == CLOUD_FANCY ? MENU_STR("Fancy") : sky_cloud_mode == CLOUD_FAST ? MENU_STR("Fast") : MENU_STR("Off"); }
MENU_ACT(maRnClouds) {
  sky_cloud_mode = (uint8_t)((sky_cloud_mode + (in.delta < 0 ? CLOUD_MODE_COUNT - 1 : 1)) % CLOUD_MODE_COUNT);
  saveConfig(); menuRedraw();
}
MENU_VAL(mvRnUnknown) { return unknown_fog ? MENU_STR("Fog") : MENU_STR("Air"); }   // V64b (R1)
MENU_ACT(maRnUnknown) { (void)in; unknown_fog = unknown_fog ? 0 : 1; saveConfig(); menuRedraw(); }
// V64i: Chunk Loading switches, one bit of res_features each (residency.h).
static const char *menuResFeatureVal(uint8_t f, char *b, size_t n) { return (res_features & f) ? MENU_STR("On") : MENU_STR("Off"); }
static void menuResFeatureFlip(uint8_t f) {
  if (f == RES_F_DEMAND || f == RES_F_EVICT_VIEW) {
    if (view_selection.preset != VIEW_CUSTOM) return;
    if (f == RES_F_DEMAND) view_selection.custom.demand = !view_selection.custom.demand;
    else view_selection.custom.evict_view = !view_selection.custom.evict_view;
    menuViewSave();
    return;
  }
  res_features ^= f; resGuardSync(); saveConfig(); menuRedraw();   // V64cb: frees or allocates the load guard tables
  platformLog("[CONFIG] Chunk loading switches: 0x%02X\n", (unsigned)res_features);
}
MENU_VAL(mvClDemand) { return menuResFeatureVal(RES_F_DEMAND, b, n); }
MENU_ACT(maClDemand) { (void)in; menuResFeatureFlip(RES_F_DEMAND); }
MENU_VAL(mvClPredict) { return menuResFeatureVal(RES_F_PREDICT, b, n); }
MENU_ACT(maClPredict) { (void)in; menuResFeatureFlip(RES_F_PREDICT); }
MENU_VAL(mvClEvict) { return menuResFeatureVal(RES_F_EVICT_VIEW, b, n); }
MENU_ACT(maClEvict) { (void)in; menuResFeatureFlip(RES_F_EVICT_VIEW); }
MENU_VAL(mvClPresave) { return menuResFeatureVal(RES_F_PRESAVE, b, n); }
MENU_ACT(maClPresave) { (void)in; menuResFeatureFlip(RES_F_PRESAVE); }
MENU_VAL(mvClCooldown) { return menuResFeatureVal(RES_F_COOLDOWN, b, n); }
MENU_ACT(maClCooldown) { (void)in; menuResFeatureFlip(RES_F_COOLDOWN); }
MENU_VAL(mvClSwap) { return menuResFeatureVal(RES_F_SWAP, b, n); }   // V64bv
MENU_ACT(maClSwap) { (void)in; menuResFeatureFlip(RES_F_SWAP); }
MENU_VAL(mvClNear) { return menuResFeatureVal(RES_F_NEAR, b, n); }   // V64cg
MENU_ACT(maClNear) { (void)in; menuResFeatureFlip(RES_F_NEAR); }
MENU_VAL(mvClBuried) { return menuResFeatureVal(RES_F_BURIED, b, n); }   // V64cg
MENU_ACT(maClBuried) { (void)in; menuResFeatureFlip(RES_F_BURIED); }
// V63ht: Texture Cache Off / 320 B / 640 B / 960 B / 1280 B (0..4 ways of 64 four-texel words); the value shows
// what was allocated, so a size the heap can't give shows the smaller one that was used.
MENU_VAL(mvRnTexCache) {
  return texel_cache_ways ? MENU_FMT("%u B", texelCacheBytes(texel_cache_ways)) : MENU_STR("Off");
}
MENU_ACT(maRnTexCache) {
  texel_cache_ways = (uint8_t)((texel_cache_ways + (in.delta < 0 ? TEXEL_CACHE_MAX_WAYS : 1U)) % (TEXEL_CACHE_MAX_WAYS + 1U));
  texelCacheApply(); saveConfig(); menuRedraw();
}
MENU_VAL(mvRnCross) { return cfg.show_crosshair ? MENU_STR("ON") : MENU_STR("OFF"); }
MENU_ACT(maRnCross) { (void)in; cfg.show_crosshair = !cfg.show_crosshair; saveConfig(); menuRedraw(); }
MENU_VAL(mvRnRenderer) {
  return renderer_mode == 4 ? MENU_STR("H-Sweep") : renderer_mode == 3 ? MENU_STR("Plane AoS") : renderer_mode == 2 ? MENU_STR("Plane SoA") :
         renderer_mode == 1 ? MENU_STR("Y-Sweep") : MENU_STR("HDDA");
}
MENU_ACT(maRnRenderer) {
  deviceSelectRenderer((renderer_mode + (in.delta < 0 ? 4U : 1U)) % 5U);
  lcd_interlace_phase = 0; saveConfig(); menuRedraw();
}
MENU_VAL(mvRnPacket) { return MENU_FMT("%u", (unsigned)plane_width); }
MENU_ACT(maRnPacket) {
  if (renderer_mode != 1) return;
  const unsigned w = plane_width;
  saved_sweep_width = plane_width = in.delta < 0 ? (w == 4 ? 128 : w / 2) : (w == 128 ? 4 : w * 2);
  lcd_interlace_phase = 0; saveConfig(); menuRedraw();
}
// Display
MENU_VAL(mvDpOutput) { outputModeName(output_mode, b, (unsigned)n); return b; }
MENU_ACT(maDpOutput) {
  output_mode = (uint8_t)((output_mode + (in.delta < 0 ? OUTPUT_MODE_COUNT - 1 : 1)) % OUTPUT_MODE_COUNT);
  applyOutputMode(); lcd_interlace_phase = 0; saveConfig(); menuRedraw();
  oled_game_clear_pending = true;
}
MENU_VAL(mvDpInterlace) { return cfg.interlaced_lcd ? MENU_STR("ON") : MENU_STR("OFF"); }
MENU_ACT(maDpInterlace) { (void)in; cfg.interlaced_lcd = !cfg.interlaced_lcd; saveConfig(); menuRedraw(); }
MENU_VAL(mvDpBright) { return MENU_FMT("%+d", (int)oled_brightness); }
MENU_ACT(maDpBright) { int v = (int)oled_brightness + in.delta; if (v < -4) v = 4; if (v > 4) v = -4; oled_brightness = (int8_t)v; saveConfig(); menuRedraw(); }
MENU_VAL(mvDpInvert) { return oled_invert ? MENU_STR("ON") : MENU_STR("OFF"); }
MENU_ACT(maDpInvert) { (void)in; oled_invert = !oled_invert; saveConfig(); menuRedraw(); }
// Wi-Fi
MENU_VAL(mvWfMode) { return cfg.wifi_mode == 0 ? MENU_STR("AP+STA") : (cfg.wifi_mode == 1 ? MENU_STR("AP Only") : MENU_STR("STA Only")); }
// V63cg: the mode is chosen on its own page (MENU_PAGE_WIFI_MODE); the Wi-Fi Settings row only opens it, so a stray
// press or left/right there no longer switches the mode. Picking the current mode again just returns.
static void menuWifiModePick(uint8_t mode) {
  if (mode != cfg.wifi_mode) {
    cfg.wifi_mode = mode;
    saveConfig();
    if (mode == 0) platformLog("[WIFI] Mode set to AP+STA\n");
    else if (mode == 1) platformLog("[WIFI] Mode set to AP only\n");
    else platformLog("[WIFI] Mode set to STA only\n");
    applyWifiConfig();
  }
  menuLeavePage(MENU_PAGE_WIFI_SETTINGS);
}
MENU_VAL(mvWfMode0) { return cfg.wifi_mode == 0 ? MENU_STR("current") : nullptr; }
MENU_VAL(mvWfMode1) { return cfg.wifi_mode == 1 ? MENU_STR("current") : nullptr; }
MENU_VAL(mvWfMode2) { return cfg.wifi_mode == 2 ? MENU_STR("current") : nullptr; }
MENU_ACT(maWfMode0) { if (in.select) menuWifiModePick(0); }
MENU_ACT(maWfMode1) { if (in.select) menuWifiModePick(1); }
MENU_ACT(maWfMode2) { if (in.select) menuWifiModePick(2); }
// V63cg: captive portal + DNS on the ESP's AP and mDNS name minespclone.local (server.h netPortalApply).
MENU_VAL(mvWfPortal) { return net_portal_enabled ? MENU_STR("ON") : MENU_STR("OFF"); }
MENU_ACT(maWfPortal) {
  (void)in;
  net_portal_enabled = !net_portal_enabled;
  saveConfig();
  netPortalApply();
  menuRedraw();
}
MENU_ACT(maWfScan) { if (in.select) wifiManagerStartScan(); }
MENU_ACT(maWfReconnect) { if (in.select) { applyWifiConfig(); menuRedraw(); } }
// Logs
MENU_ACT(maLgShow) {
  if (!in.select) return;
  menu_show_log = true;
  menu_history_scroll = 0;
  menuRedraw();
}
// Log to Flash: OFF, Instant, 1s .. 60s (flush interval while recording). Position 0 = OFF, k = LOG_FLUSH_SECONDS[k-1].
MENU_VAL(mvLgRecord) {
  if (!menu_log_record_enabled) return MENU_STR("OFF");
  const unsigned sec = LOG_FLUSH_SECONDS[log_flush_index < LOG_FLUSH_COUNT ? log_flush_index : 5];
  return sec ? MENU_FMT("%us", sec) : MENU_STR("Instant");
}
MENU_ACT(maLgRecord) {
  const int positions = LOG_FLUSH_COUNT + 1;
  const int cur = menu_log_record_enabled ? (int)log_flush_index + 1 : 0;
  const int next = (cur + (in.delta < 0 ? positions - 1 : 1)) % positions;
  const bool enabled = next != 0;
  if (enabled) log_flush_index = (uint8_t)(next - 1);
  const bool saved = menuLogSaveOptions();
  if (enabled != menu_log_record_enabled) {
    const bool ok = menuLogSetRecording(enabled);
    if (ok && enabled) platformLog("[LOG] File recording enabled\n");
    else if (ok) platformLog("[LOG] File recording disabled\n");
    else if (enabled) platformLog("[LOG] ERROR | Could not enable file recording\n");
    else platformLog("[LOG] ERROR | Could not disable file recording\n");
  }
  const unsigned sec = (unsigned)LOG_FLUSH_SECONDS[log_flush_index];   // V63dw: 0 = Instant (was "every 0 s")
  if (enabled && !sec && saved) platformLog("[LOG] Flash flush instant (every line)\n");
  else if (enabled && !sec) platformLog("[LOG] Flash flush instant (every line) (not saved)\n");
  else if (enabled && saved) platformLog("[LOG] Flash flush every %u s\n", sec);
  else if (enabled) platformLog("[LOG] Flash flush every %u s (not saved)\n", sec);
  menuRedraw();
}
MENU_VAL(mvLgEnabled) { return log_enabled ? MENU_STR("ON") : MENU_STR("OFF"); }
MENU_ACT(maLgEnabled) {
  (void)in;
  if (log_enabled) platformLog("[LOG] Logging disabled (error lines still shown)\n");
  log_enabled = !log_enabled;
  const bool saved = menuLogSaveOptions();
  if (log_enabled && saved) platformLog("[LOG] Logging enabled\n");
  else if (log_enabled) platformLog("[LOG] Logging enabled (not saved)\n");
  menuRedraw();
}
// One checkbox per LogCategory (log_filter.h).
static void menuLogToggleCategory(uint8_t cat) {
  log_category_mask ^= (uint8_t)(1U << cat);
  menuLogSaveOptions();
  menuRedraw();
}
#define LOGCAT_ROW(fn, cat) \
  MENU_VAL(mvLc##fn) { return (log_category_mask & (1U << (cat))) ? MENU_STR("[x]") : MENU_STR("[ ]"); } \
  MENU_ACT(maLc##fn) { (void)in; menuLogToggleCategory(cat); }
LOGCAT_ROW(Chunk, LOGCAT_CHUNK)
LOGCAT_ROW(Slot, LOGCAT_SLOT)
LOGCAT_ROW(Pool, LOGCAT_POOL)
LOGCAT_ROW(Fps, LOGCAT_FPS)
LOGCAT_ROW(Oled, LOGCAT_OLED)
LOGCAT_ROW(Debug, LOGCAT_DEBUG)
LOGCAT_ROW(Other, LOGCAT_OTHER)
#undef LOGCAT_ROW
MENU_VAL(mvLgWs) { return menu_log_ws_enabled ? MENU_STR("ON") : MENU_STR("OFF"); }
MENU_ACT(maLgWs) {
  const bool enabled = !menu_log_ws_enabled;
  const bool saved = menuLogSetWs(enabled);
  if (enabled) platformLog("[LOG] WebSocket logging enabled%s\n", saved ? "" : " (not saved)");
  else platformLog("[LOG] WebSocket logging disabled%s\n", saved ? "" : " (not saved)");
  menuRedraw();
}
// V63gf: log conversion. "Compress selected" opens Saved logs in pick mode: Select on a file converts it.
static bool log_pick_mode = false;
static void menuLogConvert(uint8_t op) {
  menu_show_mem_diag = false; mem_view_menu = false;      // the progress screen replaces Memory view
  logconv::start((logconv::Op)op);
  menuRedraw();
}
static void menuLogPickStart() {
  menu_show_mem_diag = false; mem_view_menu = false;
  log_pick_mode = true;
  menuEnterPage(MENU_PAGE_LOG_FILES);
}
MENU_ACT(maLgCompressAll) { if (in.select) menuLogConvert(logconv::OP_COMPRESS); }
MENU_ACT(maLgCompressPick) { if (in.select) menuLogPickStart(); }
MENU_ACT(maLgRecompressAll) { if (in.select) menuLogConvert(logconv::OP_RECOMPRESS); }
MENU_ACT(maLgUncompressAll) { if (in.select) menuLogConvert(logconv::OP_UNCOMPRESS); }
MENU_ACT(maLgWipeConfirm) {
  if (!in.select) return;
  const bool ok = menuLogRemoveSessions();
  if (ok) platformLog("[LOG] Saved session logs wiped\n"); else platformLog("[LOG] ERROR | Failed to wipe saved logs\n");
  menuLogRefreshUsage();
  menuLeavePage(MENU_PAGE_LOG_STORAGE);
}
// V63be Log Storage page. Sizes on this page are all in KB (one unit for the three rows).
MENU_VAL(mvLgLimit) { return MENU_FMT("%u KB", (unsigned)LOG_LIMIT_KB[logLimitEffective(log_limit_index)]); }
static void menuLogApplyLimit(uint8_t index) {
  log_limit_index = index;
  const bool saved = menuLogSaveOptions();
  platformLog("[LOG] Log limit %lu B%s\n", (unsigned long)logLimitBytes(index), saved ? "" : " (not saved)");
}
// V63dg: PX1 window; a change saves the options and, while a PX1 session is open, starts a new one with it.
// V63di: Auto (after 2048 B) picks per session; the row's description shows what it would take now.
MENU_VAL(mvLgWindow) {
  const uint8_t ws = logPx1WindowSetting();
  return ws == LOG_PX1_WINDOW_OFF ? MENU_FMT("Off") : ws == LOG_PX1_WINDOW_AUTO ? MENU_FMT("Auto") : MENU_FMT("%u B", (unsigned)LOG_PX1_WINDOWS[ws]);
}
MENU_ACT(maLgWindow) {
  const uint8_t steps = LOG_PX1_WINDOW_COUNT + 2U, cur = logPx1WindowSetting();   // V63ge: 256..2048, Auto, Off
  log_px1_window_index = (uint8_t)((cur + (in.delta < 0 ? steps - 1U : 1U)) % steps);
  menuLogSaveOptions();
  { char v[16]; platformLog("[LOG] PX1 window %s\n", mvLgWindow(v, sizeof v)); }
  if (menu_log_record_enabled && !log_px1_suppressed) menuLogStartSession();   // also retries PX1 after a .txt fallback
  menuRedraw();
}
// V63dh: PX1 match-finder table, same handling as the window.
MENU_VAL(mvLgTable) {
  const uint8_t ts = logPx1TableSetting();
  return ts == LOG_PX1_TABLE_AUTO ? MENU_FMT("Auto") : ts == LOG_PX1_TABLE_SCAN ? MENU_FMT("Scan") : MENU_FMT("%u B", (unsigned)LOG_PX1_TABLES[ts].bytes);
}
MENU_ACT(maLgTable) {
  const uint8_t steps = LOG_PX1_TABLE_COUNT + 1U, cur = logPx1TableSetting();
  log_px1_table_index = (uint8_t)((cur + (in.delta < 0 ? steps - 1U : 1U)) % steps);
  menuLogSaveOptions();
  { char v[16]; platformLog("[LOG] PX1 table %s\n", mvLgTable(v, sizeof v)); }
  if (menu_log_record_enabled && !log_px1_suppressed) menuLogStartSession();
  menuRedraw();
}
MENU_ACT(maLgLimit) {
  const uint8_t steps = (uint8_t)(logLimitMaxIndex() + 1U);   // only limits that fit this flash
  const uint8_t cur = logLimitEffective(log_limit_index);
  const uint8_t next = (uint8_t)((cur + (in.delta < 0 ? steps - 1U : 1U)) % steps);
  menuLogRefreshUsage();
  if (menu_log_usage_bytes > logLimitBytes(next)) {
    // Lower than what is stored: ask before deleting anything.
    log_limit_pending = next;
    menuEnterPage(MENU_PAGE_LOG_TRIM_CONFIRM);
    return;
  }
  menuLogApplyLimit(next);
  menuRedraw();
}
MENU_VAL(mvLgUsage) { return MENU_FMT("%lu KB", (unsigned long)((menu_log_usage_bytes + 1023UL) / 1024UL)); }
MENU_ACT(maLgUsage) { if (!in.select) return; menuLogRefreshUsage(); menuRedraw(); }
MENU_VAL(mvFlashFree) {
  if (!flashguard::state.known) return "?";
  return MENU_FMT("%lu KB", (unsigned long)(flashguard::freeBytes() / 1024UL));
}
MENU_ACT(maFlashFree) {
  if (!in.select) return;
  flashguard::probe();
  platformLog("[FLASH] LittleFS used %lu / %lu B, free %lu B\n", (unsigned long)flashguard::state.used,
              (unsigned long)flashguard::state.total, (unsigned long)flashguard::freeBytes());
  menuRedraw();
}
MENU_ACT(maLgTrimCancel) {
  if (!in.select) return;
  log_limit_pending = 0xFF;
  platformLog("[LOG] Log limit unchanged; old logs kept\n");
  menuLeavePage(MENU_PAGE_LOG_STORAGE);
}
MENU_ACT(maLgTrimConfirm) {
  if (!in.select) return;
  if (log_limit_pending < LOG_LIMIT_COUNT) {
    menuLogApplyLimit(log_limit_pending);
    unsigned removed = 0;
    const uint32_t freed = menuLogTrimTo(logLimitBytes(log_limit_index), &removed);
    platformLog("[LOG] Deleted %u old session log(s), freed %lu B; logs now use %lu B\n", removed,
                (unsigned long)freed, (unsigned long)menu_log_usage_bytes);
    if (menu_log_usage_bytes > logLimitBytes(log_limit_index))
      platformLog("[LOG] The open session alone is over the limit; it rolls over to a new file as it grows\n");
  }
  log_limit_pending = 0xFF;
  menuLeavePage(MENU_PAGE_LOG_STORAGE);
}

// V63cu: Experimental resets. 1 = settings (EEPROM + the /logs/*.cfg options), 2 = also every session log,
// 3 = factory reset (settings + format the whole LittleFS). Each goes through the shared confirmation page.
static uint8_t menu_erase_level = 0;
static const MenuItemId menu_erase_items[4] = {MENU_ITEM_NONE, MENU_ITEM_EXP_RESET_SETTINGS, MENU_ITEM_EXP_RESET_SETTINGS_LOGS,
                                               MENU_ITEM_EXP_FACTORY_RESET};
static void menuEraseAsk(uint8_t level) { menu_erase_level = level; menuEnterPage(MENU_PAGE_ERASE_CONFIRM); menu_cursor = 0; }
static void menuEraseAndRestart(uint8_t level) {
  if (level < 1 || level > 3) return;
  if (level == 3) platformLog("[UI] Factory reset: settings and the whole file system, then restart\n");
  else if (level == 2) platformLog("[UI] Reset settings and delete session logs, then restart\n");
  else platformLog("[UI] Reset settings, then restart\n");
  menu_log_record_enabled = false;
  menuLogCloseRecorder();                                  // flushes and closes the open session first
  for (size_t i = 0; i < CONFIG_EEPROM_BYTES; ++i) EEPROM.write((int)i, 0xFF);   // no magic -> defaults on boot
  EEPROM.commit();
  if (fs_ready) {
    if (level == 3) {
#if MINESPCLONE_R55_RETAIN_WRITES
      regionstore::invalidateCache();
#endif
      LittleFS.end();
      const bool ok = LittleFS.format();
      if (ok) platformSerialPrintf("[UI] LittleFS format done\n"); else platformSerialPrintf("[UI] LittleFS format FAILED\n");
    } else {
      LittleFS.remove(MENU_LOG_SETTING_PATH); LittleFS.remove(MENU_LOG_WS_SETTING_PATH); LittleFS.remove(MENU_LOG_OPTS_PATH);
      LittleFS.remove(oled2::CFG_PATH);                     // V63ea: grey-mode settings
      if (level == 2) menuLogRemoveSessions();
    }
  }
  delay(50);
  ESP.restart();
}
// V63dk: start or stop the on-device PX1 benchmark (px1bench::service does the work from loop()).
MENU_VAL(mvExPx1Bench) {
  using namespace px1bench;
  switch (st.phase) {
    case SOURCE: return MENU_FMT("Text");
    case RUN: case VERIFY: return MENU_FMT("%u/%u", (unsigned)st.run + 1U, (unsigned)RUNS);
    case DONE: return MENU_FMT("Done");
    case FAILED: return MENU_FMT("Failed");
    case STOPPED: return MENU_FMT("Stopped");
    default: return MENU_FMT("Run");
  }
}
MENU_ACT(maExPx1Bench) {
  if (!in.select) return;
  if (px1bench::running()) px1bench::stop(px1bench::W_MENU);
  else px1bench::start();
  menuRedraw();
}
// V63gm: USB keyboard / mouse host. The value says what it found: OFF, ON (looking), KEYB, MOUSE, KB+MS.
MENU_VAL(mvExUsbHost) {
  switch (usbhost::state()) {
    case 0: return MENU_STR("OFF");
    case 1: return MENU_STR("ON");
    case 2: return MENU_STR("KEYB");
    case 3: return MENU_STR("MOUSE");
    default: return MENU_STR("KB+MS");
  }
}
MENU_ACT(maExUsbHost) {
  (void)in;
  usb_host_enabled = !usb_host_enabled;
  if (usb_host_enabled) { if (!usbhost::begin()) usb_host_enabled = false; }
  else usbhost::end();
  saveConfig();
  menuRedraw();
}
// V63gr: demo camera in gameplay: Auto (after 12 s idle, as before), Always, Off.
MENU_VAL(mvExDemoMode) { return demo_mode == DEMO_ALWAYS ? MENU_STR("Always") : demo_mode == DEMO_OFF ? MENU_STR("Off") : MENU_STR("Auto"); }
MENU_ACT(maExDemoMode) {
  demo_mode = (uint8_t)((demo_mode + (in.delta > 0 ? 1 : DEMO_MODE_COUNT - 1)) % DEMO_MODE_COUNT);
  player.auto_demo = demo_mode == DEMO_ALWAYS; player.last_input_ms = millis();
  saveConfig();
  menuRedraw();
}
MENU_ACT(maExSettings) { if (in.select) menuEraseAsk(1); }
MENU_ACT(maExSettingsLogs) { if (in.select) menuEraseAsk(2); }
MENU_ACT(maExFactory) { if (in.select) menuEraseAsk(3); }
MENU_ACT(maEraseCancel) {
  if (!in.select) return;
  const uint8_t level = menu_erase_level <= 3 ? menu_erase_level : 0;
  menu_erase_level = 0;
  menuLeavePage(MENU_PAGE_EXPERIMENTAL);
  const int row = menuRowOfItem(menu_erase_items[level]);   // back on the row that asked
  if (row >= 0) menu_cursor = (int8_t)row;
}
MENU_ACT(maEraseConfirm) { if (in.select) menuEraseAndRestart(menu_erase_level); }
MENU_VAL(mlEraseConfirm) {
  return menu_erase_level == 3 ? MENU_STR("Erase everything") : menu_erase_level == 2 ? MENU_STR("Erase settings+logs") : MENU_STR("Erase settings");
}

// V63dz/V63ea: OLED Special Mode (Experimental, OLED-only boards). The grey-mode settings are tuned in the demo.
MENU_VAL(mvO2Gameplay) {
  oled2::settingsLoad();
  if (!oled2::gameplay) return MENU_STR("OFF");
  if (oled2::gameplay_failed) return MENU_STR("ON (failed)");
  return MENU_FMT("ON %ub %s", (unsigned)oled2::saved.bits, oled2::transportTag(oled2::saved.transport));
}
MENU_ACT(maO2Gameplay) {
  (void)in;
  oled2::settingsLoad();
  oled2::gameplay = !oled2::gameplay; oled2::gameplay_failed = false;
  oled2::settingsSave();
  if (oled2::gameplay) platformLog("[OLED2] grey gameplay on (%u-bit, %s)\n", (unsigned)oled2::saved.bits, oled2::transportName(oled2::saved.transport));
  else platformLog("[OLED2] grey gameplay off\n");
  menuRedraw();
}
MENU_VAL(mvO2Demo) { return MENU_STR("Run"); }
MENU_VAL(mvO2Probe) { return oled2::probeAvailable() ? MENU_STR("Run") : MENU_STR("n/a"); }   // V63ee
MENU_ACT(maO2Probe) {
  if (!in.select) return;
  if (!oled2::probeStart()) menuRedraw();
}
MENU_ACT(maO2Demo) {
  if (!in.select) return;
  if (!oled2::demoStart()) { platformLog("[OLED2] demo could not start\n"); menuRedraw(); }
}
// V63ia: Grey Settings. The tuning rows themselves are handled in handleMenuAction (menuO2SettingRow); these are the
// two rows under them.
MENU_VAL(mvO2Apply) { return oled2::liveChanged() ? MENU_STR("Save") : MENU_STR("saved"); }
MENU_ACT(maO2Apply) {
  if (!in.select) return;
  if (!oled2::liveChanged()) return;
  oled2::saved = oled2::live;
  if (oled2::settingsSave()) platformLog("[OLED2] Grey Settings applied (saved to %s)\n", oled2::CFG_PATH);
  else platformLog("[OLED2] Grey Settings applied, but %s could not be written\n", oled2::CFG_PATH);
  menuRedraw();
}
MENU_VAL(mvO2SetBack) { return oled2::liveChanged() ? MENU_STR("drops changes") : nullptr; }

// Others (V63ct)
MENU_ACT(maOtAbout) { if (in.select) menuOpenAbout(); }
MENU_ACT(maOtMemory) { if (in.select) menuOpenMemDiag(); }   // V63ga
// ESP.restart() rather than ESP.reset(): the SDK shuts Wi-Fi down cleanly first, and ESP32 has only restart().
MENU_ACT(maOtReset) {
  if (!in.select) return;
  platformLog("[UI] Restart from the menu (free heap %u B)\n", (unsigned)ESP.getFreeHeap());
  menuLogRecordFlush();
  delay(50);
  ESP.restart();
}

static const MenuSetting menu_settings[] PROGMEM = {
  { MENU_ITEM_PLAY_SAVE_SLOT, mvPlaySlot, maPlaySlot, nullptr },
  { MENU_ITEM_PLAY_RUN_MODE, mvPlayMode, maPlayMode, nullptr },
  { MENU_ITEM_PLAY_CONTINUE_WORLD, nullptr, maPlayContinue, mlPlayContinue },
  { MENU_ITEM_VIEW_DISTANCE, mvView, maView, nullptr },
  { MENU_ITEM_NEW_WORLD_PRESET, mvNwPreset, maNwPreset, nullptr },
  { MENU_ITEM_NEW_WORLD_SEED, mvNwSeed, maNwSeed, nullptr },
  { MENU_ITEM_NEW_WORLD_HORIZ_SIZE, mvNwSize, maNwSize, nullptr },
  { MENU_ITEM_NEW_WORLD_GROUND_HEIGHT, mvNwGround, maNwGround, nullptr },
  { MENU_ITEM_NEW_WORLD_WATER_LEVEL, mvNwWater, maNwWater, nullptr },
  { MENU_ITEM_NEW_WORLD_HEIGHT, mvNwHeight, maNwHeight, nullptr },
  { MENU_ITEM_NEW_WORLD_START, nullptr, maNwStart, nullptr },
  { MENU_ITEM_ENGINE_SLAB_POOL, mvEnPool, maEnPool, nullptr },
  { MENU_ITEM_ENGINE_REGION_CACHE, mvEnCache, maEnCache, nullptr },
  { MENU_ITEM_ENGINE_CHUNK_STEPS, mvEnSteps, maEnSteps, nullptr },
  { MENU_ITEM_ENGINE_STREAM_BUDGET, mvEnBudget, maEnBudget, nullptr },
  { MENU_ITEM_ENGINE_RETRY_STEPS, mvEnRetry, maEnRetry, nullptr },
  { MENU_ITEM_ENGINE_LOAD_ORDER, mvEnOrder, maEnOrder, nullptr },
  { MENU_ITEM_RENDER_FOV, mvRnFov, maRnFov, nullptr },
  { MENU_ITEM_RENDER_RAY_STEPS, mvRnSteps, maRnSteps, mlRnSteps },
  { MENU_ITEM_RENDER_FOG, mvRnFog, maRnFog, nullptr },
  { MENU_ITEM_RENDER_CLOUDS, mvRnClouds, maRnClouds, nullptr },
  { MENU_ITEM_RENDER_UNKNOWN, mvRnUnknown, maRnUnknown, nullptr },
  { MENU_ITEM_CL_DEMAND, mvClDemand, maClDemand, nullptr },      // V64i
  { MENU_ITEM_CL_PREDICT, mvClPredict, maClPredict, nullptr },
  { MENU_ITEM_CL_EVICT, mvClEvict, maClEvict, nullptr },
  { MENU_ITEM_CL_PRESAVE, mvClPresave, maClPresave, nullptr },
  { MENU_ITEM_CL_COOLDOWN, mvClCooldown, maClCooldown, nullptr },
  { MENU_ITEM_CL_SWAP, mvClSwap, maClSwap, nullptr },
  { MENU_ITEM_CL_NEAR, mvClNear, maClNear, nullptr },
  { MENU_ITEM_CL_BURIED, mvClBuried, maClBuried, nullptr },
  { MENU_ITEM_RENDER_TEX_CACHE, mvRnTexCache, maRnTexCache, nullptr },
  { MENU_ITEM_RENDER_CROSSHAIR, mvRnCross, maRnCross, nullptr },
  { MENU_ITEM_RENDER_RENDERER, mvRnRenderer, maRnRenderer, nullptr },
  { MENU_ITEM_RENDER_PACKET_RAYS, mvRnPacket, maRnPacket, nullptr },
  { MENU_ITEM_DISPLAY_OUTPUT_MODE, mvDpOutput, maDpOutput, nullptr },
  { MENU_ITEM_DISPLAY_SKY_TIME, mvDpSkyTime, maDpSkyTime, nullptr },
  { MENU_ITEM_DISPLAY_INTERLACE, mvDpInterlace, maDpInterlace, nullptr },
  { MENU_ITEM_DISPLAY_BRIGHTNESS, mvDpBright, maDpBright, nullptr },
  { MENU_ITEM_DISPLAY_INVERT, mvDpInvert, maDpInvert, nullptr },
  { MENU_ITEM_WIFI_MODE, mvWfMode, nullptr, nullptr },
  { MENU_ITEM_WIFI_PORTAL, mvWfPortal, maWfPortal, nullptr },
  { MENU_ITEM_WIFI_MODE_APSTA, mvWfMode0, maWfMode0, nullptr },
  { MENU_ITEM_WIFI_MODE_AP, mvWfMode1, maWfMode1, nullptr },
  { MENU_ITEM_WIFI_MODE_STA, mvWfMode2, maWfMode2, nullptr },
  { MENU_ITEM_WIFI_SCAN, nullptr, maWfScan, nullptr },
  { MENU_ITEM_WIFI_RECONNECT, nullptr, maWfReconnect, nullptr },
  { MENU_ITEM_LOG_SHOW_SESSION, nullptr, maLgShow, nullptr },
  { MENU_ITEM_LOG_RECORD, mvLgRecord, maLgRecord, nullptr },
  { MENU_ITEM_LOG_WS, mvLgWs, maLgWs, nullptr },
  { MENU_ITEM_LOG_ENABLED, mvLgEnabled, maLgEnabled, nullptr },
  { MENU_ITEM_LOGCAT_CHUNK, mvLcChunk, maLcChunk, nullptr },
  { MENU_ITEM_LOGCAT_SLOT, mvLcSlot, maLcSlot, nullptr },
  { MENU_ITEM_LOGCAT_POOL, mvLcPool, maLcPool, nullptr },
  { MENU_ITEM_LOGCAT_FPS, mvLcFps, maLcFps, nullptr },
  { MENU_ITEM_LOGCAT_OLED, mvLcOled, maLcOled, nullptr },
  { MENU_ITEM_LOGCAT_DEBUG, mvLcDebug, maLcDebug, nullptr },
  { MENU_ITEM_LOGCAT_OTHER, mvLcOther, maLcOther, nullptr },
  { MENU_ITEM_LOG_WIPE_CONFIRM, nullptr, maLgWipeConfirm, nullptr },
  { MENU_ITEM_LOG_LIMIT, mvLgLimit, maLgLimit, nullptr },
  { MENU_ITEM_LOG_PX1_WINDOW, mvLgWindow, maLgWindow, nullptr },
  { MENU_ITEM_LOG_PX1_TABLE, mvLgTable, maLgTable, nullptr },
  { MENU_ITEM_LOG_USAGE, mvLgUsage, maLgUsage, nullptr },
  { MENU_ITEM_LOG_COMPRESS_ALL, nullptr, maLgCompressAll, nullptr },      // V63gf
  { MENU_ITEM_LOG_COMPRESS_PICK, nullptr, maLgCompressPick, nullptr },
  { MENU_ITEM_LOG_RECOMPRESS_ALL, nullptr, maLgRecompressAll, nullptr },
  { MENU_ITEM_LOG_UNCOMPRESS_ALL, nullptr, maLgUncompressAll, nullptr },
  { MENU_ITEM_FLASH_FREE, mvFlashFree, maFlashFree, nullptr },
  { MENU_ITEM_LOG_TRIM_CANCEL, nullptr, maLgTrimCancel, nullptr },
  { MENU_ITEM_LOG_TRIM_CONFIRM, nullptr, maLgTrimConfirm, nullptr },
  { MENU_ITEM_OTHERS_ABOUT, nullptr, maOtAbout, nullptr },
  { MENU_ITEM_OTHERS_MEMORY, nullptr, maOtMemory, nullptr },
  { MENU_ITEM_OTHERS_RESET, nullptr, maOtReset, nullptr },
  { MENU_ITEM_EXP_PX1_BENCH, mvExPx1Bench, maExPx1Bench, nullptr },
  { MENU_ITEM_EXP_USB_HOST, mvExUsbHost, maExUsbHost, nullptr },
  { MENU_ITEM_EXP_DEMO_MODE, mvExDemoMode, maExDemoMode, nullptr },
  { MENU_ITEM_EXP_RESET_SETTINGS, nullptr, maExSettings, nullptr },
  { MENU_ITEM_EXP_RESET_SETTINGS_LOGS, nullptr, maExSettingsLogs, nullptr },
  { MENU_ITEM_EXP_FACTORY_RESET, nullptr, maExFactory, nullptr },
  { MENU_ITEM_ERASE_CANCEL, nullptr, maEraseCancel, nullptr },
  { MENU_ITEM_ERASE_CONFIRM, nullptr, maEraseConfirm, mlEraseConfirm },
  { MENU_ITEM_OLED2_GAMEPLAY, mvO2Gameplay, maO2Gameplay, nullptr },
  { MENU_ITEM_OLED2_DEMO, mvO2Demo, maO2Demo, nullptr },
  { MENU_ITEM_OLED2_PROBE, mvO2Probe, maO2Probe, nullptr },
  { MENU_ITEM_OLED2_SET_APPLY, mvO2Apply, maO2Apply, nullptr },     // V63ia
  { MENU_ITEM_OLED2_SET_BACK, mvO2SetBack, nullptr, nullptr },
};
#undef MENU_VAL
#undef MENU_ACT
#undef MENU_FMT

static bool menuSettingFor(MenuItemId id, MenuSetting& out) {
  for (unsigned i = 0; i < sizeof(menu_settings) / sizeof(menu_settings[0]); ++i) {
#if defined(ARDUINO_ARCH_ESP8266) || defined(ARDUINO_ARCH_ESP32)
    memcpy_P(&out, &menu_settings[i], sizeof(out));
#else
    out = menu_settings[i];
#endif
    if (out.id == id) return true;
  }
  return false;
}

static void menuBuildItems(DeviceMenuItem* items, char values[8][20], int& count) {
  count = menuItemCountForState();
  if (menu_cursor >= count) menu_cursor = (int8_t)(count > 0 ? count - 1 : 0);   // V63ia: before the window is placed
  if (menu_cursor < 0) menu_cursor = 0;
  menu_window_base = menuWindowBaseFor(count);
  if (app_state == STATE_MENU_LOG_FILES) {
    if (!menu_log_file_count) {
      platformFlashCopy(menu_label_pool[0], sizeof(menu_label_pool[0]), platformFlashP("No Saved Logs"));
      menuSetItem(items[0], menu_label_pool[0], nullptr);
      menuSetItem(items[1], menuLabelForRow(1), nullptr);
    } else {
      for (unsigned i = 0; i < menu_log_file_count; ++i) {
        const char* digits = menu_log_files[i] + 8;
        const size_t nl = strlen(menu_log_files[i]);   // V63gf: the extension shows which logs are compressed
        platformSnprintf(values[i], sizeof(values[i]), "#%.6s %s", digits, nl > 3 ? menu_log_files[i] + nl - 3 : "");
        platformFlashCopy(menu_label_pool[i & 7], sizeof(menu_label_pool[0]), platformFlashP("Session"));
        menuSetItem(items[i], menu_label_pool[i & 7], values[i]);
      }
      menuSetItem(items[menu_log_file_count], menuLabelForRow((int)menu_log_file_count), nullptr);
    }
    return;
  }
  const int base = menu_window_base;
  for (int i = base; i < count && i < base + MENU_WINDOW; ++i) {
    const int k = i - base;                            // V63ia: slot in the window (i & 7 is also unique within it)
    const char* label = nullptr;
    const char* value = nullptr;
    const MenuItemId id = menuTftItemIdForIndex(i);
    MenuSetting st;
    if (id == MENU_ITEM_OLED2_SET_ROW) {               // V63ia: the demo HUD's own label and value text
      oled2::rowText(oled2::menuRowAt(i), oled2::live, oled2::spiAvailable(), menu_label_pool[i & 7], sizeof(menu_label_pool[0]),
                     values[k], sizeof(values[k]));
      label = menu_label_pool[i & 7]; value = values[k];
    } else if (menuSettingFor(id, st)) {
      if (st.value) value = st.value(values[k], sizeof(values[k]));
      if (value && menuViewLocked(id)) {
        if (value != values[k]) {
          platformSnprintf(values[k], sizeof(values[k]), "%s", value);
          value = values[k];
        }
        const size_t len = strlen(values[k]);
        if (len + 2 < sizeof(values[k])) { values[k][len] = ' '; values[k][len + 1] = '*'; values[k][len + 2] = 0; }
      }
      if (st.label) label = st.label(menu_label_pool[i & 7], sizeof(menu_label_pool[0]));
    }
    menuSetItem(items[k], label ? label : menuLabelForRow(i), value);
  }
}

// Emit one concise diagnostic when the highlighted menu item changes. The
// renderer calls this repeatedly, so the state/cursor guard prevents log spam.
static void menuLogSelectionHint() {
  static int8_t last_state = -1;
  static int8_t last_cursor = -1;
  if (last_state == (int8_t)app_state && last_cursor == menu_cursor) return;
  last_state = (int8_t)app_state;
  last_cursor = menu_cursor;
  menu_history_scroll = 0;

  const MenuItemId cur_id = menuTftItemIdForIndex(menu_cursor);
  if (app_state == STATE_MENU_PLAY && (menu_cursor == 0 || menu_cursor == 2)) {
    refreshSavedWorldFlag();
    if (!fs_ready) platformLog("[FLASH] ERROR | Flash offline\n");
    else if (saved_world_exists) platformLog("[FLASH] OK | Save exists\n");
    else platformLog("[FLASH] OK | Empty slot\n");
  } else if (app_state == STATE_MENU_NEW_WORLD && cur_id == MENU_ITEM_NEW_WORLD_START) {
    refreshSavedWorldFlag();
    if (!fs_ready) platformLog("[FLASH] ERROR | Flash offline\n");
    else if (saved_world_exists) platformLog("[FLASH] WARN | Slot will be replaced\n");
    else platformLog("[FLASH] OK | New slot\n");
  } else if (app_state == STATE_MENU_ENGINE && cur_id == MENU_ITEM_ENGINE_SLAB_POOL) {
    int heap_slots = 0, win_limit = 0;
    const int loadable = menuPoolCapacity(heap_slots, win_limit);
    const unsigned slot_bytes = (unsigned)sizeof(SubChunk);
    if (cfg.max_pool_slots) {
      const unsigned estimate = (unsigned)cfg.max_pool_slots * slot_bytes;
      platformLog("[MEM] Slab cap: %u KB | max %d/%d slots | heap %u KB\n",
                  (estimate + 1023U) / 1024U, loadable, heap_slots, (unsigned)(platformFreeHeap() / 1024U));
    } else {
      platformLog("[MEM] Slab cap: AUTO | max %d/%d slots | heap %u KB\n",
                  loadable, heap_slots, (unsigned)(platformFreeHeap() / 1024U));
    }
  } else if (app_state == STATE_MENU_ENGINE && cur_id == MENU_ITEM_NEW_WORLD_HORIZ_SIZE) {
    int heap_slots = 0, win_limit = 0;
    const int loadable = menuPoolCapacity(heap_slots, win_limit);
    platformLog("[MEM] Horiz %uX%u | max %d/%d slots (%d in heap)\n",
                (unsigned)cfg.cols_xz * 8U, (unsigned)cfg.cols_xz * 8U, loadable, win_limit, heap_slots);
  } else if (app_state == STATE_MENU_ENGINE && cur_id == MENU_ITEM_ENGINE_REGION_CACHE) {
    platformLog("[MEM] Region cache: %u | %u B\n",
                (unsigned)regionstore::configuredCache(), (unsigned)regionstore::cacheBytes());
  } else if (app_state == STATE_MENU_WIFI && cur_id == MENU_ITEM_WIFI_MODE) {
    if (cfg.wifi_mode == 0) platformLog("[WIFI] Mode: AP+STA\n");
    else if (cfg.wifi_mode == 1) platformLog("[WIFI] Mode: AP only\n");
    else platformLog("[WIFI] Mode: STA only\n");
  } else if (app_state == STATE_MENU_WIFI && cur_id == MENU_ITEM_WIFI_RECONNECT) {
    platformLog("[WIFI] STA: %s\n", ws_ctrl.sta_ip_str);
  }
}

static const char* menuTitleForState() {   // V63dv: titles in flash, copied into one buffer
  static char t[24];   // V63eo: "Minespclone  V63eo" (main), "Minespclone V63eo" (About): the running version at a glance
  const char* p;
  if (menuViewingAbout()) p = platformFlashP("Minespclone " MINESPCLONE_VERSION);
  else p = app_state == STATE_MENU_MAIN ? platformFlashP("Minespclone  " MINESPCLONE_VERSION) :
         app_state == STATE_MENU_PLAY ? platformFlashP("PLAY GAME") :
         app_state == STATE_MENU_NEW_WORLD ? platformFlashP("NEW WORLD") :
         app_state == STATE_MENU_ENGINE ? platformFlashP("ENGINE SETTINGS") :
         app_state == STATE_MENU_RENDER ? platformFlashP("RENDER SETTINGS") :
         app_state == STATE_MENU_DISPLAY ? platformFlashP("DISPLAY SETTINGS") :
         app_state == STATE_MENU_WIFI ? platformFlashP("WI-FI SETTINGS") :
         app_state == STATE_MENU_LOG_SETTINGS ? platformFlashP("LOG SETTINGS") :
         app_state == STATE_MENU_LOG_CATEGORIES ? platformFlashP("LOG CATEGORIES") :
         app_state == STATE_MENU_LOG_STORAGE ? platformFlashP("LOG STORAGE") :
         app_state == STATE_MENU_LOG_TRIM_CONFIRM ? platformFlashP("DELETE OLD LOGS?") :
         app_state == STATE_MENU_LOG_CONVERT ? platformFlashP("CONVERT LOGS") :
         app_state == STATE_MENU_WIFI_MODE ? platformFlashP("WI-FI MODE") :
         app_state == STATE_MENU_OTHERS ? platformFlashP("OTHERS") :
         app_state == STATE_MENU_EXPERIMENTAL ? platformFlashP("EXPERIMENTAL") :
         app_state == STATE_MENU_OLED_SPECIAL ? platformFlashP("OLED SPECIAL") :
         app_state == STATE_MENU_OLED2_SETTINGS ? platformFlashP("GREY SETTINGS") :
         app_state == STATE_MENU_CHUNK_LOADING ? platformFlashP("CHUNK LOADING") :   // V64i
         app_state == STATE_MENU_ERASE_CONFIRM ? (menu_erase_level == 3 ? platformFlashP("FACTORY RESET?") :
                                                  menu_erase_level == 2 ? platformFlashP("SETTINGS+LOGS?") : platformFlashP("RESET SETTINGS?")) :
         app_state == STATE_MENU_LOG_FILES ? (log_pick_mode ? platformFlashP("PICK A LOG") : platformFlashP("SAVED LOGS")) : platformFlashP("WIPE LOGS?");
  platformFlashCopy(t, sizeof t, p);
  if (app_state == STATE_MENU_OLED2_SETTINGS && oled2::menu_page != oled2::PAGE_MAIN)   // V63ia: a plane's page
    snprintf_P(t, sizeof t, PSTR("PLANE %u ROWS"), (unsigned)oled2::menu_page);
  return t;
}

static void menuRenderDiagFinish(uint32_t startedUs, const char* kindP) {   // V63dv: kindP is a flash string
  const uint32_t elapsedUs = (uint32_t)(micros() - startedUs);
  static uint32_t maxElapsedUs = 0;
  static uint32_t lastReportMs = 0;
  if (elapsedUs > maxElapsedUs) maxElapsedUs = elapsedUs;
  const uint32_t nowMs = millis();
  // Keep the diagnostic quiet during rapidly refreshed log/status views while
  // still reporting unusually slow draws immediately.
  if ((uint32_t)(nowMs - lastReportMs) >= 1000U || elapsedUs >= 50000U) {
    char kind[14]; platformFlashCopy(kind, sizeof kind, kindP);
    platformSerialPrintf("[MENU-RENDER] %s total=%lu us max=%lu us heap=%u\n",
                  kind, (unsigned long)elapsedUs, (unsigned long)maxElapsedUs,
                  (unsigned)ESP.getFreeHeap());
    lastReportMs = nowMs;
  }
  MinespcloneDiag::setStageQuiet(MinespcloneDiag::STAGE_MENU_RENDER_DONE);
}

static void wifiManagerStartScan() {
  // Scanning requires a station-capable mode. Keep the control AP available
  // while scanning, even when the saved mode is AP-only or has no STA SSID.
  WiFi.mode(WIFI_AP_STA);
  WiFi.softAP(AP_SSID, AP_PASS);
  WiFi.scanDelete();
  wifi_scan_count = 0;
  wifi_scan_cursor = 0;
  wifi_scan_state = 1;
  wifi_scan_started_ms = millis();
  wifi_ui_page = 1;
  menu_dirty = true;
  menu_sync_req = true;
  const int8_t started = (int8_t)WiFi.scanNetworks(true, true);
  if (started == -2) {
    wifi_scan_state = 3;
    menu_dirty = true;
  }
}

static void wifiManagerPollScan() {
  if (app_state != STATE_MENU_WIFI || wifi_ui_page != 1 || wifi_scan_state != 1) return;
  const int16_t result = (int16_t)WiFi.scanComplete();
  if (result >= 0) {
    wifi_scan_count = 0;
    if (!wifi_scan_ssids) wifi_scan_ssids = (char (*)[32])malloc(12U * 32U);
    const unsigned limit = !wifi_scan_ssids ? 0U : result > 12 ? 12U : (unsigned)result;
    for (unsigned i = 0; i < limit; ++i) {
      String name = WiFi.SSID(i);
      if (!name.length()) continue;
      const unsigned slot = wifi_scan_count++;
      platformSnprintf(wifi_scan_ssids[slot], sizeof(wifi_scan_ssids[slot]), "%s", name.c_str());
      wifi_scan_rssi[slot] = (int8_t)WiFi.RSSI(i);
#if defined(ESP8266)
      wifi_scan_locked[slot] = WiFi.encryptionType(i) != ENC_TYPE_NONE;
#else
      wifi_scan_locked[slot] = WiFi.encryptionType(i) != WIFI_AUTH_OPEN;
#endif
    }
    WiFi.scanDelete();
    wifi_scan_state = 2;
    wifi_scan_cursor = 0;
    menu_dirty = true;
    menu_sync_req = true;
  } else if (result == -2 || (uint32_t)(millis() - wifi_scan_started_ms) > 15000U) {
    WiFi.scanDelete();
    wifi_scan_state = 3;
    wifi_scan_count = 0;
    menu_dirty = true;
    menu_sync_req = true;
  }
}

static void wifiManagerBeginPassword(unsigned index) {
  if (index >= wifi_scan_count) return;
  platformSnprintf(wifi_candidate_ssid, sizeof(wifi_candidate_ssid), "%s", wifi_scan_ssids[index]);
  wifi_password_input[0] = '\0';
  wifi_keyboard_key = 0;
  wifi_password_cursor = 0;
  wifi_clear_armed = false;
  wifiCaretRestart();
  wifi_keyboard_upper = false;
  wifi_keyboard_numbers = false;
  wifi_keyboard_symbols = false;
  wifi_keyboard_lock = false;
  wifi_password_visible = false;
  wifi_manager_connect_state = 0;
  wifi_ui_page = 2;
  menu_dirty = true;
  menu_sync_req = true;
}

static void wifiManagerConnectCandidate() {
  if (!wifi_candidate_ssid[0]) return;
  WiFi.scanDelete();
  WiFi.disconnect(false);
  WiFi.persistent(false);
#if defined(ESP8266)
  WiFi.setSleepMode(WIFI_NONE_SLEEP);
#else
  WiFi.setSleep(false);
#endif
  // Keep the local control AP alive in AP+STA mode. STA-only mode remains STA.
  if (cfg.wifi_mode == 2) {
    WiFi.mode(WIFI_STA);
  } else {
    WiFi.mode(WIFI_AP_STA);
    WiFi.softAP(AP_SSID, AP_PASS);
  }
  ws_ctrl.sta_connected = false;
  ws_ctrl.sta_connecting = true;
  ws_ctrl.sta_failed = false;
  ws_ctrl.sta_start_ms = millis();
  platformSnprintf(ws_ctrl.sta_ip_str, sizeof(ws_ctrl.sta_ip_str), "Connecting...");
  wifi_candidate_pending = true;
  wifi_manager_connect_state = 1;
  wifi_ui_page = 3;
  WiFi.begin(wifi_candidate_ssid, wifi_password_input);
  platformLog("[WIFI] Connecting to selected network: %.31s\n", wifi_candidate_ssid);
  menu_dirty = true;
  menu_sync_req = true;
}

// V63bw: the keyboard is the table in keyboard_layout.h. Selection = key index, actions go by key kind, navigation is
// spatial on the lines of the display the menu is on.
static uint8_t wifiKeyboardPage() { return kb::page(wifi_keyboard_numbers, wifi_keyboard_symbols); }
static bool wifiKeyboardNavigate(int dx, int dy) {
  const bool moved = kb::navigate(WIFI_KB_OLED ? kb::OLED_LINES : kb::TFT_LINES, wifiKeyboardPage(), wifi_keyboard_key, dx, dy);
  if (moved) wifi_clear_armed = false;
  return moved;
}
static void wifiKeyboardSnap() { kb::snap(wifiKeyboardPage(), wifi_keyboard_key); }
static void wifiKeyboardType(char ch) {   // V63bx: inserts at the cursor
  kb::insertAt(wifi_password_input, sizeof(wifi_password_input), wifi_password_cursor, ch);
}

static void wifiManagerKeyboardAction() {
  wifiCaretRestart();
  const kb::Key key = kb::keyAt(wifi_keyboard_key < kb::KEY_COUNT ? wifi_keyboard_key : 0);
  const uint8_t pg = wifiKeyboardPage();
  const bool clearWasArmed = wifi_clear_armed;
  wifi_clear_armed = false;
  switch (key.kind) {
    case kb::CLR:   // first press arms ("OK?"), the second clears
      if (clearWasArmed) { wifi_password_input[0] = '\0'; wifi_password_cursor = 0; }
      else { wifi_clear_armed = true; wifi_clear_armed_at = millis(); }
      break;
    case kb::SHOW: wifi_password_visible = !wifi_password_visible; break;
    case kb::BKSP: kb::eraseAt(wifi_password_input, wifi_password_cursor, true); break;    // before the cursor
    case kb::FDEL: kb::eraseAt(wifi_password_input, wifi_password_cursor, false); break;   // after the cursor
    case kb::LEFT: if (wifi_password_cursor > strlen(wifi_password_input)) wifi_password_cursor = (uint8_t)strlen(wifi_password_input);
                   if (wifi_password_cursor) --wifi_password_cursor; break;
    case kb::RIGHT: if (wifi_password_cursor < strlen(wifi_password_input)) ++wifi_password_cursor; break;
    case kb::HOME: wifi_password_cursor = 0; break;
    case kb::END: wifi_password_cursor = (uint8_t)strlen(wifi_password_input); break;
    case kb::MODE:   // ?123: abc -> 123, and 123/SYM -> abc
      wifi_keyboard_lock = false;
      if (wifi_keyboard_numbers || wifi_keyboard_symbols) { wifi_keyboard_numbers = false; wifi_keyboard_symbols = false; }
      else { wifi_keyboard_numbers = true; wifi_keyboard_symbols = false; }
      break;
    case kb::BACK:   // discard this password and return to the scan list
      wifi_password_input[0] = '\0'; wifi_password_cursor = 0; wifi_ui_page = 1; wifi_keyboard_key = 0;
      break;
    case kb::SPACE: wifiKeyboardType(' '); break;
    case kb::DONE: wifiManagerConnectCandidate(); return;
    case kb::SHIFT:
      // Shift on every page. Press once: one-shot (ABC: next letter uppercase; 123: SYM layer for one symbol).
      // Press again while it is on: locked. Press once more: off.
      if (pg == kb::PAGE_ABC) {
        if (!wifi_keyboard_upper) { wifi_keyboard_upper = true; wifi_keyboard_lock = false; }
        else if (!wifi_keyboard_lock) wifi_keyboard_lock = true;
        else { wifi_keyboard_upper = false; wifi_keyboard_lock = false; }
      } else if (pg == kb::PAGE_NUM) {                                 // 123 -> SYM (one symbol)
        wifi_keyboard_numbers = false; wifi_keyboard_symbols = true; wifi_keyboard_lock = false;
      } else if (!wifi_keyboard_lock) {                                // SYM one-shot -> locked
        wifi_keyboard_lock = true;
      } else {                                                         // SYM locked -> 123
        wifi_keyboard_symbols = false; wifi_keyboard_numbers = true; wifi_keyboard_lock = false;
      }
      break;
    case kb::CHAR: {
      const char ch = kb::charOf(key, pg, wifi_keyboard_upper);
      if (!ch || strlen(wifi_password_input) >= sizeof(wifi_password_input) - 1) break;
      wifiKeyboardType(ch);
      if (pg == kb::PAGE_ABC) { if (!wifi_keyboard_lock) wifi_keyboard_upper = false; }
      else if (pg == kb::PAGE_SYM && !wifi_keyboard_lock) { wifi_keyboard_symbols = false; wifi_keyboard_numbers = true; }
      break;
    }
  }
  menu_dirty = true;
  menu_sync_req = true;
}

static void wifiManagerHandleInput(int nav_dir, int adj_dir, bool select_pressed) {
  if (wifi_ui_page == 1 && wifi_scan_state == 1) {
    if (select_pressed) {
      WiFi.scanDelete(); wifiScanRelease();
      wifi_scan_state = 0;
      wifi_ui_page = 0;
      menu_cursor = menuRowOfItem(MENU_ITEM_WIFI_SCAN); menu_scroll_direction = 0;
      applyWifiConfig();
      menu_dirty = true;
    }
    menu_sync_req = true;
    return;
  }
  if (wifi_ui_page == 1) {
    const int total = (int)wifi_scan_count + 2;
    if (nav_dir) {
      wifi_scan_cursor = (int8_t)((wifi_scan_cursor + nav_dir + total) % total);
      menu_dirty = true;
    }
    if (select_pressed) {
      if ((unsigned)wifi_scan_cursor < wifi_scan_count) wifiManagerBeginPassword((unsigned)wifi_scan_cursor);
      else if ((unsigned)wifi_scan_cursor == wifi_scan_count) wifiManagerStartScan();
      else { WiFi.scanDelete(); wifiScanRelease(); wifi_ui_page = 0; menu_cursor = menuRowOfItem(MENU_ITEM_WIFI_SCAN); menu_scroll_direction = 0; applyWifiConfig(); menu_dirty = true; }
    }
    menu_sync_req = true;
    return;
  }
  if (wifi_ui_page == 2) {
    if (nav_dir || adj_dir) {   // V63bv: spatial, nearest key in the pressed direction
      if (wifiKeyboardNavigate(nav_dir ? 0 : adj_dir, nav_dir)) menu_dirty = true;
    }
    if (select_pressed) { wifiManagerKeyboardAction(); if (wifi_ui_page == 2) wifiKeyboardSnap(); }
    menu_sync_req = true;
    return;
  }
  if (wifi_ui_page == 3) {
    if (select_pressed) { wifi_ui_page = 0; menu_cursor = menuRowOfItem(MENU_ITEM_WIFI_SCAN); menu_scroll_direction = 0; menu_dirty = true; menu_sync_req = true; }
    return;
  }
}

#include "device_ui_tft.h"   // ST7735 menu, Wi-Fi manager, save progress and gameplay HUD (V63cs)
#include "device_ui_oled.h"  // SSD1306 menu canvas, special screens and gameplay (V63cs)
#include "device_mem_view.h" // V63gd: Others > Memory view pages

static void drawSplashScreen() {
  // V63bq OLED splash: drawn with the menu canvas (same fonts as every other OLED screen; previewable on the host).
  if (displayHasOled() && oled_ready && ensureOledMenuCanvas()) {
    const deviceOledScreens::SplashView v{MINESPCLONE_VERSION, (int)(ESP.getFreeHeap() / 1024U), displayModeName()};
    deviceOledScreens::renderSplash(oled_menu_canvas, v);
    oledMenuPresent();
  }
  if (!displayHasTft()) return;
  {
  // V63bq TFT splash: an isometric grass block, the title, a version pill and a status line.
  const uint16_t bg = rgb565(8, 12, 21);
  lcd.fillScreen(bg);
  {
    tftGrassBlock(64, 6, 24, 26, 0, SCREEN_H);          // V63dd: same block, now shared with the About logo
  }
  {
    // V63br: dim terrain skyline behind the lower text (same profile as the OLED splash, 8 px columns, 5 px steps).
    static const uint8_t h[16] = {3, 3, 4, 4, 3, 2, 2, 3, 4, 5, 5, 4, 3, 3, 4, 3};
    for (int col = 0; col < 16; ++col) {
      const int top = SCREEN_H - h[col] * 5;
      for (int y = top; y < SCREEN_H; ++y) for (int x = col * 8; x < col * 8 + 8; ++x) {
        const unsigned k = (unsigned)((x * 31 + y * 17) ^ (x * y)) & 7U;
        uint16_t c;
        if (y < top + 2) c = k == 0 ? rgb565(28, 62, 30) : rgb565(36, 78, 38);            // grass line
        else c = k == 0 ? rgb565(24, 18, 14) : k == 1 ? rgb565(40, 31, 23) : rgb565(32, 25, 19);   // dirt
        lcd.drawPixel(x, y, c);
      }
    }
  }
  {
    static const char title_P[] PROGMEM = "MINESPCLONE";        // V63dn: flash, copied to the stack to draw
    char title[sizeof title_P]; platformFlashCopy(title, sizeof title, title_P);
    font_load(&font_kouzuNx8, 1);
    const int tw = font_width(title);                       // V63br: title in the bigger Nx8 font
    menuFontDrawTft(title, (SCREEN_W - tw) / 2, 66, TFT_WHITE, bg, 0, SCREEN_W, &font_kouzuNx8);
    static const char ver_P[] PROGMEM = MINESPCLONE_VERSION;
    char ver[sizeof ver_P]; platformFlashCopy(ver, sizeof ver, ver_P);
    const int w = menuFontWidth(ver) + 10, x = (SCREEN_W - w) / 2, y = 80;
    const uint16_t pill = rgb565(34, 197, 94);
    lcd.fillRect(x + 1, y, w - 2, 12, pill); lcd.fillRect(x, y + 1, w, 10, pill);
    deviceUiDrawText(ver, x + 5, y + 2, rgb565(6, 30, 14), pill);
    static const char sub_P[] PROGMEM = "ESP voxel engine";
    char sub[sizeof sub_P]; platformFlashCopy(sub, sizeof sub, sub_P);
    deviceUiDrawText(sub, (SCREEN_W - menuFontWidth(sub)) / 2, 98, rgb565(140, 160, 190), bg);
    char info[32];
    platformSnprintf(info, sizeof info, "%u KB free  loading...", (unsigned)(ESP.getFreeHeap() / 1024));
    deviceUiDrawText(info, (SCREEN_W - menuFontWidth(info)) / 2, 112, rgb565(90, 100, 120), bg);
  }
  }
}

// V63by: caret blink on the password keyboard. Only the caret changes, so the OLED canvas is redrawn (cheap) and the
// TFT gets just the caret column (a full TFT redraw twice a second would flicker).
static void wifiCaretBlinkTick() {
  if (app_state != STATE_MENU_WIFI || wifi_ui_page != 2) return;
  if (wifi_clear_armed && (uint32_t)(millis() - wifi_clear_armed_at) >= WIFI_CLEAR_ARM_MS) {   // V63cb: CLR times out
    wifi_clear_armed = false; menu_dirty = true;
  }
  if (menu_dirty) return;
  const bool on = wifiCaretOn(millis());
  if (wifi_caret_shown == (int8_t)on) return;
  if (menuOnOled() && (oled_ready || !displayHasOled())) renderOledMenuScreen();
  if (displayHasTft() && (!menuOnOled() || displayHasOled())) {
    deviceUiKeyboard::State st = {wifi_keyboard_upper != 0, wifi_keyboard_numbers != 0, wifi_keyboard_symbols != 0,
                                  wifi_password_visible != 0, wifi_keyboard_key, wifi_candidate_ssid, wifi_password_input,
                                  wifi_keyboard_lock, wifi_password_cursor, on, wifi_clear_armed};
    lcd.startWrite(); deviceUiKeyboard::drawCaret(wifiKeyboardTftBackend, st, on); lcd.endWrite();
  }
  wifi_caret_shown = (int8_t)on;
}

static void renderMenuScreen() {
  // V63dz: the 2-bit demo owns the OLED until a key is pressed; any 2-bit gameplay session ends on the first menu frame.
  if (oled2::demoActive() || oled2::probeActive()) { menu_dirty = false; menu_status_dirty = false; menu_console_dirty = false; return; }
  if (oled2::sessionActive()) oled2::sessionEnd();
  const bool oledMenu = menuOnOled();
  wifiCaretBlinkTick();
  if (oledMenu) oledMenuAnimationTick(millis());
  if (!oledMenu) {
    if (!menu_dirty) {
      if (menu_status_dirty || menu_console_dirty) renderMenuScreenTft();
      return;
    }
  } else if (!menu_dirty) return;
  menuLogSelectionHint();
  if (displayHasOled()) {
    if (oled_ready) {
      menu_dirty = false;
      renderOledMenuScreen();
      if (displayHasTft()) {
        // Dual display: each panel gets its native layout, compact OLED menu plus the full TFT menu/footer.
        menu_dirty = true;
        renderMenuScreenTft();
      }
    } else if (displayHasTft()) {
      renderMenuScreenTft();   // the OLED failed to start: keep the TFT menu instead of a blank preview
    } else {
      menu_dirty = false;
    }
    return;
  }
  if (MINESPCLONE_OLED_MENU_PREVIEW) { menu_dirty = false; renderOledMenuScreen(); return; }
  renderMenuScreenTft();
}

// Navigation driven by the descriptor of the selected row: ENTER_MENU opens its page, BACK returns to its target page and
// puts the cursor on the row that leads here. Entering a page may run a small hook (Play Game refreshes the saved-world flag).
static void menuEnterPage(MenuPageId page) {
  if (page == MENU_PAGE_PLAY_GAME) {
    refreshSavedWorldFlag();
    app_state = STATE_MENU_PLAY;
    menu_cursor = saved_world_exists ? 2 : 3;
  } else {
    if (page == MENU_PAGE_WIFI_SETTINGS) { wifi_ui_page = 0; wifiScanRelease(); }
    if (page == MENU_PAGE_LOG_FILES) menuLogRefreshFiles();
    if (page == MENU_PAGE_LOG_STORAGE) menuLogRefreshUsage();
    if (page == MENU_PAGE_OLED2_SETTINGS) { oled2::settingsLoad(); oled2::live = oled2::saved; oled2::menu_page = oled2::PAGE_MAIN; }   // V63ia: from the saved settings
    if(page==MENU_PAGE_NEW_WORLD){cfg.world_h=cfg.world_slot<3?32:64;SavedWorldMeta m={};if(cfg.world_slot>=3&&readSavedWorldMeta(m))cfg.world_h=m.world_h;}
    app_state = menuStateForPage(page);
    menu_cursor = page == MENU_PAGE_WIFI_MODE && cfg.wifi_mode < 3 ? cfg.wifi_mode : 0;   // V63cg: on the current mode
    const int count = menuItemCountForState();
    while (menu_cursor + 1 < count && menuViewLocked(menuTftItemIdForIndex(menu_cursor))) ++menu_cursor;
  }
  menu_scroll_direction = 0;   // V63cs: a new page has no scroll direction yet, so the OLED centres the highlight
  menu_dirty = true; menu_sync_req = true;
}
static void menuLeavePage(MenuPageId target) {
  const MenuPageId from = menuPageForState(app_state);
  if (from == MENU_PAGE_OLED2_SETTINGS) oled2::menu_page = oled2::PAGE_MAIN;   // V63ia
  if (from == MENU_PAGE_OLED2_SETTINGS && oled2::liveChanged()) {   // V63ia: Back drops what was not applied
    oled2::live = oled2::saved;
    platformLog("[OLED2] Grey Settings closed, changes dropped\n");
  }
  app_state = menuStateForPage(target);
  menu_cursor = 0;
  const int n = menuItemCountForState();
  for (int i = 0; i < n; ++i) {
    MenuDescriptor d = {};
    if (menuDescriptorForId(menuTftItemIdForIndex(i), d) && d.action == MENU_ACTION_ENTER_MENU && menuParamPage(d.parameter) == from) { menu_cursor = i; break; }
  }
  menu_scroll_direction = 0;   // V63cs: back on the parent page, the highlight is centred (unless the list ends)
  menu_dirty = true; menu_sync_req = true;
}
// Returns true when the descriptor action consumed the input.
static bool menuRunDescriptorAction(bool select_pressed) {
  if (!select_pressed) return false;
  MenuDescriptor d = {};
  if (!menuDescriptorForId(menuTftItemIdForIndex(menu_cursor), d)) return false;
  if (d.action == MENU_ACTION_ENTER_MENU) { menuEnterPage(menuParamPage(d.parameter)); return true; }
  if (d.action == MENU_ACTION_BACK) { menuLeavePage(menuParamPage(d.parameter)); return true; }
  return false;
}

// Serial trace of what the person is doing in the UI, so a capture shows the hardware really was exercised:
// which menu build (OLED or TFT), which screen shows gameplay, pages, log viewers, settings and actions.
static void uiTrace() {
  static int last_state = -1;
  static int last_kind = -1;
  static bool seen_play = false;
  const int kind = menu_show_mem_diag ? 9 : menu_show_log ? 1 : (menu_show_file_log ? 2 : (app_state == STATE_MENU_WIFI && wifi_ui_page ? 2 + wifi_ui_page : 0));
  if (last_state < 0) {
    platformLog("[UI] boot: menu on %s, gameplay output on %s\n", UI_MENU_KIND, UI_GAME_SCREEN);
  }
  if ((int)app_state == last_state && kind == last_kind) return;
  const int prev = last_state;
  last_state = (int)app_state;
  last_kind = kind;
  if (app_state == STATE_SPLASH) return;
  if (app_state == STATE_PLAYING) {
    char mode[20];
    outputModeName(output_mode, mode, sizeof(mode));
    platformLog("[UI] " MINESPCLONE_VERSION " gameplay started, shown on %s screen, output mode %u %s\n", UI_GAME_SCREEN, (unsigned)output_mode, mode);
    seen_play = true;
    return;
  }
  const char* const title = menuTitleForState();
  if (prev == (int)STATE_PLAYING && seen_play) platformLog("[UI] gameplay stopped, back in the %s menu\n", UI_MENU_KIND);
  if (menu_show_mem_diag) platformLog("[UI] %s menu | Memory diagnostics\n", UI_MENU_KIND);
  else if (menu_show_log) platformLog("[UI] %s menu | viewing live log\n", UI_MENU_KIND);
  else if (menu_show_file_log) platformLog("[UI] %s menu | viewing saved log %s (%u rows)\n", UI_MENU_KIND, menu_log_view_path, menu_saved_log_total_rows);
  else if (kind == 3) platformLog("[UI] %s menu | Wi-Fi scan list\n", UI_MENU_KIND);
  else if (kind == 4) platformLog("[UI] %s menu | Wi-Fi password keyboard\n", UI_MENU_KIND);
  else if (kind > 4) platformLog("[UI] %s menu | Wi-Fi connecting\n", UI_MENU_KIND);
  else platformLog("[UI] %s menu | page %s\n", UI_MENU_KIND, title);
}

// V63ej: 0 for a fresh key press, n for the n-th auto-repeat of a held key (Up/Down and, since V63ej, Left/Right).
static uint16_t menu_key_repeat = 0;
// Settings rows whose Left/Right may auto-repeat: numeric steppers. Toggles, cycles of heavy choices (output mode,
// renderer, cache size) and actions do not repeat; a held key there acts once.
static bool menuRowRepeats(MenuItemId id) {
  switch (id) {
    case MENU_ITEM_NEW_WORLD_SEED: case MENU_ITEM_NEW_WORLD_HORIZ_SIZE: case MENU_ITEM_NEW_WORLD_GROUND_HEIGHT:
    case MENU_ITEM_NEW_WORLD_HEIGHT: case MENU_ITEM_NEW_WORLD_WATER_LEVEL: case MENU_ITEM_ENGINE_SLAB_POOL: case MENU_ITEM_ENGINE_CHUNK_STEPS:
    case MENU_ITEM_ENGINE_RETRY_STEPS: case MENU_ITEM_RENDER_FOV: case MENU_ITEM_RENDER_RAY_STEPS:
    case MENU_ITEM_DISPLAY_BRIGHTNESS: return true;
    default: return false;
  }
}

// V63ia: a Grey Settings tuning row repeats where it does in the demo HUD (oled2::rowRepeats).
static bool menuCursorRepeats() {
  const MenuItemId id = menuTftItemIdForIndex(menu_cursor);
  if (id == MENU_ITEM_OLED2_SET_ROW) return oled2::rowRepeats(oled2::menuRowAt(menu_cursor));
  return menuRowRepeats(id);
}
// V63ia: Left/Right (Select = Right) on a Grey Settings row: the demo's own rowAdjust on `live`. No grey session runs
// here, so the change only waits for Apply. Rows can appear or hide (bit depth, Mux sync): the cursor stays on the
// row it was on, or the one before it.
static void menuO2SettingRow(int dir) {
  const uint8_t r = oled2::menuRowAt(menu_cursor);
  if (r >= oled2::R_COUNT) return;
  char label[20], before[20], after[20];
  const bool spiOk = oled2::spiAvailable();
  const uint8_t target = oled2::rowOpenTarget(r);
  if (target < oled2::R_COUNT) {                      // V63ia: "Plane k rows" opens plane k's page; its Back returns
    if (!dir || menu_key_repeat) return;              // a held key does not flip pages
    oled2::rowText(r, oled2::live, spiOk, label, sizeof label, before, sizeof before);
    oled2::menu_page = oled2::rowPage(target);
    const int at = oled2::menuIndexOfRow(target);
    menu_cursor = (int8_t)(at >= 0 ? at : 0); menu_scroll_direction = 0;
    platformLog("[UI] %s menu | %s %s\n", UI_MENU_KIND, oled2::menu_page == oled2::PAGE_MAIN ? "back from" : "open", label);
    menuRedraw();
    return;
  }
  oled2::rowText(r, oled2::live, spiOk, label, sizeof label, before, sizeof before);
  oled2::rowAdjust(r, dir, oled2::live, spiOk, menu_key_repeat);
  oled2::rowText(r, oled2::live, spiOk, label, sizeof label, after, sizeof after);
  if (strcmp(before, after) != 0)
    platformLog("[UI] %s menu | setting %s: %s -> %s%s\n", UI_MENU_KIND, label, before, after, menu_key_repeat ? " (held)" : "");
  int at = oled2::menuIndexOfRow(r);
  if (at < 0) at = oled2::menuIndexOfRow(oled2::rowStep(r, -1, oled2::live));
  if (at >= 0) menu_cursor = (int8_t)at;
  menuRedraw();
}

static void handleMenuAction(int nav_dir, int adj_dir, bool select_pressed) {
  if (oled2::probeActive()) { oled2::probeStop(); menuRedraw(); return; }   // V63ee: any key stops the SPI probe
  if (oled2::demoActive()) {   // V63ea: the tuning demo takes every key (Select asks Apply settings? Yes/No/Cancel)
    oled2::demoInput(nav_dir, adj_dir, select_pressed, menu_key_repeat);
    if (!oled2::demoActive()) menuRedraw();
    return;
  }
  if (app_state == STATE_MENU_WIFI && wifi_ui_page != 0) {
    wifiManagerHandleInput(nav_dir, adj_dir, select_pressed);
    return;
  }
  const int max_items = menuItemCountForState();
  if (logconv::visible()) {                            // V63gf: progress / result screen: Select stops or closes
    if (select_pressed) { if (logconv::running()) logconv::cancel(); else logconv::dismiss(); menuRedraw(); }
    return;
  }
  if (menu_show_mem_diag) { memViewInput(nav_dir, adj_dir, select_pressed); return; }   // V63gd: pages, scroll, menu

  // Dedicated full-screen log viewer: arrows scroll history; Space/select exits.
  if (menu_show_log) {
    const unsigned visibleRows = menuLogViewRows();
    const unsigned maxOffset = menu_console.maxHistoryOffsetFor(visibleRows);
    // Up/Down: 1 line; Left/Right: one page (older/newer). Select leaves.
    if (select_pressed) {
      menu_show_log = false;
      menu_history_scroll = 0;
      menu_dirty = true;
      menu_sync_req = true;
    } else if (nav_dir != 0 || adj_dir != 0) {
      const unsigned before = menu_history_scroll;
      const int step = nav_dir != 0 ? -nav_dir : -adj_dir * (int)visibleRows;   // positive = older
      menu_history_scroll = menuLogScrollClamp(menu_history_scroll, step, maxOffset);
      if (menu_history_scroll != before) { menu_dirty = true; menu_sync_req = true; }
    }
    return;
  }
  if (menu_show_file_log) {
    const unsigned visibleRows = menuLogViewRows();
    const unsigned totalRows = menu_saved_log_total_rows;
    const unsigned maxOffset = totalRows > visibleRows ? totalRows - visibleRows : 0U;
    if (select_pressed) {
      menu_show_file_log = false;
      menu_log_view_path[0] = '\0';
      menu_saved_log_scroll = 0;
      menu_saved_log_total_rows = 0;
      menu_dirty = true;
      menu_sync_req = true;
    } else if (nav_dir != 0 || adj_dir != 0) {
      const unsigned before = menu_saved_log_scroll;
      const int step = nav_dir != 0 ? -nav_dir : -adj_dir * (int)visibleRows;
      menu_saved_log_scroll = menuLogScrollClamp(menu_saved_log_scroll, step, maxOffset);
      if (menu_saved_log_scroll != before) { menu_dirty = true; menu_sync_req = true; }
    }
    return;
  }

  if (nav_dir != 0) {
    menu_scroll_direction = (int8_t)(nav_dir > 0 ? 1 : -1);
    do {
      menu_cursor = (menu_cursor + nav_dir + max_items) % max_items;
    } while (menuViewLocked(menuTftItemIdForIndex(menu_cursor)));
    menu_dirty = true;
    menu_sync_req = true;
  }

  if (adj_dir != 0 && menu_key_repeat && !menuCursorRepeats()) adj_dir = 0;   // V63ej
  if (adj_dir == 0 && !select_pressed) return;
  int delta = (adj_dir != 0) ? adj_dir : 1;

  if (app_state == STATE_MENU_LOG_FILES && log_pick_mode && select_pressed) {   // V63gf: pick a log to convert
    const int fileCount = (int)menu_log_file_count;
    if (menu_cursor >= 0 && menu_cursor < fileCount) {
      const char* name = menu_log_files[menu_cursor];
      uint32_t id = 0;
      if (menuLogSessionId(String(name), id)) {
        const size_t nl = strlen(name);
        const bool px1 = nl > 4 && strcmp(name + nl - 4, ".px1") == 0;
        logconv::start(px1 ? logconv::OP_RECOMPRESS : logconv::OP_COMPRESS, true, id);
      }
      menuRedraw();
    } else {
      log_pick_mode = false; menuLeavePage(MENU_PAGE_LOG_CONVERT);
      const int row = menuRowOfItem(MENU_ITEM_LOG_COMPRESS_PICK); if (row >= 0) menu_cursor = (int8_t)row;
    }
    return;
  }
  if (menuRunDescriptorAction(select_pressed)) return;
  if (app_state == STATE_MENU_MAIN) return;
  if (menuTftItemIdForIndex(menu_cursor) == MENU_ITEM_OLED2_SET_ROW) { menuO2SettingRow(delta); return; }   // V63ia
  if (app_state == STATE_MENU_LOG_FILES) {
    const int fileCount = (int)menu_log_file_count;
    if (select_pressed) {
      if (menu_cursor >= 0 && menu_cursor < fileCount) menuLogOpenSaved((unsigned)menu_cursor);
   // no files: row 0 is an informational placeholder; the Back row is a BACK descriptor
    }
  }

  MenuSetting st;
  if (menuSettingFor(menuTftItemIdForIndex(menu_cursor), st) && st.act) {
    const MenuInput in = { delta, adj_dir, select_pressed };
    char before[20] = {}, after[20] = {}, label[20] = {};
    const char* b0 = st.value ? st.value(before, sizeof(before)) : nullptr;
    if (b0 && b0 != before) { strncpy(before, b0, sizeof(before) - 1); }
    strncpy(label, menuLabelForRow(menu_cursor), sizeof(label) - 1);
    st.act(in);
    const char* a0 = st.value ? st.value(after, sizeof(after)) : nullptr;
    if (a0 && a0 != after) { strncpy(after, a0, sizeof(after) - 1); }
    if (st.value) { if (strcmp(before, after) != 0) platformLog("[UI] %s menu | setting %s: %s -> %s\n", UI_MENU_KIND, label, before, after); }
    else if (select_pressed) platformLog("[UI] %s menu | action %s\n", UI_MENU_KIND, label);
  }
}

// Shared serial remote control state (used by both menus and gameplay: $K:mask, $L:dx,dy, $A:..., $B:..., $R:..., $W:..., $T, $P).
static uint16_t serial_key_mask = 0;
static uint32_t serial_key_last_ms = 0;
static inline uint16_t activeSerialKeyMask(uint32_t now) {
  if (serial_key_mask && (uint32_t)(now - serial_key_last_ms) > 1500U) serial_key_mask = 0;
  return serial_key_mask;
}
static void dispatchSerialRemotePacket(const char* pkt, uint32_t now, bool in_gameplay,
                                       bool& mine_req, bool& place_req, bool& stop_requested, bool& menu_home) {
  if (!pkt || !pkt[0]) return;
  player.auto_demo = false;
  player.last_input_ms = now;
  if (pkt[0] == 'P' && pkt[1] == '\0') {
    Serial.println(F("P"));
    return;
  }
  if (pkt[0] == 'K' && pkt[1] == ':') {
    serial_key_mask = (uint16_t)atoi(pkt + 2);
    serial_key_last_ms = now;
    return;
  }
  if (pkt[0] == 'L' && pkt[1] == ':') {
    if (in_gameplay && !camera_hold) {
      const char* comma = strchr(pkt + 2, ',');
      if (comma) {
        ws_ctrl.pending_dyaw += atoi(pkt + 2) * 0.001f;
        ws_ctrl.pending_dpitch += atoi(comma + 1) * 0.001f;
      }
    }
    return;
  }
  if (pkt[0] == 'A' && pkt[1] == ':') {
    if (strcmp(pkt + 2, "MENU") == 0) {
      if (in_gameplay) {
        if (!stopWorldFromMenu()) platformLog("Save/stop did not complete; see [World] diagnostics\n");
        stop_requested = true;
      } else {
        menu_home = true;
      }
    } else if (pkt[2] == 'M') {
      mine_req = true;
    } else if (pkt[2] == 'P') {
      place_req = true;
    }
    return;
  }
  if (pkt[0] == 'B' && pkt[1] == ':') {
    int b = atoi(pkt + 2);
    if (b == 1) player.selected_block = BLOCK_COBBLESTONE;
    else if (b == 2) player.selected_block = BLOCK_PLANKS;
    else if (b == 3) player.selected_block = BLOCK_GRASS;
    else if (b == 4) player.selected_block = BLOCK_GLASS;
    else if (b == 5) player.selected_block = BLOCK_CACTUS;
    return;
  }
  if (pkt[0] == 'R' && pkt[1] == ':' && deviceRendererAllowed(pkt[2] - '0') && pkt[3] == '\0') {
    requested_renderer = pkt[2] - '0';
    return;
  }
  if (pkt[0] == 'W' && pkt[1] == ':') {
    unsigned w = 0; char extra;
    if (sscanf(pkt + 2, "%u%c", &w, &extra) == 1 && validPlaneWidth(w)) requested_sweep_width = w;
    return;
  }
  if (pkt[0] == 'T' && pkt[1] == '\0') {
    requested_stats_toggle = !requested_stats_toggle;
    return;
  }
}

static void updateMenuInput() {
  static uint16_t prev_ws_mask = 0;
  static uint32_t last_nav_ms = 0;
  static uint32_t nav_hold_start_ms = 0;
  static uint32_t nav_repeat_ms = 0;
  static int8_t nav_hold_dir = 0;
  static uint32_t adj_hold_start_ms = 0, adj_repeat_ms = 0;   // V63ej: Left/Right repeat too
  static int8_t adj_hold_dir = 0;
  static uint16_t repeats = 0;
  uint32_t now = millis();

  int nav_dir = 0, adj_dir = 0;
  bool sel = false;

  uint16_t km = ws_ctrl.key_mask | usbhost::keys() | activeSerialKeyMask(now); // WS + USB + Serial remote
  { int32_t dx, dy; usbhost::takeMouse(dx, dy); (void)usbhost::takePresses(); }   // not used in menus: drop them
  uint16_t rising = km & ~prev_ws_mask;
  prev_ws_mask = km;

  const bool upHeld = (km & ((1U << 0) | (1U << 8))) != 0;
  const bool downHeld = (km & ((1U << 1) | (1U << 9))) != 0;
  const int8_t heldDir = upHeld == downHeld ? 0 : (upHeld ? -1 : 1);
  if (heldDir == 0) {
    nav_hold_dir = 0;
    nav_hold_start_ms = 0;
    nav_repeat_ms = 0;
  } else if (heldDir != nav_hold_dir) {
    nav_hold_dir = heldDir;
    nav_hold_start_ms = now;
    nav_repeat_ms = now;
  }

  // One immediate step on key-down, then begin key-repeat after a deliberate
  // 500ms hold. Subsequent repeats run at 75ms intervals.
  if (rising & ((1U << 0) | (1U << 8))) nav_dir = -1;
  if (rising & ((1U << 1) | (1U << 9))) nav_dir = +1;
  bool nav_repeated = false;
  if (nav_dir == 0 && heldDir != 0 && nav_hold_start_ms != 0 &&
      (uint32_t)(now - nav_hold_start_ms) >= 500U &&
      (uint32_t)(now - nav_repeat_ms) >= 75U) {
    nav_dir = heldDir;
    nav_repeat_ms = now;
    nav_repeated = true;
  }
  if (rising & ((1U << 2) | (1U << 6))) adj_dir = -1;
  if (rising & ((1U << 3) | (1U << 7))) adj_dir = +1;
  // V63ej: Left/Right auto-repeat like Up/Down (500 ms hold, then every 75 ms), everywhere the menu takes keys:
  // settings, log viewers (a page per step), the Wi-Fi keyboard, the OLED tuning demo. handleMenuAction filters
  // the rows where a repeat would be harmful (toggles, actions, panel restarts).
  const bool leftHeld = (km & ((1U << 2) | (1U << 6))) != 0;
  const bool rightHeld = (km & ((1U << 3) | (1U << 7))) != 0;
  const int8_t adjHeld = leftHeld == rightHeld ? 0 : (leftHeld ? -1 : 1);
  if (adjHeld == 0) { adj_hold_dir = 0; adj_hold_start_ms = 0; adj_repeat_ms = 0; }
  else if (adjHeld != adj_hold_dir) { adj_hold_dir = adjHeld; adj_hold_start_ms = now; adj_repeat_ms = now; }
  bool repeated = false;
  if (adj_dir == 0 && adjHeld != 0 && adj_hold_start_ms != 0 &&
      (uint32_t)(now - adj_hold_start_ms) >= 500U && (uint32_t)(now - adj_repeat_ms) >= 75U) {
    adj_dir = adjHeld;
    adj_repeat_ms = now;
    repeated = true;
  }
  if (rising & (1U << 4)) sel = true;

  if (Serial.available() > 0) {
    if (Serial.peek() == 'S' || Serial.peek() == 'P') {
      String line = Serial.readStringUntil('\n');
      line.trim();
      if (line.startsWith("SSID=")) {
        strncpy(cfg.sta_ssid, line.substring(5).c_str(), sizeof(cfg.sta_ssid) - 1);
        cfg.sta_ssid[sizeof(cfg.sta_ssid) - 1] = '\0';
        saveConfig(); applyWifiConfig(); menu_dirty = true; menu_sync_req = true; return;
      } else if (line.startsWith("PASS=")) {
        strncpy(cfg.sta_pass, line.substring(5).c_str(), sizeof(cfg.sta_pass) - 1);
        cfg.sta_pass[sizeof(cfg.sta_pass) - 1] = '\0';
        saveConfig(); applyWifiConfig(); menu_dirty = true; menu_sync_req = true; return;
      }
    }
    static uint8_t menu_esc_state = 0;
    static bool menu_pkt_active = false;
    static char menu_pkt[48];
    static uint8_t menu_pkt_len = 0;
    while (Serial.available() > 0) {
      char c = (char)Serial.read();
      if (menu_pkt_active) {
        if (c == '\r' || c == '\n') {
          menu_pkt[menu_pkt_len] = '\0';
          bool dm = false, dp = false, ds = false, dhome = false;
          dispatchSerialRemotePacket(menu_pkt, now, false, dm, dp, ds, dhome);
          if (dhome) {
            if (wifi_ui_page == 1 || wifi_ui_page == 2) {
              WiFi.scanDelete(); wifi_password_input[0] = '\0'; applyWifiConfig();
            }
            wifi_ui_page = 0; wifiScanRelease();
            app_state = STATE_MENU_MAIN; menu_cursor = 0; menu_dirty = true; menu_sync_req = true;
          }
          menu_pkt_active = false; menu_pkt_len = 0;
        } else if ((unsigned char)c >= 32 && menu_pkt_len < sizeof(menu_pkt) - 1) {
          menu_pkt[menu_pkt_len++] = c;
        }
        continue;
      }
      if (menu_esc_state == 1) {
        if (c == '[' || c == 'O') { menu_esc_state = 2; continue; }
        menu_esc_state = 0;
      } else if (menu_esc_state == 2) {
        menu_esc_state = 0;
        if (c == 'A') nav_dir = -1;
        else if (c == 'B') nav_dir = +1;
        else if (c == 'D') adj_dir = -1;
        else if (c == 'C') adj_dir = +1;
        continue;
      }
      if (c == '$') { menu_pkt_active = true; menu_pkt_len = 0; continue; }
      if (c == 0x1B) { menu_esc_state = 1; continue; }
      if (c == 'w' || c == 'W' || c == 'i' || c == 'I') nav_dir = -1;
      else if (c == 's' || c == 'S' || c == 'k' || c == 'K') nav_dir = +1;
      else if (c == 'a' || c == 'A' || c == 'j' || c == 'J') adj_dir = -1;
      else if (c == 'd' || c == 'D' || c == 'l' || c == 'L') adj_dir = +1;
      else if (c == ' ' || c == '\r' || c == '\n' || c == 'e' || c == 'E') sel = true;
      else if (c == 'm' || c == 'M') {
        if (wifi_ui_page == 1 || wifi_ui_page == 2) {
          WiFi.scanDelete();
          wifi_password_input[0] = '\0';
          applyWifiConfig();
        }
        wifi_ui_page = 0; wifiScanRelease();
        app_state = STATE_MENU_MAIN; menu_cursor = 0; menu_dirty = true; menu_sync_req = true;
      }
    }
  }

  if ((nav_dir != 0 || adj_dir != 0 || sel) && (now - last_nav_ms > 90)) {
    last_nav_ms = now;
    // V63ej: count consecutive auto-repeats (lets the tuning demo speed up plane brightness); a fresh press resets.
    const bool rep = (repeated || nav_repeated) && (rising & 0x3DFU) == 0;   // no fresh key in this event
    repeats = rep ? (uint16_t)(repeats < 60000U ? repeats + 1U : repeats) : 0U;
    menu_key_repeat = repeats;
    handleMenuAction(nav_dir, adj_dir, sel);
    menu_key_repeat = 0;
  }
}

static void renderFrame(float fps) {
  sweep_stats = {};
  if (displayOledOnly()) { renderOledWorld(fps); return; }
  if (cfg.play_mode == 1) renderServerStatsDisplay(fps);
  else renderLcdWorld(fps);
}


#include "device_player.h"   // gameplay input -> engineStepPhysics (V63cs: was here)
