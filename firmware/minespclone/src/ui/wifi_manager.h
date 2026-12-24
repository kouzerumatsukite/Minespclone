#pragma once
// TFT-first Wi-Fi manager (split from device_ui.h in Refactor v2 Phase 4): scan and password-editor state, scan polling,
// connect, the on-screen keyboard actions and the page's input handler. The screens are in device_ui_tft.h and
// device_ui_oled.h; the key layout is in keyboard_layout.h.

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
