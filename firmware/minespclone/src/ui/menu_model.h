#pragma once
// Menu model shared by the TFT and the OLED menu (split from device_ui.h in Refactor v2 Phase 4): the item record, the
// menu and status state, page/state maps, TFT descriptions and the text helpers the log code needs.
// Included first by device_ui.h. Wi-Fi manager state is in wifi_manager.h; Memory view code is in device_mem_view.h.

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

// V63bs: the menu is on the OLED whenever one was found (OLED only or dual), or in the TFT preview build.
static inline bool menuOnOled() { return displayHasOled() || MINESPCLONE_OLED_MENU_PREVIEW; }
#define WIFI_KB_OLED (menuOnOled())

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
static bool memDiagTick(uint32_t now);                 // device_mem_view.h (included later)
static void menuOpenMemDiag();                         // same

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


#include "../log/device_log.h"      // session-log recorder, LogReader, platformLogImpl (V63cs: was here)
#include "../log/device_px1_bench.h" // V63dk: Experimental > Benchmark PX1-K
#include "../log/device_log_convert.h" // V63gf: compress / recompress / uncompress saved logs
static bool logConvVisible() { return logconv::visible(); }
#include "../oled/device_oled_2bit.h"   // V63dz: Experimental > OLED Special Mode (settings; implementation after device_ui_oled.h)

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
