#pragma once
// TFT-first Wi-Fi manager (split from device_ui.h in Refactor v2 Phase 4): scan and password-editor state, scan polling,
// connect, the on-screen keyboard actions and the page's input handler. The screens are in device_ui_tft.h and
// device_ui_oled.h; the key layout is in keyboard_layout.h.

// TFT-first Wi-Fi manager. Scan results and editor state are fixed-size so
// opening the manager does not create a persistent heap allocation.
struct WifiUiState {
  uint8_t scan_state = 0;                      // 0=idle, 1=scanning, 2=complete, 3=failed
  uint32_t scan_started_ms = 0;
  uint8_t scan_count = 0;
  int8_t scan_cursor = 0;
  char (*scan_ssids)[32] = nullptr;            // allocated when scan results arrive, freed when the scan page closes
  int8_t scan_rssi[12] = {};
  bool scan_locked[12] = {};
  uint8_t keyboard_key = 0;                    // Selected key, index into kb::KEYS (keyboard_layout.h)
  uint8_t password_cursor = 0;                 // Caret in g_wifi_session.password_input (clamped to its length when used)
  uint32_t caret_t0 = 0;
  int8_t caret_shown = -1;                     // phase last drawn (-1 = none yet)
  bool clear_armed = false;
  uint32_t clear_armed_at = 0;
  bool keyboard_upper = false;
  bool keyboard_numbers = false;
  bool keyboard_symbols = false;
  bool keyboard_lock = false;                  // caps lock on ABC, symbol-layer lock on SYM (shift pressed twice)
  bool password_visible = false;
};
static WifiUiState g_wifi_ui;
static void wifiScanRelease() { free(g_wifi_ui.scan_ssids); g_wifi_ui.scan_ssids = nullptr; g_wifi_ui.scan_count = 0; }
// Caret blink, 500 ms on / 500 ms off, restarted (visible) by every key press on the keyboard.
static constexpr uint32_t WIFI_CARET_HALF_MS = 500;
static inline bool wifiCaretOn(uint32_t now) { return ((now - g_wifi_ui.caret_t0) / WIFI_CARET_HALF_MS) % 2 == 0; }
static inline void wifiCaretRestart() { g_wifi_ui.caret_t0 = millis(); }
// CLR needs a second press within 3 s; any other key or a move disarms it.
static constexpr uint32_t WIFI_CLEAR_ARM_MS = 3000;

static void wifiManagerStartScan() {
  // Scanning requires a station-capable mode. Keep the control AP available
  // while scanning, even when the saved mode is AP-only or has no STA SSID.
  WiFi.mode(WIFI_AP_STA);
  WiFi.softAP(AP_SSID, AP_PASS);
  WiFi.scanDelete();
  g_wifi_ui.scan_count = 0;
  g_wifi_ui.scan_cursor = 0;
  g_wifi_ui.scan_state = 1;
  g_wifi_ui.scan_started_ms = millis();
  g_wifi_session.ui_page = 1;
  menu_dirty = true;
  menu_sync_req = true;
  const int8_t started = (int8_t)WiFi.scanNetworks(true, true);
  if (started == -2) {
    g_wifi_ui.scan_state = 3;
    menu_dirty = true;
  }
}

static void wifiManagerPollScan() {
  if (app_state != STATE_MENU_WIFI || g_wifi_session.ui_page != 1 || g_wifi_ui.scan_state != 1) return;
  const int16_t result = (int16_t)WiFi.scanComplete();
  if (result >= 0) {
    g_wifi_ui.scan_count = 0;
    if (!g_wifi_ui.scan_ssids) g_wifi_ui.scan_ssids = (char (*)[32])malloc(12U * 32U);
    const unsigned limit = !g_wifi_ui.scan_ssids ? 0U : result > 12 ? 12U : (unsigned)result;
    for (unsigned i = 0; i < limit; ++i) {
      String name = WiFi.SSID(i);
      if (!name.length()) continue;
      const unsigned slot = g_wifi_ui.scan_count++;
      platformSnprintf(g_wifi_ui.scan_ssids[slot], sizeof(g_wifi_ui.scan_ssids[slot]), "%s", name.c_str());
      g_wifi_ui.scan_rssi[slot] = (int8_t)WiFi.RSSI(i);
#if defined(ESP8266)
      g_wifi_ui.scan_locked[slot] = WiFi.encryptionType(i) != ENC_TYPE_NONE;
#else
      g_wifi_ui.scan_locked[slot] = WiFi.encryptionType(i) != WIFI_AUTH_OPEN;
#endif
    }
    WiFi.scanDelete();
    g_wifi_ui.scan_state = 2;
    g_wifi_ui.scan_cursor = 0;
    menu_dirty = true;
    menu_sync_req = true;
  } else if (result == -2 || (uint32_t)(millis() - g_wifi_ui.scan_started_ms) > 15000U) {
    WiFi.scanDelete();
    g_wifi_ui.scan_state = 3;
    g_wifi_ui.scan_count = 0;
    menu_dirty = true;
    menu_sync_req = true;
  }
}

static void wifiManagerBeginPassword(unsigned index) {
  if (index >= g_wifi_ui.scan_count) return;
  platformSnprintf(g_wifi_session.candidate_ssid, sizeof(g_wifi_session.candidate_ssid), "%s", g_wifi_ui.scan_ssids[index]);
  g_wifi_session.password_input[0] = '\0';
  g_wifi_ui.keyboard_key = 0;
  g_wifi_ui.password_cursor = 0;
  g_wifi_ui.clear_armed = false;
  wifiCaretRestart();
  g_wifi_ui.keyboard_upper = false;
  g_wifi_ui.keyboard_numbers = false;
  g_wifi_ui.keyboard_symbols = false;
  g_wifi_ui.keyboard_lock = false;
  g_wifi_ui.password_visible = false;
  g_wifi_session.manager_connect_state = 0;
  g_wifi_session.ui_page = 2;
  menu_dirty = true;
  menu_sync_req = true;
}

static void wifiManagerConnectCandidate() {
  if (!g_wifi_session.candidate_ssid[0]) return;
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
  g_wifi_session.candidate_pending = true;
  g_wifi_session.manager_connect_state = 1;
  g_wifi_session.ui_page = 3;
  WiFi.begin(g_wifi_session.candidate_ssid, g_wifi_session.password_input);
  platformLog("[WIFI] Connecting to selected network: %.31s\n", g_wifi_session.candidate_ssid);
  menu_dirty = true;
  menu_sync_req = true;
}

// The keyboard is the table in keyboard_layout.h. Selection = key index, actions go by key kind, navigation is
// spatial on the lines of the display the menu is on.
static uint8_t wifiKeyboardPage() { return kb::page(g_wifi_ui.keyboard_numbers, g_wifi_ui.keyboard_symbols); }
static bool wifiKeyboardNavigate(int dx, int dy) {
  const bool moved = kb::navigate(WIFI_KB_OLED ? kb::OLED_LINES : kb::TFT_LINES, wifiKeyboardPage(), g_wifi_ui.keyboard_key, dx, dy);
  if (moved) g_wifi_ui.clear_armed = false;
  return moved;
}
static void wifiKeyboardSnap() { kb::snap(wifiKeyboardPage(), g_wifi_ui.keyboard_key); }
static void wifiKeyboardType(char ch) {   // Inserts at the cursor
  kb::insertAt(g_wifi_session.password_input, sizeof(g_wifi_session.password_input), g_wifi_ui.password_cursor, ch);
}

static void wifiManagerKeyboardAction() {
  wifiCaretRestart();
  const kb::Key key = kb::keyAt(g_wifi_ui.keyboard_key < kb::KEY_COUNT ? g_wifi_ui.keyboard_key : 0);
  const uint8_t pg = wifiKeyboardPage();
  const bool clearWasArmed = g_wifi_ui.clear_armed;
  g_wifi_ui.clear_armed = false;
  switch (key.kind) {
    case kb::CLR:   // first press arms ("OK?"), the second clears
      if (clearWasArmed) { g_wifi_session.password_input[0] = '\0'; g_wifi_ui.password_cursor = 0; }
      else { g_wifi_ui.clear_armed = true; g_wifi_ui.clear_armed_at = millis(); }
      break;
    case kb::SHOW: g_wifi_ui.password_visible = !g_wifi_ui.password_visible; break;
    case kb::BKSP: kb::eraseAt(g_wifi_session.password_input, g_wifi_ui.password_cursor, true); break;    // before the cursor
    case kb::FDEL: kb::eraseAt(g_wifi_session.password_input, g_wifi_ui.password_cursor, false); break;   // after the cursor
    case kb::LEFT: if (g_wifi_ui.password_cursor > strlen(g_wifi_session.password_input)) g_wifi_ui.password_cursor = (uint8_t)strlen(g_wifi_session.password_input);
                   if (g_wifi_ui.password_cursor) --g_wifi_ui.password_cursor; break;
    case kb::RIGHT: if (g_wifi_ui.password_cursor < strlen(g_wifi_session.password_input)) ++g_wifi_ui.password_cursor; break;
    case kb::HOME: g_wifi_ui.password_cursor = 0; break;
    case kb::END: g_wifi_ui.password_cursor = (uint8_t)strlen(g_wifi_session.password_input); break;
    case kb::MODE:   // ?123: abc -> 123, and 123/SYM -> abc
      g_wifi_ui.keyboard_lock = false;
      if (g_wifi_ui.keyboard_numbers || g_wifi_ui.keyboard_symbols) { g_wifi_ui.keyboard_numbers = false; g_wifi_ui.keyboard_symbols = false; }
      else { g_wifi_ui.keyboard_numbers = true; g_wifi_ui.keyboard_symbols = false; }
      break;
    case kb::BACK:   // discard this password and return to the scan list
      g_wifi_session.password_input[0] = '\0'; g_wifi_ui.password_cursor = 0; g_wifi_session.ui_page = 1; g_wifi_ui.keyboard_key = 0;
      break;
    case kb::SPACE: wifiKeyboardType(' '); break;
    case kb::DONE: wifiManagerConnectCandidate(); return;
    case kb::SHIFT:
      // Shift on every page. Press once: one-shot (ABC: next letter uppercase; 123: SYM layer for one symbol).
      // Press again while it is on: locked. Press once more: off.
      if (pg == kb::PAGE_ABC) {
        if (!g_wifi_ui.keyboard_upper) { g_wifi_ui.keyboard_upper = true; g_wifi_ui.keyboard_lock = false; }
        else if (!g_wifi_ui.keyboard_lock) g_wifi_ui.keyboard_lock = true;
        else { g_wifi_ui.keyboard_upper = false; g_wifi_ui.keyboard_lock = false; }
      } else if (pg == kb::PAGE_NUM) {                                 // 123 -> SYM (one symbol)
        g_wifi_ui.keyboard_numbers = false; g_wifi_ui.keyboard_symbols = true; g_wifi_ui.keyboard_lock = false;
      } else if (!g_wifi_ui.keyboard_lock) {                                // SYM one-shot -> locked
        g_wifi_ui.keyboard_lock = true;
      } else {                                                         // SYM locked -> 123
        g_wifi_ui.keyboard_symbols = false; g_wifi_ui.keyboard_numbers = true; g_wifi_ui.keyboard_lock = false;
      }
      break;
    case kb::CHAR: {
      const char ch = kb::charOf(key, pg, g_wifi_ui.keyboard_upper);
      if (!ch || strlen(g_wifi_session.password_input) >= sizeof(g_wifi_session.password_input) - 1) break;
      wifiKeyboardType(ch);
      if (pg == kb::PAGE_ABC) { if (!g_wifi_ui.keyboard_lock) g_wifi_ui.keyboard_upper = false; }
      else if (pg == kb::PAGE_SYM && !g_wifi_ui.keyboard_lock) { g_wifi_ui.keyboard_symbols = false; g_wifi_ui.keyboard_numbers = true; }
      break;
    }
  }
  menu_dirty = true;
  menu_sync_req = true;
}

static void wifiManagerHandleInput(int nav_dir, int adj_dir, bool select_pressed) {
  if (g_wifi_session.ui_page == 1 && g_wifi_ui.scan_state == 1) {
    if (select_pressed) {
      WiFi.scanDelete(); wifiScanRelease();
      g_wifi_ui.scan_state = 0;
      g_wifi_session.ui_page = 0;
      menu_cursor = menuRowOfItem(MENU_ITEM_WIFI_SCAN); g_menu.scroll_direction = 0;
      applyWifiConfig();
      menu_dirty = true;
    }
    menu_sync_req = true;
    return;
  }
  if (g_wifi_session.ui_page == 1) {
    const int total = (int)g_wifi_ui.scan_count + 2;
    if (nav_dir) {
      g_wifi_ui.scan_cursor = (int8_t)((g_wifi_ui.scan_cursor + nav_dir + total) % total);
      menu_dirty = true;
    }
    if (select_pressed) {
      if ((unsigned)g_wifi_ui.scan_cursor < g_wifi_ui.scan_count) wifiManagerBeginPassword((unsigned)g_wifi_ui.scan_cursor);
      else if ((unsigned)g_wifi_ui.scan_cursor == g_wifi_ui.scan_count) wifiManagerStartScan();
      else { WiFi.scanDelete(); wifiScanRelease(); g_wifi_session.ui_page = 0; menu_cursor = menuRowOfItem(MENU_ITEM_WIFI_SCAN); g_menu.scroll_direction = 0; applyWifiConfig(); menu_dirty = true; }
    }
    menu_sync_req = true;
    return;
  }
  if (g_wifi_session.ui_page == 2) {
    if (nav_dir || adj_dir) {   // Spatial, nearest key in the pressed direction
      if (wifiKeyboardNavigate(nav_dir ? 0 : adj_dir, nav_dir)) menu_dirty = true;
    }
    if (select_pressed) { wifiManagerKeyboardAction(); if (g_wifi_session.ui_page == 2) wifiKeyboardSnap(); }
    menu_sync_req = true;
    return;
  }
  if (g_wifi_session.ui_page == 3) {
    if (select_pressed) { g_wifi_session.ui_page = 0; menu_cursor = menuRowOfItem(MENU_ITEM_WIFI_SCAN); g_menu.scroll_direction = 0; menu_dirty = true; menu_sync_req = true; }
    return;
  }
}
