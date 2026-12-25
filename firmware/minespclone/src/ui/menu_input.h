#pragma once
// Menu input and navigation (split from device_ui.h in Refactor v2 Phase 4): page enter/leave, descriptor actions,
// handleMenuAction (select / adjust / repeat), the serial remote and updateMenuInput. Included after the screens.

// Navigation driven by the descriptor of the selected row: ENTER_MENU opens its page, BACK returns to its target page and
// puts the cursor on the row that leads here. Entering a page may run a small hook (Play Game refreshes the saved-world flag).
static void menuEnterPage(MenuPageId page) {
  if (page == MENU_PAGE_PLAY_GAME) {
    refreshSavedWorldFlag();
    app_state = STATE_MENU_PLAY;
    menu_cursor = saved_world_exists ? 2 : 3;
  } else {
    if (page == MENU_PAGE_WIFI_SETTINGS) { g_wifi_session.ui_page = 0; wifiScanRelease(); }
    if (page == MENU_PAGE_LOG_FILES) menuLogRefreshFiles();
    if (page == MENU_PAGE_LOG_STORAGE) menuLogRefreshUsage();
    if (page == MENU_PAGE_OLED2_SETTINGS) { oled2::settingsLoad(); oled2::live = oled2::saved; oled2::menu_page = oled2::PAGE_MAIN; }   // From the saved settings
    if(page==MENU_PAGE_NEW_WORLD){cfg.world_h=cfg.world_slot<3?32:64;SavedWorldMeta m={};if(cfg.world_slot>=3&&readSavedWorldMeta(m))cfg.world_h=m.world_h;}
    app_state = menuStateForPage(page);
    menu_cursor = page == MENU_PAGE_WIFI_MODE && cfg.wifi_mode < 3 ? cfg.wifi_mode : 0;   // On the current mode
    const int count = menuItemCountForState();
    while (menu_cursor + 1 < count && menuViewLocked(menuTftItemIdForIndex(menu_cursor))) ++menu_cursor;
  }
  g_menu.scroll_direction = 0;   // A new page has no scroll direction yet, so the OLED centres the highlight
  menu_dirty = true; menu_sync_req = true;
}
static void menuLeavePage(MenuPageId target) {
  const MenuPageId from = menuPageForState(app_state);
  if (from == MENU_PAGE_OLED2_SETTINGS) oled2::menu_page = oled2::PAGE_MAIN;
  if (from == MENU_PAGE_OLED2_SETTINGS && oled2::liveChanged()) {   // Back drops what was not applied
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
  g_menu.scroll_direction = 0;   // Back on the parent page, the highlight is centred (unless the list ends)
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
  const int kind = g_menu.show_mem_diag ? 9 : g_menu.show_log ? 1 : (g_menu.show_file_log ? 2 : (app_state == STATE_MENU_WIFI && g_wifi_session.ui_page ? 2 + g_wifi_session.ui_page : 0));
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
    outputModeName(g_output.output_mode, mode, sizeof(mode));
    platformLog("[UI] " MINESPCLONE_VERSION " gameplay started, shown on %s screen, output mode %u %s\n", UI_GAME_SCREEN, (unsigned)g_output.output_mode, mode);
    seen_play = true;
    return;
  }
  const char* const title = menuTitleForState();
  if (prev == (int)STATE_PLAYING && seen_play) platformLog("[UI] gameplay stopped, back in the %s menu\n", UI_MENU_KIND);
  if (g_menu.show_mem_diag) platformLog("[UI] %s menu | Memory diagnostics\n", UI_MENU_KIND);
  else if (g_menu.show_log) platformLog("[UI] %s menu | viewing live log\n", UI_MENU_KIND);
  else if (g_menu.show_file_log) platformLog("[UI] %s menu | viewing saved log %s (%u rows)\n", UI_MENU_KIND, g_menu.log_view_path, g_menu.saved_log_total_rows);
  else if (kind == 3) platformLog("[UI] %s menu | Wi-Fi scan list\n", UI_MENU_KIND);
  else if (kind == 4) platformLog("[UI] %s menu | Wi-Fi password keyboard\n", UI_MENU_KIND);
  else if (kind > 4) platformLog("[UI] %s menu | Wi-Fi connecting\n", UI_MENU_KIND);
  else platformLog("[UI] %s menu | page %s\n", UI_MENU_KIND, title);
}

// 0 for a fresh key press, n for the n-th auto-repeat of a held key (Up/Down and Left/Right).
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

// A Grey Settings tuning row repeats where it does in the demo HUD (oled2::rowRepeats).
static bool menuCursorRepeats() {
  const MenuItemId id = menuTftItemIdForIndex(menu_cursor);
  if (id == MENU_ITEM_OLED2_SET_ROW) return oled2::rowRepeats(oled2::menuRowAt(menu_cursor));
  return menuRowRepeats(id);
}
// Left/Right (Select = Right) on a Grey Settings row: the demo's own rowAdjust on `live`. No grey session runs
// here, so the change only waits for Apply. Rows can appear or hide (bit depth, Mux sync): the cursor stays on the
// row it was on, or the one before it.
static void menuO2SettingRow(int dir) {
  const uint8_t r = oled2::menuRowAt(menu_cursor);
  if (r >= oled2::R_COUNT) return;
  char label[20], before[20], after[20];
  const bool spiOk = oled2::spiAvailable();
  const uint8_t target = oled2::rowOpenTarget(r);
  if (target < oled2::R_COUNT) {                      // "Plane k rows" opens plane k's page; its Back returns
    if (!dir || menu_key_repeat) return;              // a held key does not flip pages
    oled2::rowText(r, oled2::live, spiOk, label, sizeof label, before, sizeof before);
    oled2::menu_page = oled2::rowPage(target);
    const int at = oled2::menuIndexOfRow(target);
    menu_cursor = (int8_t)(at >= 0 ? at : 0); g_menu.scroll_direction = 0;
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
  if (oled2::probeActive()) { oled2::probeStop(); menuRedraw(); return; }   // Any key stops the SPI probe
  if (oled2::demoActive()) {   // The tuning demo takes every key (Select asks Apply settings? Yes/No/Cancel)
    oled2::demoInput(nav_dir, adj_dir, select_pressed, menu_key_repeat);
    if (!oled2::demoActive()) menuRedraw();
    return;
  }
  if (app_state == STATE_MENU_WIFI && g_wifi_session.ui_page != 0) {
    wifiManagerHandleInput(nav_dir, adj_dir, select_pressed);
    return;
  }
  const int max_items = menuItemCountForState();
  if (logconv::visible()) {                            // Progress / result screen: Select stops or closes
    if (select_pressed) { if (logconv::running()) logconv::cancel(); else logconv::dismiss(); menuRedraw(); }
    return;
  }
  if (g_menu.show_mem_diag) { memViewInput(nav_dir, adj_dir, select_pressed); return; }   // Pages, scroll, menu

  // Dedicated full-screen log viewer: arrows scroll history; Space/select exits.
  if (g_menu.show_log) {
    const unsigned visibleRows = menuLogViewRows();
    const unsigned maxOffset = g_menu.console.maxHistoryOffsetFor(visibleRows);
    // Up/Down: 1 line; Left/Right: one page (older/newer). Select leaves.
    if (select_pressed) {
      g_menu.show_log = false;
      g_menu.history_scroll = 0;
      menu_dirty = true;
      menu_sync_req = true;
    } else if (nav_dir != 0 || adj_dir != 0) {
      const unsigned before = g_menu.history_scroll;
      const int step = nav_dir != 0 ? -nav_dir : -adj_dir * (int)visibleRows;   // positive = older
      g_menu.history_scroll = menuLogScrollClamp(g_menu.history_scroll, step, maxOffset);
      if (g_menu.history_scroll != before) { menu_dirty = true; menu_sync_req = true; }
    }
    return;
  }
  if (g_menu.show_file_log) {
    const unsigned visibleRows = menuLogViewRows();
    const unsigned totalRows = g_menu.saved_log_total_rows;
    const unsigned maxOffset = totalRows > visibleRows ? totalRows - visibleRows : 0U;
    if (select_pressed) {
      g_menu.show_file_log = false;
      g_menu.log_view_path[0] = '\0';
      g_menu.saved_log_scroll = 0;
      g_menu.saved_log_total_rows = 0;
      menu_dirty = true;
      menu_sync_req = true;
    } else if (nav_dir != 0 || adj_dir != 0) {
      const unsigned before = g_menu.saved_log_scroll;
      const int step = nav_dir != 0 ? -nav_dir : -adj_dir * (int)visibleRows;
      g_menu.saved_log_scroll = menuLogScrollClamp(g_menu.saved_log_scroll, step, maxOffset);
      if (g_menu.saved_log_scroll != before) { menu_dirty = true; menu_sync_req = true; }
    }
    return;
  }

  if (nav_dir != 0) {
    g_menu.scroll_direction = (int8_t)(nav_dir > 0 ? 1 : -1);
    do {
      menu_cursor = (menu_cursor + nav_dir + max_items) % max_items;
    } while (menuViewLocked(menuTftItemIdForIndex(menu_cursor)));
    menu_dirty = true;
    menu_sync_req = true;
  }

  if (adj_dir != 0 && menu_key_repeat && !menuCursorRepeats()) adj_dir = 0;
  if (adj_dir == 0 && !select_pressed) return;
  int delta = (adj_dir != 0) ? adj_dir : 1;

  if (app_state == STATE_MENU_LOG_FILES && log_pick_mode && select_pressed) {   // Pick a log to convert
    const int fileCount = (int)g_menu.log_file_count;
    if (menu_cursor >= 0 && menu_cursor < fileCount) {
      const char* name = g_menu.log_files[menu_cursor];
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
  if (menuTftItemIdForIndex(menu_cursor) == MENU_ITEM_OLED2_SET_ROW) { menuO2SettingRow(delta); return; }
  if (app_state == STATE_MENU_LOG_FILES) {
    const int fileCount = (int)g_menu.log_file_count;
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
  static uint32_t adj_hold_start_ms = 0, adj_repeat_ms = 0;   // Left/Right repeat too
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
  // Left/Right auto-repeat like Up/Down (500 ms hold, then every 75 ms), everywhere the menu takes keys:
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
            if (g_wifi_session.ui_page == 1 || g_wifi_session.ui_page == 2) {
              WiFi.scanDelete(); g_wifi_session.password_input[0] = '\0'; applyWifiConfig();
            }
            g_wifi_session.ui_page = 0; wifiScanRelease();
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
        if (g_wifi_session.ui_page == 1 || g_wifi_session.ui_page == 2) {
          WiFi.scanDelete();
          g_wifi_session.password_input[0] = '\0';
          applyWifiConfig();
        }
        g_wifi_session.ui_page = 0; wifiScanRelease();
        app_state = STATE_MENU_MAIN; menu_cursor = 0; menu_dirty = true; menu_sync_req = true;
      }
    }
  }

  if ((nav_dir != 0 || adj_dir != 0 || sel) && (now - last_nav_ms > 90)) {
    last_nav_ms = now;
    // Count consecutive auto-repeats (lets the tuning demo speed up plane brightness); a fresh press resets.
    const bool rep = (repeated || nav_repeated) && (rising & 0x3DFU) == 0;   // no fresh key in this event
    repeats = rep ? (uint16_t)(repeats < 60000U ? repeats + 1U : repeats) : 0U;
    menu_key_repeat = repeats;
    handleMenuAction(nav_dir, adj_dir, sel);
    menu_key_repeat = 0;
  }
