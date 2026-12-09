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
#include "px1.h"                // V63bk: PX1 session-log compression
#include <stdarg.h>
#include <stdlib.h>  // malloc for the optional OLED preview framebuffer

#ifndef MINESPCLONE_OLED_MENU_PREVIEW
#define MINESPCLONE_OLED_MENU_PREVIEW 0
#endif


static unsigned save_ui_active_map_side = 0;

// Single TFT text path: the project's variable-width font engine.
static int deviceUiDrawText(const char* text, int x, int y,
                            uint16_t foreground, uint16_t background,
                            int clipLeft = 0, int clipRight = SCREEN_W) {
  return menuFontDrawTft(text ? text : "", x, y, foreground, background,
                         clipLeft, clipRight);
}

static int deviceUiDrawTextf(int x, int y, uint16_t foreground,
                             uint16_t background, const char* format, ...) {
  char buffer[128];
  va_list args;
  va_start(args, format);
  vsnprintf(buffer, sizeof(buffer), format, args);
  va_end(args);
  return deviceUiDrawText(buffer, x, y, foreground, background);
}

static uint16_t saveUiColor(uint8_t status) {
  return status == SAVE_MAP_YELLOW ? rgb565(255, 220, 0) :
         status == SAVE_MAP_ORANGE ? rgb565(255, 135, 0) :
         status == SAVE_MAP_RED ? rgb565(255, 35, 35) :
         status == SAVE_MAP_GREEN ? rgb565(30, 220, 70) : TFT_BLACK;
}

static void saveUiGeometry(unsigned mapSide, int& mapX, int& mapY,
                           int& outerSide, int& titleY, int& barX, int& barY) {
  if (mapSide > SAVE_MAP_MAX) mapSide = SAVE_MAP_MAX;
  outerSide = int(mapSide) + 2;
  const int totalH = outerSide + 28;
  mapY = (SCREEN_H - totalH) / 2 + 12;
  mapX = (SCREEN_W - outerSide) / 2;
  titleY = mapY - 12;
  barX = (SCREEN_W - 100) / 2;
  barY = mapY + outerSide + 4;
}

static void saveUiDrawTextAndBar(const char* label, unsigned percent, uint16_t barColor,
                                 int titleY, int barX, int barY) {
  if (percent > 100) percent = 100;
  lcd.fillRect(0, titleY, SCREEN_W, 8, TFT_BLACK);
  const int textW = menuFontWidth(label);
  deviceUiDrawText(label, (SCREEN_W - textW) / 2, titleY, TFT_WHITE, TFT_BLACK);
  lcd.fillRect(barX + 1, barY + 1, 98, 10, TFT_BLACK);
  const unsigned fill = (98U * percent) / 100U;
  if (fill) lcd.fillRect(barX + 1, barY + 1, fill, 10, barColor);
}

static void platformSaveUiReset() { save_ui_active_map_side = 0; }

static void platformSaveUiBegin(const char* label, unsigned percent, uint16_t barColor,
                                unsigned mapSide) {
  if (!displayHasTft()) return;   // no TFT attached (V63bs: decided at boot)
  if (mapSide > SAVE_MAP_MAX) mapSide = SAVE_MAP_MAX;
  int mapX, mapY, outerSide, titleY, barX, barY;
  saveUiGeometry(mapSide, mapX, mapY, outerSide, titleY, barX, barY);
  save_ui_active_map_side = mapSide;
  lcd.fillScreen(TFT_BLACK);
  lcd.drawRect(mapX, mapY, outerSide, outerSide, TFT_WHITE);
  lcd.drawRect(barX, barY, 100, 12, TFT_WHITE);
  saveUiDrawTextAndBar(label, percent, barColor, titleY, barX, barY);
}

static void platformSaveUiProgress(const char* label, unsigned percent, uint16_t barColor, unsigned mapSide) {
  if (!displayHasTft()) return;   // no TFT attached (V63bs: decided at boot)
  int mapX, mapY, outerSide, titleY, barX, barY;
  saveUiGeometry(mapSide, mapX, mapY, outerSide, titleY, barX, barY);
  saveUiDrawTextAndBar(label, percent, barColor, titleY, barX, barY);
}

static void platformSaveUiClearMap(unsigned mapSide) {
  if (!displayHasTft()) return;   // no TFT attached (V63bs: decided at boot)
  if (mapSide > SAVE_MAP_MAX) mapSide = SAVE_MAP_MAX;
  int mapX, mapY, outerSide, titleY, barX, barY;
  saveUiGeometry(mapSide, mapX, mapY, outerSide, titleY, barX, barY);
  lcd.fillRect(mapX + 1, mapY + 1, int(mapSide), int(mapSide), TFT_BLACK);
}

static void platformSaveUiPaintRect(unsigned x, unsigned y, unsigned w, unsigned h, uint8_t status) {
  if (!displayHasTft()) return;   // no TFT attached (V63bs: decided at boot)
  const uint16_t color = saveUiColor(status);
  if (!w || !h || color == TFT_BLACK) return;
  int mapX, mapY, outerSide, titleY, barX, barY;
  // The active layout may be smaller than the maximum; callers pass already
  // clipped coordinates, so use the geometry established by platformSaveUiBegin.
  saveUiGeometry(save_ui_active_map_side, mapX, mapY, outerSide, titleY, barX, barY);
  if (x >= save_ui_active_map_side || y >= save_ui_active_map_side) return;
  if (x + w > save_ui_active_map_side) w = save_ui_active_map_side - x;
  if (y + h > save_ui_active_map_side) h = save_ui_active_map_side - y;
  lcd.fillRect(mapX + 1 + int(x), mapY + 1 + int(y), int(w), int(h), color);
}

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
static int8_t menu_scroll_direction = 1;
static unsigned menu_history_scroll = 0;
static bool menu_show_log = false;
static bool menu_show_file_log = false;
static bool menu_log_record_enabled = false;
static bool menu_log_ws_enabled = true; // live log lines to WebSocket clients (default on)
static File menu_log_record_file;
// V63bk: session logs are PX1-compressed (session_NNNNNN.px1, see px1.h; format version 2 since V63cr). The encoder (~2.7 KB) is allocated only
// while recording; if that allocation fails the session falls back to plain session_NNNNNN.txt.
#ifndef MINESPCLONE_LOG_PX1
#define MINESPCLONE_LOG_PX1 1
#endif
struct LogPx1Writer { px1::Encoder enc; uint8_t blk[px1::MAX_BLOCK_BYTES]; };
static LogPx1Writer* log_px1 = nullptr;
// V63cp: set when the PX1 writer was given up so a world's Auto pool could fit its spawn area. Sessions (and
// rotations) stay plain .txt until Log to Flash is turned on again or the device reboots.
static bool log_px1_suppressed = false;
// Log to Flash interval (seconds, 0 = flush every line); see menuLogAppend.
static const uint8_t LOG_FLUSH_SECONDS[] = {0, 1, 2, 5, 10, 15, 20, 30, 45, 60};
static const uint8_t LOG_FLUSH_COUNT = sizeof(LOG_FLUSH_SECONDS);
static uint8_t log_flush_index = 5;
// V63be Log Limit: total size of all session_*.txt files. Oldest sessions are deleted to stay under it; a single
// session that reaches half the limit is closed and a new one started, so the newest half is always kept.
// V63bi: the list goes past 1024 KB; only steps that fit the LittleFS partition minus the 128 KB log reserve are
// offered (2 MB partition: up to 1536 KB; unknown size: up to 1024 KB). Indices are stable; opts.cfg v3 stores KB.
static const uint16_t LOG_LIMIT_KB[] = {32, 64, 128, 256, 512, 768, 1024, 1536, 2048, 3072, 4096, 6144, 8192, 12288, 16384};
static const uint8_t LOG_LIMIT_COUNT = sizeof(LOG_LIMIT_KB) / sizeof(LOG_LIMIT_KB[0]);
static const uint8_t LOG_LIMIT_DEFAULT = 3;                 // 256 KB
static uint8_t log_limit_index = LOG_LIMIT_DEFAULT;
static uint8_t log_limit_pending = 0xFF;                    // new limit waiting for the trim confirmation
static uint32_t menu_log_other_bytes = 0;                   // all other session files (refreshed on start/trim)
static uint32_t menu_log_usage_bytes = 0;                   // cached total for the Log Storage page
static bool menu_log_reserve_paused = false;                // flash under MINESPCLONE_FLASH_LOG_RESERVE
static uint32_t menu_log_reserve_probe_ms = 0;
// Largest index whose limit fits the partition (total minus the log reserve). Never below the 32 KB step.
static uint8_t logLimitMaxIndex() {
  uint32_t maxKb = 1024;
  if (flashguard::state.known)
    maxKb = flashguard::state.total > MINESPCLONE_FLASH_LOG_RESERVE ? (flashguard::state.total - MINESPCLONE_FLASH_LOG_RESERVE) / 1024UL : 0;
  uint8_t best = 0;
  for (uint8_t i = 0; i < LOG_LIMIT_COUNT; ++i) if (LOG_LIMIT_KB[i] <= maxKb) best = i;
  return best;
}
// Effective index: a stored limit larger than this flash allows is used at the largest step that fits.
static inline uint8_t logLimitEffective(uint8_t index) {
  if (index >= LOG_LIMIT_COUNT) index = LOG_LIMIT_DEFAULT;
  const uint8_t m = logLimitMaxIndex();
  return index > m ? m : index;
}
static inline uint32_t logLimitBytes(uint8_t index) {
  return (uint32_t)LOG_LIMIT_KB[logLimitEffective(index)] * 1024UL;
}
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
static char wifi_scan_ssids[12][32] = {};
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

// Keep network state out of the rolling log. Only mark the menu dirty when a
// pinned field changes; heap is quantized to KB to avoid noisy redraws.
static bool menuStatusSync() {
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

// Persistent session logging is opt-in. Serial and the live RAM console remain
// active regardless of this setting.
static const char* MENU_LOG_DIR = "/logs";
static const char* MENU_LOG_SETTING_PATH = "/logs/record.cfg";
static const char* MENU_LOG_WS_SETTING_PATH = "/logs/ws.cfg";
static const char* MENU_LOG_OPTS_PATH = "/logs/opts.cfg";   // V63ba: version, logging on/off, flush index, category mask

static bool menuLogEnsureDirectory() {
  if (!fs_ready) return false;
  if (LittleFS.exists(MENU_LOG_DIR)) return true;
  return LittleFS.mkdir(MENU_LOG_DIR);
}

static uint32_t menu_log_session_bytes = 0;   // bytes in the open session file (compressed when .px1)
// Raw write to the open session file; counts toward the log limit and the flash estimate.
static void menuLogWriteFile(const uint8_t* p, size_t n) {
  if (!n || !menu_log_record_file) return;
  menu_log_record_file.write(p, n);
  menu_log_session_bytes += (uint32_t)n;
  flashguard::noteWritten((uint32_t)n);
}
// Encode whatever text is pending into one PX1 block and write it.
static void menuLogPx1Drain() {
  if (!log_px1) return;
  const uint32_t n = log_px1->enc.encodeBlock(log_px1->blk);
  if (n) menuLogWriteFile(log_px1->blk, n);
}
// Text into the session: through the PX1 encoder (a block is written every 256 B of text) or straight to the file.
static void menuLogRecordWrite(const uint8_t* s, size_t n) {
  if (!log_px1) { menuLogWriteFile(s, n); return; }
  while (n) {
    const uint32_t k = log_px1->enc.append(s, (uint32_t)n);
    s += k; n -= k;
    if (!log_px1->enc.space()) menuLogPx1Drain();
  }
}
static void menuLogRecordFlush() {
  menuLogPx1Drain();
  if (menu_log_record_file) menu_log_record_file.flush();
}

// V63bm: /files shows which session is open (live view) and refuses to delete or move it.
static const bool files_active_log_hooked = (files_active_log = []() -> const char* { return menu_log_record_path; }, true);

static void menuLogCloseRecorder() {
  if (menu_log_record_file) {
    menuLogRecordFlush();
    menu_log_record_file.close();
  }
  if (log_px1) {
    const px1::Encoder& e = log_px1->enc;
    if (e.rawIn) platformSerialPrintf("[LOG] session closed: %lu B of text stored as %lu B PX1 (%lu%%)\n",
                                      (unsigned long)e.rawIn, (unsigned long)(e.packedOut + sizeof(px1::FILE_MAGIC)),
                                      (unsigned long)((e.packedOut + sizeof(px1::FILE_MAGIC)) * 100ULL / e.rawIn));
    free(log_px1); log_px1 = nullptr;
  }
  menu_log_record_path[0] = '\0';
}

static bool menuLogSessionId(const String& name, uint32_t& id) {
  if (!name.startsWith("session_") || !(name.endsWith(".txt") || name.endsWith(".px1"))) return false;
  const char* digits = name.c_str() + 8;
  if (!*digits) return false;
  id = (uint32_t)strtoul(digits, nullptr, 10);
  return id != 0;
}

static uint32_t menuLogTrimTo(uint32_t limitBytes, unsigned* removedOut);
static bool menuLogStartSession() {
  if (!menuLogEnsureDirectory()) return false;
  menuLogCloseRecorder();
  uint32_t maxId = 0;
#if defined(ESP32)
  File dir = LittleFS.open(MENU_LOG_DIR);
  if (dir) {
    for (File f = dir.openNextFile(); f; f = dir.openNextFile()) {
      String name = f.path();
      f.close();
      const int slash = name.lastIndexOf('/');
      if (slash >= 0) name = name.substring(slash + 1);
      uint32_t id = 0;
      if (menuLogSessionId(name, id) && id > maxId) maxId = id;
    }
    dir.close();
  }
#else
  Dir dir = LittleFS.openDir(MENU_LOG_DIR);
  while (dir.next()) {
    const String name = dir.fileName();
    uint32_t id = 0;
    if (menuLogSessionId(name, id) && id > maxId) maxId = id;
  }
#endif
  if (maxId >= 999999U) maxId = 0;
  const uint32_t nextId = maxId + 1U;
#if MINESPCLONE_LOG_PX1
  if (!log_px1_suppressed) log_px1 = (LogPx1Writer*)malloc(sizeof(LogPx1Writer));
  if (log_px1) log_px1->enc.reset();
#endif
  platformSnprintf(menu_log_record_path, sizeof(menu_log_record_path),
           "/logs/session_%06lu.%s", (unsigned long)nextId, log_px1 ? "px1" : "txt");
  menu_log_record_file = LittleFS.open(menu_log_record_path, "w");
  if (!menu_log_record_file) {
    menu_log_record_path[0] = '\0';
    if (log_px1) { free(log_px1); log_px1 = nullptr; }
    return false;
  }
  menu_log_session_bytes = 0;
  if (log_px1) menuLogWriteFile(px1::FILE_MAGIC, sizeof(px1::FILE_MAGIC));
  static const char header[] = "\n--- Minespclone " MINESPCLONE_VERSION " session log (built " __DATE__ " " __TIME__ ") ---\n";
  menuLogRecordWrite((const uint8_t*)header, sizeof(header) - 1U);
  menuLogRecordFlush();
  menuLogTrimTo(logLimitBytes(log_limit_index), nullptr);   // also refreshes menu_log_other_bytes
  return true;
}

// V63cp: world.h calls this when a spawn preload runs out of Auto-pool slots. The open .px1 session is closed (its
// text so far is kept) and logging continues in a new .txt session, which frees the encoder's heap for the pool.
static bool menuLogReleasePx1ForWorld() {
  if (!log_px1) return false;
  log_px1_suppressed = true;
  const bool reopened = menuLogStartSession();
  platformLog("[LOG] PX1 log writer released (%u B) for the world pool; logging continues %s%s\n",
              (unsigned)sizeof(LogPx1Writer), reopened ? "in " : "nowhere (new session failed)",
              reopened ? menu_log_record_path : "");
  if (!reopened) menu_log_record_enabled = false;
  return true;
}
static const bool log_px1_pool_hooked = (world_pool_release_hook = menuLogReleasePx1ForWorld, true);

// Sum of all session files, plus the oldest one other than the open session. The open file's size comes from
// menu_log_session_bytes (its directory entry lags until the next flush).
struct LogUsage { uint32_t total, others, count; uint32_t oldestId; char oldest[40]; };
static void menuLogScanUsage(LogUsage& u) {
  memset(&u, 0, sizeof(u));
  u.oldestId = 0xFFFFFFFFUL;
  if (!fs_ready || !LittleFS.exists(MENU_LOG_DIR)) return;
  const char* current = menu_log_record_path[0] ? strrchr(menu_log_record_path, '/') + 1 : nullptr;
  auto visit = [&](const String& name, uint32_t size) {
    uint32_t id = 0;
    if (!menuLogSessionId(name, id)) return;
    ++u.count;
    if (current && strcmp(name.c_str(), current) == 0) { u.total += menu_log_session_bytes; return; }
    u.total += size; u.others += size;
    if (id < u.oldestId) { u.oldestId = id; platformSnprintf(u.oldest, sizeof(u.oldest), "/logs/%s", name.c_str()); }
  };
#if defined(ESP32)
  File dir = LittleFS.open(MENU_LOG_DIR);
  if (dir) {
    for (File f = dir.openNextFile(); f; f = dir.openNextFile()) {
      String name = f.path(); const uint32_t size = (uint32_t)f.size(); f.close();
      const int slash = name.lastIndexOf('/'); if (slash >= 0) name = name.substring(slash + 1);
      visit(name, size);
    }
    dir.close();
  }
#else
  Dir dir = LittleFS.openDir(MENU_LOG_DIR);
  while (dir.next()) visit(dir.fileName(), (uint32_t)dir.fileSize());
#endif
}
// Delete oldest sessions (never the open one) until the total is at most limitBytes. Returns bytes freed.
static uint32_t menuLogTrimTo(uint32_t limitBytes, unsigned* removedOut) {
  uint32_t freed = 0; unsigned removed = 0;
  for (unsigned guard = 0; guard < 64; ++guard) {
    LogUsage u; menuLogScanUsage(u);
    menu_log_other_bytes = u.others; menu_log_usage_bytes = u.total;
    if (u.total <= limitBytes || !u.oldest[0]) break;
    const uint32_t before = u.others;
    if (!LittleFS.remove(u.oldest)) break;
    LogUsage after; menuLogScanUsage(after);
    freed += before - after.others; ++removed;
    menu_log_other_bytes = after.others; menu_log_usage_bytes = after.total;
    platformSerialPrintf("[LOG] removed old session %s to fit the %lu B log limit\n", u.oldest, (unsigned long)limitBytes);
  }
  if (removedOut) *removedOut = removed;
  if (freed) flashguard::probe();
  return freed;
}
static void menuLogRefreshUsage() {
  LogUsage u; menuLogScanUsage(u);
  menu_log_other_bytes = u.others; menu_log_usage_bytes = u.total;
  flashguard::probe();
}

static bool menuLogPersistRecordSetting(bool enabled) {
  if (!menuLogEnsureDirectory()) return false;
  File f = LittleFS.open(MENU_LOG_SETTING_PATH, "w");
  if (!f) return false;
  const uint8_t value = enabled ? 1U : 0U;
  const bool written = f.write(&value, 1) == 1U;
  f.flush();
  f.close();
  return written;
}

static bool menuLogSetWs(bool enabled) {
  menu_log_ws_enabled = enabled;
  if (!menuLogEnsureDirectory()) return false;
  File f = LittleFS.open(MENU_LOG_WS_SETTING_PATH, "w");
  if (!f) return false;
  const uint8_t value = enabled ? 1U : 0U;
  const bool written = f.write(&value, 1) == 1U;
  f.flush();
  f.close();
  return written;
}

static bool menuLogSaveOptions() {
  if (!menuLogEnsureDirectory()) return false;
  File f = LittleFS.open(MENU_LOG_OPTS_PATH, "w");
  if (!f) return false;
  const uint16_t kb = LOG_LIMIT_KB[log_limit_index < LOG_LIMIT_COUNT ? log_limit_index : LOG_LIMIT_DEFAULT];
  const uint8_t v[6] = {3U, (uint8_t)(log_enabled ? 1U : 0U), log_flush_index, log_category_mask,
                        (uint8_t)(kb & 0xFF), (uint8_t)(kb >> 8)};
  const bool ok = f.write(v, sizeof v) == sizeof v;
  f.flush();
  f.close();
  return ok;
}
static void menuLogLoadOptions() {
  if (!fs_ready || !LittleFS.exists(MENU_LOG_OPTS_PATH)) return;
  File f = LittleFS.open(MENU_LOG_OPTS_PATH, "r");
  if (!f) return;
  uint8_t v[6] = {};
  const int n = f.read(v, sizeof v);
  // v3 (V63bi): version, enabled, flush index, category mask, limit in KB (16-bit LE). V63cq: older versions ignored.
  if (n == 6 && v[0] == 3U) {
    log_enabled = v[1] != 0;
    log_flush_index = v[2] < LOG_FLUSH_COUNT ? v[2] : 5;
    log_category_mask = v[3];
    uint16_t kb = 0;
    kb = (uint16_t)(v[4] | (v[5] << 8));
    if (kb) {
      log_limit_index = 0;
      for (uint8_t i = 0; i < LOG_LIMIT_COUNT; ++i) if (LOG_LIMIT_KB[i] <= kb) log_limit_index = i;
    }
  }
  f.close();
}

static void menuLogLoadRecordSetting() {
  menuLogLoadOptions();
  if (fs_ready && flashguard::probe())
    platformLog("[FLASH] LittleFS used %lu / %lu B, free %lu B (probe %lu us); log limit %lu B (max %lu B), log reserve %lu B, save floor %lu B\n",
                (unsigned long)flashguard::state.used, (unsigned long)flashguard::state.total,
                (unsigned long)flashguard::freeBytes(), (unsigned long)flashguard::state.lastProbeUs,
                (unsigned long)logLimitBytes(log_limit_index), (unsigned long)LOG_LIMIT_KB[logLimitMaxIndex()] * 1024UL,
                (unsigned long)MINESPCLONE_FLASH_LOG_RESERVE,
                (unsigned long)MINESPCLONE_FLASH_SAVE_FLOOR);
  menu_log_ws_enabled = true;
  if (fs_ready && LittleFS.exists(MENU_LOG_WS_SETTING_PATH)) {
    File w = LittleFS.open(MENU_LOG_WS_SETTING_PATH, "r");
    if (w) { menu_log_ws_enabled = w.read() != 0; w.close(); }
  }
  menu_log_record_enabled = false;
  if (!menuLogEnsureDirectory()) return;
  File f = LittleFS.open(MENU_LOG_SETTING_PATH, "r");
  if (f) {
    menu_log_record_enabled = f.read() == 1;
    f.close();
  }
  if (menu_log_record_enabled && !menuLogStartSession())
    menu_log_record_enabled = false;
}

static bool menuLogSetRecording(bool enabled) {
  if (enabled == menu_log_record_enabled) return true;
  if (enabled) {
    log_px1_suppressed = false;
    if (!menuLogStartSession()) return false;
    if (!menuLogPersistRecordSetting(true)) {
      menuLogCloseRecorder();
      return false;
    }
    menu_log_record_enabled = true;
    return true;
  }
  menu_log_record_enabled = false;
  menuLogCloseRecorder();
  return menuLogPersistRecordSetting(false);
}

// Flushing LittleFS on every line cost ~100 ms per line (measured: streaming ticks stalled 1 s+ while
// recording was on). Lines are now buffered by the file layer and flushed at most every
// the Log to Flash interval (Log Settings), or at once for error/fail/crash lines, so a crash keeps the tail.
// V63ba: one user-chosen interval (Instant .. 60 s) for menu and gameplay; a LittleFS flush stalls the frame
// for hundreds of ms, so longer is faster. Index into LOG_FLUSH_SECONDS; default 15 s (the V63av gameplay value).
struct LogTiming { uint32_t lines, serial_us, file_us, max_serial_us, max_file_us, flushes; };
static LogTiming log_timing = {};
static uint32_t menu_log_last_flush_ms = 0;
static void menuLogAppend(const char* message) {
  if (!menu_log_record_enabled || !menu_log_record_file || !message || !*message) return;
  const size_t length = strlen(message);
  // V63be: never let logs take the flash that saves need.
  if (!flashguard::logsAllowed()) {
    if (!menu_log_reserve_paused) {
      menu_log_reserve_paused = true; menu_log_reserve_probe_ms = millis();
      menuLogRecordFlush();
      platformSerialPrintf("[LOG] flash log paused: free %lu B is under the %lu B reserve kept for saves\n",
                           (unsigned long)flashguard::freeBytes(), (unsigned long)MINESPCLONE_FLASH_LOG_RESERVE);
    }
    if ((uint32_t)(millis() - menu_log_reserve_probe_ms) < 30000UL) return;
    menu_log_reserve_probe_ms = millis();
    flashguard::probe();
    if (!flashguard::logsAllowed()) return;
  }
  if (menu_log_reserve_paused) {
    menu_log_reserve_paused = false;
    platformSerialPrintf("[LOG] flash log resumed: free %lu B\n", (unsigned long)flashguard::freeBytes());
  }
  menuLogRecordWrite((const uint8_t*)message, length);
  {
    const uint32_t limit = logLimitBytes(log_limit_index);
    if (menu_log_session_bytes >= limit / 2U) {
      menuLogStartSession();                        // rotate: closes this file, opens the next, trims the oldest
      return;
    }
    if (menu_log_other_bytes + menu_log_session_bytes > limit) menuLogTrimTo(limit, nullptr);
  }
  const uint32_t now = millis();
  const bool urgent = menuContainsIgnoreCase(message, "error") || menuContainsIgnoreCase(message, "fail") ||
                      menuContainsIgnoreCase(message, "crash");
  const uint32_t flush_ms = (uint32_t)LOG_FLUSH_SECONDS[log_flush_index < LOG_FLUSH_COUNT ? log_flush_index : 5] * 1000UL;
  if (urgent || (uint32_t)(now - menu_log_last_flush_ms) >= flush_ms) {
    ++log_timing.flushes;
    menuLogRecordFlush();
    menu_log_last_flush_ms = now;
  }
}

static void menuLogRefreshFiles() {
  menu_log_file_count = 0;
  memset(menu_log_files, 0, sizeof(menu_log_files));
  if (!menuLogEnsureDirectory()) return;
  uint32_t ids[7] = {};
  char names[7][32] = {};
#if defined(ESP32)
  File dir = LittleFS.open(MENU_LOG_DIR);
  if (dir) {
    for (File f = dir.openNextFile(); f; f = dir.openNextFile()) {
      String name = f.path();
      f.close();
      const int slash = name.lastIndexOf('/');
      if (slash >= 0) name = name.substring(slash + 1);
      uint32_t id = 0;
      if (!menuLogSessionId(name, id)) continue;
      unsigned pos = 0;
      while (pos < menu_log_file_count && ids[pos] > id) ++pos;
      if (pos >= 7) continue;
      const unsigned newCount = menu_log_file_count < 7 ? menu_log_file_count + 1U : 7U;
      for (unsigned j = newCount - 1U; j > pos; --j) {
        ids[j] = ids[j - 1U];
        memcpy(names[j], names[j - 1U], sizeof(names[j]));
      }
      ids[pos] = id;
      platformSnprintf(names[pos], sizeof(names[pos]), "%s", name.c_str());
      menu_log_file_count = newCount;
    }
    dir.close();
  }
#else
  Dir dir = LittleFS.openDir(MENU_LOG_DIR);
  while (dir.next()) {
    const String name = dir.fileName();
    uint32_t id = 0;
    if (!menuLogSessionId(name, id)) continue;
    unsigned pos = 0;
    while (pos < menu_log_file_count && ids[pos] > id) ++pos;
    if (pos >= 7) continue;
    const unsigned newCount = menu_log_file_count < 7 ? menu_log_file_count + 1U : 7U;
    for (unsigned j = newCount - 1U; j > pos; --j) {
      ids[j] = ids[j - 1U];
      memcpy(names[j], names[j - 1U], sizeof(names[j]));
    }
    ids[pos] = id;
    platformSnprintf(names[pos], sizeof(names[pos]), "%s", name.c_str());
    menu_log_file_count = newCount;
  }
#endif
  for (unsigned i = 0; i < menu_log_file_count; ++i)
    platformSnprintf(menu_log_files[i], sizeof(menu_log_files[i]), "%s", names[i]);
}

static bool menuLogRemoveSessions() {
  if (!menuLogEnsureDirectory()) return false;
  menuLogCloseRecorder();
  // Re-open the directory after each deletion to avoid invalidating its iterator.
  while (true) {
    char removePath[40] = {};
    bool found = false;
#if defined(ESP32)
    File dir = LittleFS.open(MENU_LOG_DIR);
    if (dir) {
      for (File f = dir.openNextFile(); f; f = dir.openNextFile()) {
        String name = f.path();
        f.close();
        const int slash = name.lastIndexOf('/');
        if (slash >= 0) name = name.substring(slash + 1);
        uint32_t id = 0;
        if (menuLogSessionId(name, id)) {
          platformSnprintf(removePath, sizeof(removePath), "/logs/%s", name.c_str());
          found = true;
          break;
        }
      }
      dir.close();
    }
#else
    Dir dir = LittleFS.openDir(MENU_LOG_DIR);
    while (dir.next()) {
      const String name = dir.fileName();
      uint32_t id = 0;
      if (menuLogSessionId(name, id)) {
        platformSnprintf(removePath, sizeof(removePath), "/logs/%s", name.c_str());
        found = true;
        break;
      }
    }
#endif
    if (!found) break;
    if (!LittleFS.remove(removePath)) return false;
  }
  if (menu_log_record_enabled && !menuLogStartSession()) return false;
  menuLogRefreshFiles();
  return true;
}

// V63bk: saved sessions are read through this, so the viewers handle plain .txt and PX1 .px1 alike. A .px1 file is
// decoded on the fly (decoder ~1.1 KB, allocated while the file is open); seek(0) restarts the decode.
struct LogReader {
  File f;
  px1::Decoder* d = nullptr;
  int la = -2;                     // one byte of lookahead for peek(); -2 = empty
  uint8_t ib[32]; uint8_t in = 0, ipos = 0;
  const char* note = nullptr; uint8_t notePos = 0;   // V63cr: shown instead of an unreadable (version 1) .px1
  static int rd(void* c) {
    LogReader& r = *(LogReader*)c;
    if (r.ipos >= r.in) { const int n = r.f.read(r.ib, sizeof r.ib); if (n <= 0) return -1; r.in = (uint8_t)n; r.ipos = 0; }
    return r.ib[r.ipos++];
  }
  bool open(const char* path) {
    f = LittleFS.open(path, "r");
    if (!f) return false;
    const size_t n = strlen(path);
    if (n > 4 && strcmp(path + n - 4, ".px1") == 0) {
      d = (px1::Decoder*)malloc(sizeof(px1::Decoder));
      if (!d) { f.close(); return false; }
    }
    restart();
    return true;
  }
  void restart() {
    la = -2; f.seek(0, SeekSet); in = ipos = 0; note = nullptr; notePos = 0;
    if (d) { d->begin(rd, this); if (d->badVersion) note = "Old PX1 v1 log (before V63cr): not readable. Delete it in /files.\n"; }
  }
  int fetch() {
    if (note) return note[notePos] ? (int)(uint8_t)note[notePos++] : -1;
    return d ? d->get() : f.read();
  }
  int read() { if (la != -2) { const int c = la; la = -2; return c; } return fetch(); }
  int peek() { if (la == -2) la = fetch(); return la; }
  bool available() { return peek() >= 0; }
  void seek(uint32_t, SeekMode) { restart(); }   // the viewers only rewind to 0
  void close() { if (d) { free(d); d = nullptr; } if (f) f.close(); }
  explicit operator bool() const { return (bool)f; }
  ~LogReader() { close(); }
};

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

static void menuLogRenderSavedFile(unsigned visibleRows) {
  LogReader file; file.open(menu_log_view_path);
  const int hudTop = SCREEN_H - 16;
  lcd.fillRect(0, 17, SCREEN_W, hudTop - 17, TFT_BLACK);
  if (!file) {
    menuFontBeginTft(TFT_BLACK, 4, SCREEN_W - 4);
    menuFontDrawTft("Unable to open log file", 4, 24, TFT_RED, TFT_BLACK, 4, SCREEN_W - 4);
    menuFontEndTft();
    return;
  }
  const unsigned totalRows = menu_saved_log_total_rows ? menu_saved_log_total_rows : menuLogCountVisualRows(file);
  const unsigned maxOffset = totalRows > visibleRows ? totalRows - visibleRows : 0U;
  if (menu_saved_log_scroll > maxOffset) menu_saved_log_scroll = maxOffset;
  const unsigned firstRow = totalRows > visibleRows + menu_saved_log_scroll
      ? totalRows - visibleRows - menu_saved_log_scroll : 0U;
  char rowText[MenuConsole::COLS + 1] = {};
  for (unsigned i = 0; i < firstRow; ++i)
    if (!menuLogReadVisualRow(file, rowText)) break;
  menuFontBeginTft(TFT_BLACK, 4, SCREEN_W - 4);
  for (unsigned row = 0; row < visibleRows; ++row) {
    if (!menuLogReadVisualRow(file, rowText)) break;
    menuFontDrawTft(rowText, 4, 21 + (int)row * 8, TFT_WHITE, TFT_BLACK, 4, SCREEN_W - 4);
  }
  menuFontEndTft();
  file.close();
}

// Rows visible in the full-screen log viewers: the OLED window shows 5, the TFT body 14 or so.
static unsigned menuLogViewRows() {
  if (menuOnOled()) return deviceOledScreens::LOG_ROWS;
  return (unsigned)((SCREEN_H - 16 - 18) / 8);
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

// One logging path fans out to Serial and the on-screen rolling diagnostics.
// This is defined after menu_console exists but declared by device_platform.h.
#if defined(ESP8266)
static void platformLogImpl_P(const char* format, ...) { // format is a PSTR() literal in flash
#else
static void platformLogImpl(const char* format, ...) {
#endif
  // One buffer: "O|" prefix for the WebSocket sits in front of the text, so the line is formatted
  // once and no second 200 B buffer lives on the stack (logging runs at the deepest point).
  char ws_buf[200];
  char* const message = ws_buf + 2;
  const size_t message_cap = sizeof(ws_buf) - 2;
  ws_buf[0] = 'O'; ws_buf[1] = '|';
  va_list args;
  va_start(args, format);
#if defined(ESP8266)
  vsnprintf_P(message, message_cap, format, args);
#else
  vsnprintf(message, message_cap, format, args);
#endif
  va_end(args);
  if (!logAllowed(message, false)) return;   // Log Settings: logging switch + categories (errors always pass)
  const uint32_t lt0 = micros();
  Serial.print(message);
  const uint32_t lt1 = micros();
  menuLogAppend(message);
  const uint32_t lt2 = micros();
  ++log_timing.lines; log_timing.serial_us += lt1 - lt0; log_timing.file_us += lt2 - lt1;
  if (lt1 - lt0 > log_timing.max_serial_us) log_timing.max_serial_us = lt1 - lt0;
  if (lt2 - lt1 > log_timing.max_file_us) log_timing.max_file_us = lt2 - lt1;
  if (menu_log_ws_enabled && ws_server.count()) ws_server.textAll(ws_buf);

  const char* color = "\x1b[37m";
  if (menuContainsIgnoreCase(message, "error") ||
      menuContainsIgnoreCase(message, "fail") ||
      menuContainsIgnoreCase(message, "blocked") ||
      menuContainsIgnoreCase(message, "cannot") ||
      menuContainsIgnoreCase(message, "unavailable") ||
      menuContainsIgnoreCase(message, "refusing")) {
    color = "\x1b[31m";
  } else if (menuContainsIgnoreCase(message, "warn") ||
             menuContainsIgnoreCase(message, "retry") ||
             menuContainsIgnoreCase(message, "fallback") ||
             menuContainsIgnoreCase(message, "cancel") ||
             menuContainsIgnoreCase(message, "not implemented") ||
             menuContainsIgnoreCase(message, "did not complete")) {
    color = "\x1b[33m";
  }
  menu_console.print(color);
  menu_console.print(message);
  menu_console.print("\x1b[0m");
  menu_console_dirty = true;
  if (menu_show_log) menu_dirty = true;   // V63ce: the live log is the only screen showing the console; the OLED no
                                         // longer redraws its whole menu for every line (a Debug Trace feedback loop)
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
    case STATE_MENU_WIFI_MODE: return MENU_PAGE_WIFI_MODE;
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
    case MENU_PAGE_WIFI_MODE: return STATE_MENU_WIFI_MODE;
    default: return STATE_MENU_MAIN;
  }
}

static MenuItemId menuTftItemIdForIndex(int index) {
  if (index < 0) return MENU_ITEM_NONE;
  { MenuPageDef def; if (menuPageDefFor(menuPageForState(app_state), def)) return menuPageItemAt(def, index); }
  switch (app_state) {
    case STATE_MENU_LOG_FILES:
      if (!menu_log_file_count) return index == 0 ? MENU_ITEM_LOG_FILE_ENTRY : (index == 1 ? MENU_ITEM_LOG_FILES_BACK : MENU_ITEM_NONE);
      return index < (int)menu_log_file_count ? MENU_ITEM_LOG_FILE_ENTRY : MENU_ITEM_LOG_FILES_BACK;
    default: return MENU_ITEM_NONE;
  }
}

static void menuAssignTftDescriptions(DeviceMenuItem* items, int count) {
  for (int i = 0; i < count; ++i) {
    items[i].tftDescription = menuTftDescriptionForId(menuTftItemIdForIndex(i));
    items[i].tftDescriptionInProgmem = items[i].tftDescription != nullptr;
    // The empty log-list state has its own concise runtime context.
    if (app_state == STATE_MENU_LOG_FILES && !menu_log_file_count && i == 0)
      items[i].tftDescription = menu_desc_log_empty;
  }
}

// Runtime-generated descriptions use ordinary RAM and the same TFT renderer.
static void menuSetTftDescription(DeviceMenuItem& item, const char* description) {
  item.tftDescription = description;
  item.tftDescriptionInProgmem = false;
}

static int menuItemCountForState() {
  { MenuPageDef def; if (menuPageDefFor(menuPageForState(app_state), def)) return def.count; }
  if (app_state == STATE_MENU_LOG_FILES) return menu_log_file_count ? (int)menu_log_file_count + 1 : 2;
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
  const char* (*label)();                        // optional dynamic label; nullptr = descriptor name
};

#define MENU_VAL(name) static const char* name(char* b, size_t n)
#define MENU_ACT(name) static void name(const MenuInput& in)
#define MENU_FMT(...) (platformSnprintf(b, n, __VA_ARGS__), b)

// Play
MENU_VAL(mvPlaySlot) { return MENU_FMT("Slot %u", (unsigned)cfg.world_slot + 1U); }
MENU_ACT(maPlaySlot) { cfg.world_slot = (cfg.world_slot + (in.delta > 0 ? 1 : 2)) % 3; saveConfig(); refreshSavedWorldFlag(); menuRedraw(); }
MENU_VAL(mvPlayMode) { (void)b; (void)n; return cfg.play_mode == 0 ? "LCD Only" : (cfg.play_mode == 2 ? "LCD+Srv" : "Server"); }
MENU_ACT(maPlayMode) { cfg.play_mode = (cfg.play_mode + (in.delta > 0 ? 1 : 2)) % 3; saveConfig(); menuRedraw(); }
MENU_ACT(maPlayContinue) { if (in.select && !startWorldFromMenu()) platformLog("Cannot start world\n"); }
static const char* mlPlayContinue() { return saved_world_exists ? nullptr : "Continue (New)"; }
// New World
MENU_VAL(mvNwPreset) { return MENU_FMT("%.12s", terrainName(cfg.world_preset)); }
MENU_ACT(maNwPreset) { applyWorldPreset((cfg.world_preset + (in.delta > 0 ? 1 : PRESET_COUNT-1)) % PRESET_COUNT); menuRedraw(); }
MENU_VAL(mvNwSeed) { return MENU_FMT("%08lX", (unsigned long)worldSeed); }
MENU_ACT(maNwSeed) { worldSeed += in.delta; if (in.select) worldSeed = deriveSeed(worldSeed, millis()); menuRedraw(); }
MENU_VAL(mvNwSize) { return MENU_FMT("%uX%u", (unsigned)cfg.cols_xz * 8U, (unsigned)cfg.cols_xz * 8U); }
MENU_ACT(maNwSize) {
  cfg.cols_xz += in.delta;
  if (cfg.cols_xz < 4) cfg.cols_xz = MAX_COLS_XZ;
  if (cfg.cols_xz > MAX_COLS_XZ) cfg.cols_xz = 4;
  menuRedraw();
}
MENU_VAL(mvNwGround) { return MENU_FMT("%u", (unsigned)cfg.base_ground); }
MENU_ACT(maNwGround) {
  int max_g = cfg.world_h - 6;
  int next_g = (int)cfg.base_ground + in.delta;
  if (next_g < 3) next_g = max_g;
  if (next_g > max_g) next_g = 3;
  cfg.base_ground = (uint8_t)next_g;
  if (cfg.water_level > cfg.base_ground) cfg.water_level = cfg.base_ground - 1;
  menuRedraw();
}
MENU_VAL(mvNwWater) { return MENU_FMT("%u", (unsigned)cfg.water_level); }
MENU_ACT(maNwWater) {
  int max_w = cfg.world_h - 5;
  int next_w = (int)cfg.water_level + in.delta;
  if (next_w < 1) next_w = max_w;
  if (next_w > max_w) next_w = 1;
  cfg.water_level = (uint8_t)next_w;
  menuRedraw();
}
MENU_ACT(maNwStart) {
  if (!in.select) return;
  generatorVersion = CURRENT_GENERATOR;
  if (!initNewWorld()) {
    platformLog("Cannot create world: pool allocation or spawn preload failed; see [WORLD] diagnostics and retry\n");
    menuRedraw();
  } else {
    saveConfig();
    if (displayHasTft()) lcd.fillScreen(TFT_BLACK);
    app_state = STATE_PLAYING; menu_sync_req = true;
  }
}
// Engine
MENU_VAL(mvEnPool) { if (cfg.max_pool_slots) return MENU_FMT("%u slots", (unsigned)cfg.max_pool_slots); return MENU_FMT("Auto"); }
MENU_ACT(maEnPool) {
  int next_slots = (int)cfg.max_pool_slots + in.delta * 4;
  if (!cfg.max_pool_slots) next_slots = in.delta > 0 ? 24 : MAX_MANUAL_POOL;
  else if (next_slots < 24 || next_slots > MAX_MANUAL_POOL) next_slots = 0;
  const uint8_t previous_slots = cfg.max_pool_slots;
  cfg.max_pool_slots = (uint8_t)next_slots;
  saveConfig();
  const unsigned slot_bytes = (unsigned)sizeof(SubChunk);
  const unsigned requested_bytes = cfg.max_pool_slots ? (unsigned)cfg.max_pool_slots * slot_bytes : 0U;
  if (previous_slots != cfg.max_pool_slots) {
    if (cfg.max_pool_slots)
      platformLog("[CONFIG] Slab Pool: %s -> %u slots\n", previous_slots ? "Manual" : "Auto", (unsigned)cfg.max_pool_slots);
    else
      platformLog("[CONFIG] Slab Pool: Manual -> Auto\n");
    if (cfg.max_pool_slots)
      platformLog("[MEM] Pool cap estimate: %u B (%u KB); applies on next world init\n", requested_bytes, (requested_bytes + 1023U) / 1024U);
    else
      platformLog("[MEM] Pool cap: automatic; sized from available heap on next world init\n");
    platformLog("[MEM] Free heap now: %u B\n", (unsigned)platformFreeHeap());
  }
  menuRedraw();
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
MENU_VAL(mvRnFov) { return MENU_FMT("%u%%", (unsigned)cfg.fov_pct); }
MENU_ACT(maRnFov) { int f = (int)cfg.fov_pct + in.delta * 4; if (f < 56) f = 96; if (f > 96) f = 56; cfg.fov_pct = (uint8_t)f; saveConfig(); menuRedraw(); }
MENU_VAL(mvRnSteps) { return MENU_FMT("%u", (unsigned)cfg.max_ray_steps); }
MENU_ACT(maRnSteps) { int s = (int)cfg.max_ray_steps + in.delta * 4; if (s < 24) s = 56; if (s > 56) s = 24; cfg.max_ray_steps = (uint8_t)s; saveConfig(); menuRedraw(); }
static const char* mlRnSteps() { return renderer_mode == 1 ? "Max Depth" : nullptr; }
MENU_VAL(mvRnFog) { (void)b; (void)n; return cfg.fog_enabled ? "ON" : "OFF"; }
MENU_ACT(maRnFog) { (void)in; cfg.fog_enabled = !cfg.fog_enabled; saveConfig(); menuRedraw(); }
MENU_VAL(mvRnCross) { (void)b; (void)n; return cfg.show_crosshair ? "ON" : "OFF"; }
MENU_ACT(maRnCross) { (void)in; cfg.show_crosshair = !cfg.show_crosshair; saveConfig(); menuRedraw(); }
MENU_VAL(mvRnRenderer) { (void)b; (void)n; return renderer_mode == 3 ? "Plane AoS" : renderer_mode == 2 ? "Plane SoA" : renderer_mode == 1 ? "V-Sweep" : "HDDA"; }
MENU_ACT(maRnRenderer) {
  renderer_mode = (renderer_mode + (in.delta < 0 ? 3U : 1U)) % 4U;
  vertical_sweep = renderer_mode == 1; lcd_interlace_phase = 0; saveConfig(); menuRedraw();
}
MENU_VAL(mvRnPacket) { return MENU_FMT("%u", (unsigned)plane_width); }
MENU_ACT(maRnPacket) {
  const unsigned w = plane_width;
  plane_width = in.delta < 0 ? (w == 4 ? 128 : w / 2) : (w == 128 ? 4 : w * 2);
  saved_plane_width = plane_width;
  lcd_interlace_phase = 0;
  saveConfig(); menuRedraw();
}
// Display
MENU_VAL(mvDpOutput) { outputModeName(output_mode, b, (unsigned)n); return b; }
MENU_ACT(maDpOutput) {
  output_mode = (uint8_t)((output_mode + (in.delta < 0 ? OUTPUT_MODE_COUNT - 1 : 1)) % OUTPUT_MODE_COUNT);
  applyOutputMode(); lcd_interlace_phase = 0; saveConfig(); menuRedraw();
  oled_game_clear_pending = true;
}
MENU_VAL(mvDpInterlace) { (void)b; (void)n; return cfg.interlaced_lcd ? "ON" : "OFF"; }
MENU_ACT(maDpInterlace) { (void)in; cfg.interlaced_lcd = !cfg.interlaced_lcd; saveConfig(); menuRedraw(); }
MENU_VAL(mvDpBright) { return MENU_FMT("%+d", (int)oled_brightness); }
MENU_ACT(maDpBright) { int v = (int)oled_brightness + in.delta; if (v < -4) v = 4; if (v > 4) v = -4; oled_brightness = (int8_t)v; saveConfig(); menuRedraw(); }
MENU_VAL(mvDpInvert) { (void)b; (void)n; return oled_invert ? "ON" : "OFF"; }
MENU_ACT(maDpInvert) { (void)in; oled_invert = !oled_invert; saveConfig(); menuRedraw(); }
// Wi-Fi
MENU_VAL(mvWfMode) { (void)b; (void)n; return cfg.wifi_mode == 0 ? "AP+STA" : (cfg.wifi_mode == 1 ? "AP Only" : "STA Only"); }
// V63cg: the mode is chosen on its own page (MENU_PAGE_WIFI_MODE); the Wi-Fi Settings row only opens it, so a stray
// press or left/right there no longer switches the mode. Picking the current mode again just returns.
static void menuWifiModePick(uint8_t mode) {
  if (mode != cfg.wifi_mode) {
    cfg.wifi_mode = mode;
    saveConfig();
    platformLog("[WIFI] Mode set to %s\n", mode == 0 ? "AP+STA" : (mode == 1 ? "AP only" : "STA only"));
    applyWifiConfig();
  }
  menuLeavePage(MENU_PAGE_WIFI_SETTINGS);
}
MENU_VAL(mvWfMode0) { (void)b; (void)n; return cfg.wifi_mode == 0 ? "current" : nullptr; }
MENU_VAL(mvWfMode1) { (void)b; (void)n; return cfg.wifi_mode == 1 ? "current" : nullptr; }
MENU_VAL(mvWfMode2) { (void)b; (void)n; return cfg.wifi_mode == 2 ? "current" : nullptr; }
MENU_ACT(maWfMode0) { if (in.select) menuWifiModePick(0); }
MENU_ACT(maWfMode1) { if (in.select) menuWifiModePick(1); }
MENU_ACT(maWfMode2) { if (in.select) menuWifiModePick(2); }
// V63cg: captive portal + DNS on the ESP's AP and mDNS name minespclone.local (server.h netPortalApply).
MENU_VAL(mvWfPortal) { (void)b; (void)n; return net_portal_enabled ? "ON" : "OFF"; }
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
  if (!menu_log_record_enabled) return "OFF";
  const unsigned sec = LOG_FLUSH_SECONDS[log_flush_index < LOG_FLUSH_COUNT ? log_flush_index : 5];
  return sec ? MENU_FMT("%us", sec) : "Instant";
}
MENU_ACT(maLgRecord) {
  const int positions = LOG_FLUSH_COUNT + 1;
  const int cur = menu_log_record_enabled ? (int)log_flush_index + 1 : 0;
  const int next = (cur + (in.delta < 0 ? positions - 1 : 1)) % positions;
  const bool enabled = next != 0;
  if (enabled) log_flush_index = (uint8_t)(next - 1);
  const bool saved = menuLogSaveOptions();
  if (enabled != menu_log_record_enabled) {
    if (menuLogSetRecording(enabled)) platformLog("[LOG] File recording %s\n", enabled ? "enabled" : "disabled");
    else platformLog("[LOG] ERROR | Could not %s file recording\n", enabled ? "enable" : "disable");
  }
  if (enabled) platformLog("[LOG] Flash flush every %u s%s\n", (unsigned)LOG_FLUSH_SECONDS[log_flush_index], saved ? "" : " (not saved)");
  menuRedraw();
}
MENU_VAL(mvLgEnabled) { (void)b; (void)n; return log_enabled ? "ON" : "OFF"; }
MENU_ACT(maLgEnabled) {
  (void)in;
  if (log_enabled) platformLog("[LOG] Logging disabled (error lines still shown)\n");
  log_enabled = !log_enabled;
  const bool saved = menuLogSaveOptions();
  if (log_enabled) platformLog("[LOG] Logging enabled%s\n", saved ? "" : " (not saved)");
  menuRedraw();
}
// One checkbox per LogCategory (log_filter.h).
static void menuLogToggleCategory(uint8_t cat) {
  log_category_mask ^= (uint8_t)(1U << cat);
  menuLogSaveOptions();
  menuRedraw();
}
#define LOGCAT_ROW(fn, cat) \
  MENU_VAL(mvLc##fn) { (void)b; (void)n; return (log_category_mask & (1U << (cat))) ? "[x]" : "[ ]"; } \
  MENU_ACT(maLc##fn) { (void)in; menuLogToggleCategory(cat); }
LOGCAT_ROW(Chunk, LOGCAT_CHUNK)
LOGCAT_ROW(Slot, LOGCAT_SLOT)
LOGCAT_ROW(Pool, LOGCAT_POOL)
LOGCAT_ROW(Fps, LOGCAT_FPS)
LOGCAT_ROW(Oled, LOGCAT_OLED)
LOGCAT_ROW(Debug, LOGCAT_DEBUG)
LOGCAT_ROW(Other, LOGCAT_OTHER)
#undef LOGCAT_ROW
MENU_VAL(mvLgWs) { (void)b; (void)n; return menu_log_ws_enabled ? "ON" : "OFF"; }
MENU_ACT(maLgWs) {
  const bool enabled = !menu_log_ws_enabled;
  const bool saved = menuLogSetWs(enabled);
  platformLog("[LOG] WebSocket logging %s%s\n", enabled ? "enabled" : "disabled", saved ? "" : " (not saved)");
  menuRedraw();
}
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

static const MenuSetting menu_settings[] PROGMEM = {
  { MENU_ITEM_PLAY_SAVE_SLOT, mvPlaySlot, maPlaySlot, nullptr },
  { MENU_ITEM_PLAY_RUN_MODE, mvPlayMode, maPlayMode, nullptr },
  { MENU_ITEM_PLAY_CONTINUE_WORLD, nullptr, maPlayContinue, mlPlayContinue },
  { MENU_ITEM_NEW_WORLD_PRESET, mvNwPreset, maNwPreset, nullptr },
  { MENU_ITEM_NEW_WORLD_SEED, mvNwSeed, maNwSeed, nullptr },
  { MENU_ITEM_NEW_WORLD_HORIZ_SIZE, mvNwSize, maNwSize, nullptr },
  { MENU_ITEM_NEW_WORLD_GROUND_HEIGHT, mvNwGround, maNwGround, nullptr },
  { MENU_ITEM_NEW_WORLD_WATER_LEVEL, mvNwWater, maNwWater, nullptr },
  { MENU_ITEM_NEW_WORLD_START, nullptr, maNwStart, nullptr },
  { MENU_ITEM_ENGINE_SLAB_POOL, mvEnPool, maEnPool, nullptr },
  { MENU_ITEM_ENGINE_REGION_CACHE, mvEnCache, maEnCache, nullptr },
  { MENU_ITEM_ENGINE_CHUNK_STEPS, mvEnSteps, maEnSteps, nullptr },
  { MENU_ITEM_ENGINE_STREAM_BUDGET, mvEnBudget, maEnBudget, nullptr },
  { MENU_ITEM_ENGINE_RETRY_STEPS, mvEnRetry, maEnRetry, nullptr },
  { MENU_ITEM_RENDER_FOV, mvRnFov, maRnFov, nullptr },
  { MENU_ITEM_RENDER_RAY_STEPS, mvRnSteps, maRnSteps, mlRnSteps },
  { MENU_ITEM_RENDER_FOG, mvRnFog, maRnFog, nullptr },
  { MENU_ITEM_RENDER_CROSSHAIR, mvRnCross, maRnCross, nullptr },
  { MENU_ITEM_RENDER_RENDERER, mvRnRenderer, maRnRenderer, nullptr },
  { MENU_ITEM_RENDER_PACKET_RAYS, mvRnPacket, maRnPacket, nullptr },
  { MENU_ITEM_DISPLAY_OUTPUT_MODE, mvDpOutput, maDpOutput, nullptr },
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
  { MENU_ITEM_LOG_USAGE, mvLgUsage, maLgUsage, nullptr },
  { MENU_ITEM_FLASH_FREE, mvFlashFree, maFlashFree, nullptr },
  { MENU_ITEM_LOG_TRIM_CANCEL, nullptr, maLgTrimCancel, nullptr },
  { MENU_ITEM_LOG_TRIM_CONFIRM, nullptr, maLgTrimConfirm, nullptr },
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
  if (app_state == STATE_MENU_LOG_FILES) {
    if (!menu_log_file_count) {
      menuSetItem(items[0], "No Saved Logs", nullptr);
      menuSetItem(items[1], menuLabelForRow(1), nullptr);
    } else {
      for (unsigned i = 0; i < menu_log_file_count; ++i) {
        const char* digits = menu_log_files[i] + 8;
        platformSnprintf(values[i], sizeof(values[i]), "#%.6s", digits);
        menuSetItem(items[i], "Session", values[i]);
      }
      menuSetItem(items[menu_log_file_count], menuLabelForRow((int)menu_log_file_count), nullptr);
    }
    return;
  }
  for (int i = 0; i < count; ++i) {
    const char* label = nullptr;
    const char* value = nullptr;
    MenuSetting st;
    if (menuSettingFor(menuTftItemIdForIndex(i), st)) {
      if (st.value) value = st.value(values[i], sizeof(values[i]));
      if (st.label) label = st.label();
    }
    menuSetItem(items[i], label ? label : menuLabelForRow(i), value);
  }
}

// Description text accepts ANSI SGR colors just like the rolling console.
// The cursor is the source of truth for the panel's final height.
static uint16_t menuDescriptionBasicColor(unsigned index) {
  static const uint8_t rgb[16][3] = {
    {0,0,0}, {170,0,0}, {0,170,0}, {170,85,0},
    {0,0,170}, {170,0,170}, {0,170,170}, {170,170,170},
    {85,85,85}, {255,85,85}, {85,255,85}, {255,255,85},
    {85,85,255}, {255,85,255}, {85,255,255}, {255,255,255}
  };
  if (index > 15) index = 7;
  return rgb565(rgb[index][0], rgb[index][1], rgb[index][2]);
}

static uint16_t menuDescriptionIndexedColor(unsigned index) {
  if (index < 16) return menuDescriptionBasicColor(index);
  if (index >= 232) {
    const unsigned v = 8U + (index - 232U) * 10U;
    return rgb565(v, v, v);
  }
  index -= 16;
  const unsigned r = index / 36U, g = (index / 6U) % 6U, b = index % 6U;
  static const uint8_t levels[6] = {0, 95, 135, 175, 215, 255};
  return rgb565(levels[r], levels[g], levels[b]);
}

static void menuDescriptionApplySgr(const unsigned* params, unsigned count,
                                    uint16_t& color, bool& bold) {
  for (unsigned i = 0; i < count; ++i) {
    const unsigned code = params[i];
    if (code == 0) { color = TFT_LIGHTGREY; bold = false; }
    else if (code == 1) bold = true;
    else if (code == 22) bold = false;
    else if (code == 39) color = TFT_LIGHTGREY;
    else if (code >= 30 && code <= 37)
      color = menuDescriptionBasicColor(code - 30U + (bold ? 8U : 0U));
    else if (code >= 90 && code <= 97)
      color = menuDescriptionBasicColor(code - 90U + 8U);
    else if (code == 38 && i + 2 < count && params[i+1] == 5) {
      color = menuDescriptionIndexedColor(params[i+2]); i += 2;
    } else if (code == 38 && i + 4 < count && params[i+1] == 2) {
      color = rgb565(params[i+2], params[i+3], params[i+4]); i += 4;
    }
  }
}

// Render one variable-length description. Character access is flash-safe for
// PROGMEM strings and remains compatible with runtime RAM strings.
static char menuTftDescriptionChar(const char* text, size_t offset, bool inProgmem) {
  if (!text) return '\0';
  return inProgmem ? menuDatabaseReadChar(text, offset) : text[offset];
}

// Measure the next visible word without consuming it. ANSI CSI sequences are
// zero-width and are skipped, so formatting never affects wrap decisions.
static int menuTftNextWordWidth(const char* text, size_t offset, bool inProgmem) {
  int width = 0;
  for (;;) {
    const char ch = menuTftDescriptionChar(text, offset, inProgmem);
    if (!ch || ch == ' ' || ch == '\t' || ch == '\r' || ch == '\n') break;
    if ((uint8_t)ch == 0x1B && menuTftDescriptionChar(text, offset + 1, inProgmem) == '[') {
      offset += 2;
      // Consume a complete CSI sequence through its final byte (normally 'm').
      for (;;) {
        const char c = menuTftDescriptionChar(text, offset++, inProgmem);
        if (!c || (c >= '@' && c <= '~')) break;
      }
      continue;
    }
    if ((uint8_t)ch >= 32 && (uint8_t)ch <= 126) {
      char glyph[2] = { ch, 0 };
      const int advance = font_width(glyph);
      if (advance > 0) width += advance;
    }
    ++offset;
  }
  return width;
}

static bool menuRenderDescription(const DeviceMenuItem& item, int& finalY) {
  const char* text = item.tftDescription;
  if (!text || menuTftDescriptionChar(text, 0, item.tftDescriptionInProgmem) == '\0') {
    finalY = 60;
    return false;
  }

  const uint16_t panelBg = rgb565(17, 24, 39);
  int x = 4;
  int y = 61;
  bool drewVisible = false;
  uint16_t color = TFT_LIGHTGREY;
  bool bold = false;
  size_t offset = 0;
  menuFontBeginTft(panelBg, 4, SCREEN_W - 4);

  for (;;) {
    const char ch = menuTftDescriptionChar(text, offset, item.tftDescriptionInProgmem);
    if (!ch) break;
    if ((uint8_t)ch == 0x1B && menuTftDescriptionChar(text, offset + 1, item.tftDescriptionInProgmem) == '[') {
      offset += 2;
      unsigned params[8] = {}, count = 0, value = 0;
      bool haveValue = false;
      for (;;) {
        const char c = menuTftDescriptionChar(text, offset++, item.tftDescriptionInProgmem);
        if (!c) break;
        if (c >= '0' && c <= '9') {
          value = value * 10U + (unsigned)(c - '0');
          if (value > 255U) value = 255U;
          haveValue = true;
        } else if (c == ';' || c == 'm') {
          if (count < 8) params[count++] = haveValue ? value : 0U;
          value = 0; haveValue = false;
          if (c == 'm') break;
        } else {
          while (c && (c < '@' || c > '~')) {
            // Continue consuming malformed CSI bytes without drawing them.
            const char next = menuTftDescriptionChar(text, offset++, item.tftDescriptionInProgmem);
            if (!next) break;
          }
          break;
        }
      }
      menuDescriptionApplySgr(params, count, color, bold);
      continue;
    }

    ++offset;
    if (ch == '\r') { x = 4; continue; }
    if (ch == '\n') { x = 4; y += 8; if (y >= SCREEN_H - 16) break; continue; }
    if ((uint8_t)ch < 32 || (uint8_t)ch > 126) continue;
    char glyph[2] = { ch, 0 };
    const int advance = font_width(glyph);
    if (advance <= 0) continue;

    // Prefer wrapping at word boundaries. Spaces that trigger a wrap are
    // discarded, avoiding a leading blank on the next line. A single word
    // wider than the whole panel falls back to character-level wrapping.
    if (ch == ' ' || ch == '\t') {
      const int wordWidth = menuTftNextWordWidth(text, offset, item.tftDescriptionInProgmem);
      const int lineWidth = (SCREEN_W - 4) - 4;
      if (x > 4 && wordWidth <= lineWidth && x + advance + wordWidth > SCREEN_W - 4) {
        x = 4;
        y += 8;
        while (menuTftDescriptionChar(text, offset, item.tftDescriptionInProgmem) == ' ' ||
               menuTftDescriptionChar(text, offset, item.tftDescriptionInProgmem) == '\t') ++offset;
        if (y >= SCREEN_H - 16) break;
        continue;
      }
    }
    if (x + advance > SCREEN_W - 4) { x = 4; y += 8; }
    if (y >= SCREEN_H - 16) break;
    menuFontCharTftRaw(ch, x, y, color);
    x += advance;
    drewVisible = true;
  }

  menuFontEndTft();
  finalY = drewVisible ? y + 8 : 60;
  return drewVisible;
}

static void menuRenderConsole(bool drawStatus, bool drawLog,
                              int consoleTop, unsigned visibleRows) {
  char staLine[40];
  char apLine[56];
  const bool staConnected = ws_ctrl.sta_ip_str[0] &&
      strcmp(ws_ctrl.sta_ip_str, "0.0.0.0") != 0;
  platformSnprintf(staLine, sizeof(staLine), "STA %s",
           staConnected ? ws_ctrl.sta_ip_str : "OFFLINE");
  platformSnprintf(apLine, sizeof(apLine), "AP %s WS:%u FREE:%uK",
           ws_ctrl.ap_ip_str, (unsigned)ws_ctrl.client_count,
           (unsigned)(ESP.getFreeHeap() / 1024U));

  menuFontBeginTft(TFT_BLACK, 4, SCREEN_W - 1);
  if (drawStatus) {
    const int hudTop = SCREEN_H - 16;
    lcd.fillRect(0, hudTop, SCREEN_W, 16, TFT_BLACK);
    menuFontTextTftRaw(staLine, 4, hudTop, staConnected ? rgb565(80, 230, 110) : rgb565(255, 90, 90));
    menuFontTextTftRaw(apLine, 4, hudTop + 8, rgb565(80, 205, 255));
  }
  if (drawLog) {
    const int hudTop = SCREEN_H - 16;
    const int logBottom = hudTop;
    if (consoleTop < 60) consoleTop = 60;
    if (consoleTop > logBottom) consoleTop = logBottom;
    lcd.fillRect(0, consoleTop, SCREEN_W, logBottom - consoleTop, TFT_BLACK);
    const unsigned maxRows = (unsigned)(logBottom - consoleTop) / 8U;
    if (visibleRows > maxRows) visibleRows = maxRows;
    for (unsigned row = 0; row < visibleRows; ++row) {
      int x = 4;
      const int y = logBottom - (int)visibleRows * 8 + (int)row * 8;
      for (unsigned col = 0; col < MenuConsole::COLS; ++col) {
        const char ch = menu_console.windowChar(row, col, 0, visibleRows);
        const uint16_t color = menu_console.windowColor(row, col, 0, visibleRows);
        const int advance = menuFontCharTftRaw(ch, x, y, color);
        if (advance > 0) x += advance;
        if (x >= SCREEN_W - 4) break;
      }
    }
  }
  menuFontEndTft();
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

  if (app_state == STATE_MENU_PLAY && (menu_cursor == 0 || menu_cursor == 2)) {
    refreshSavedWorldFlag();
    if (!fs_ready) platformLog("[FLASH] ERROR | Flash offline\n");
    else if (saved_world_exists) platformLog("[FLASH] OK | Save exists\n");
    else platformLog("[FLASH] OK | Empty slot\n");
  } else if (app_state == STATE_MENU_NEW_WORLD && menu_cursor == 5) {
    refreshSavedWorldFlag();
    if (!fs_ready) platformLog("[FLASH] ERROR | Flash offline\n");
    else if (saved_world_exists) platformLog("[FLASH] WARN | Slot will be replaced\n");
    else platformLog("[FLASH] OK | New slot\n");
  } else if (app_state == STATE_MENU_ENGINE && menu_cursor == 0) {
    const unsigned slot_bytes = (unsigned)sizeof(SubChunk);
    if (cfg.max_pool_slots) {
      const unsigned estimate = (unsigned)cfg.max_pool_slots * slot_bytes;
      platformLog("[MEM] Slab cap: %u KB | heap %u KB\n",
                  (estimate + 1023U) / 1024U, (unsigned)(platformFreeHeap() / 1024U));
    } else {
      platformLog("[MEM] Slab cap: AUTO | heap %u KB\n",
                  (unsigned)(platformFreeHeap() / 1024U));
    }
  } else if (app_state == STATE_MENU_ENGINE && menu_cursor == 1) {
    platformLog("[MEM] Region cache: %u | %u B\n",
                (unsigned)regionstore::configuredCache(), (unsigned)regionstore::cacheBytes());
  } else if (app_state == STATE_MENU_WIFI && menuTftItemIdForIndex(menu_cursor) == MENU_ITEM_WIFI_MODE) {
    platformLog("[WIFI] Mode: %s\n", cfg.wifi_mode == 0 ? "AP+STA" : (cfg.wifi_mode == 1 ? "AP only" : "STA only"));
  } else if (app_state == STATE_MENU_WIFI && menuTftItemIdForIndex(menu_cursor) == MENU_ITEM_WIFI_RECONNECT) {
    platformLog("[WIFI] STA: %s\n", ws_ctrl.sta_ip_str);
  }
}

static const char* menuTitleForState() {
  return app_state == STATE_MENU_MAIN ? "MINESPCLONE MENU" :
         app_state == STATE_MENU_PLAY ? "PLAY GAME" :
         app_state == STATE_MENU_NEW_WORLD ? "NEW WORLD" :
         app_state == STATE_MENU_ENGINE ? "ENGINE SETTINGS" :
         app_state == STATE_MENU_RENDER ? "RENDER SETTINGS" :
         app_state == STATE_MENU_DISPLAY ? "DISPLAY SETTINGS" :
         app_state == STATE_MENU_WIFI ? "WI-FI SETTINGS" :
         app_state == STATE_MENU_LOG_SETTINGS ? "LOG SETTINGS" :
         app_state == STATE_MENU_LOG_CATEGORIES ? "LOG CATEGORIES" :
         app_state == STATE_MENU_LOG_STORAGE ? "LOG STORAGE" :
         app_state == STATE_MENU_LOG_TRIM_CONFIRM ? "DELETE OLD LOGS?" :
         app_state == STATE_MENU_WIFI_MODE ? "WI-FI MODE" :
         app_state == STATE_MENU_LOG_FILES ? "SAVED LOGS" : "WIPE LOGS?";
}

static void menuRenderDiagFinish(uint32_t startedUs, const char* kind) {
  const uint32_t elapsedUs = (uint32_t)(micros() - startedUs);
  static uint32_t maxElapsedUs = 0;
  static uint32_t lastReportMs = 0;
  if (elapsedUs > maxElapsedUs) maxElapsedUs = elapsedUs;
  const uint32_t nowMs = millis();
  // Keep the diagnostic quiet during rapidly refreshed log/status views while
  // still reporting unusually slow draws immediately.
  if ((uint32_t)(nowMs - lastReportMs) >= 1000U || elapsedUs >= 50000U) {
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
    const unsigned limit = result > 12 ? 12U : (unsigned)result;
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
      WiFi.scanDelete();
      wifi_scan_state = 0;
      wifi_ui_page = 0;
      menu_cursor = menuRowOfItem(MENU_ITEM_WIFI_SCAN);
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
      else { WiFi.scanDelete(); wifi_ui_page = 0; menu_cursor = menuRowOfItem(MENU_ITEM_WIFI_SCAN); applyWifiConfig(); menu_dirty = true; }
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
    if (select_pressed) { wifi_ui_page = 0; menu_cursor = menuRowOfItem(MENU_ITEM_WIFI_SCAN); menu_dirty = true; menu_sync_req = true; }
    return;
  }
}

static void wifiKeyboardTftClear(void*, uint16_t color) { lcd.fillScreen(color); }
static void wifiKeyboardTftFill(void*, int x, int y, int w, int h, uint16_t color) { lcd.fillRect(x, y, w, h, color); }
static void wifiKeyboardTftRect(void*, int x, int y, int w, int h, uint16_t color) { lcd.drawRect(x, y, w, h, color); }
static void wifiKeyboardTftLine(void*, int x, int y, int w, uint16_t color) { lcd.drawFastHLine(x, y, w, color); }
static void wifiKeyboardTftText(void*, const char* text, int x, int y, uint16_t fg, uint16_t bg, bool title) {
  menuFontDrawTft(text, x, y, fg, bg, 0, SCREEN_W, title ? &font_kouzuNx8 : &font_kouzuNx7);
}
static int wifiKeyboardTftTextWidth(void*, const char* text, bool title) {
  font_load(title ? &font_kouzuNx8 : &font_kouzuNx7, 1);
  return font_width(text ? text : "");
}
static deviceUiKeyboard::Backend wifiKeyboardTftBackend = {
  nullptr, wifiKeyboardTftClear, wifiKeyboardTftFill, wifiKeyboardTftRect,
  wifiKeyboardTftLine, wifiKeyboardTftText, wifiKeyboardTftTextWidth
};

static void renderWifiManagerTft() {
  const uint16_t bg = rgb565(10, 15, 28);
  const uint16_t head = rgb565(20, 35, 60);
  if (wifi_ui_page != 2) {
    lcd.fillScreen(bg);
    lcd.fillRect(0, 0, SCREEN_W, 16, head);
    const char* pageTitle = wifi_ui_page == 1 ? "SCAN WI-FI" : "WI-FI CONNECT";
    deviceUiDrawText(pageTitle, 4, 4, TFT_CYAN, head);
  }

  if (wifi_ui_page == 1) {
    if (wifi_scan_state == 1) {
      deviceUiDrawText("Scanning nearby networks...", 8, 40, TFT_YELLOW, bg);
      deviceUiDrawText("Please wait", 8, 54, TFT_LIGHTGREY, bg);
      deviceUiDrawText("SELECT: CANCEL", 8, 116, TFT_CYAN, bg);
    } else {
      if (wifi_scan_state == 3) deviceUiDrawText("Scan failed or timed out", 4, 20, TFT_LIGHTGREY, bg);
      else if (!wifi_scan_count) deviceUiDrawText("No networks found", 4, 20, TFT_LIGHTGREY, bg);
      else deviceUiDrawTextf(4, 20, TFT_LIGHTGREY, bg, "Found %u networks", (unsigned)wifi_scan_count);
      const int total = (int)wifi_scan_count + 2;
      const int visible = 8;
      int top = wifi_scan_cursor - visible + 1; if (top < 0) top = 0;
      const int maxTop = total > visible ? total - visible : 0; if (top > maxTop) top = maxTop;
      for (int row = 0; row < visible; ++row) {
        const int index = top + row;
        if (index >= total) break;
        const int y = 32 + row * 10;
        const bool selected = index == wifi_scan_cursor;
        const uint16_t rowBg = selected ? rgb565(16, 185, 129) : bg;
        const uint16_t rowFg = selected ? TFT_BLACK : TFT_WHITE;
        lcd.fillRect(0, y, SCREEN_W, 10, rowBg);
        if (index < wifi_scan_count) {
          char ssidLabel[15]; platformSnprintf(ssidLabel, sizeof(ssidLabel), "%.14s", wifi_scan_ssids[index]);
          deviceUiDrawText(ssidLabel, 3, y + 1, rowFg, rowBg, 3, 88);
          deviceUiDrawTextf(91, y + 1, rowFg, rowBg, "%d", (int)wifi_scan_rssi[index]);
          deviceUiDrawText(wifi_scan_locked[index] ? "*" : "-", 118, y + 1, rowFg, rowBg, 118, SCREEN_W);
        } else if (index == wifi_scan_count) deviceUiDrawText("Scan Again", 3, y + 1, rowFg, rowBg);
        else deviceUiDrawText("Back", 3, y + 1, rowFg, rowBg);
      }
    }
    if (wifi_scan_state != 1) deviceUiDrawText("UP/DN  SELECT", 4, 116, TFT_CYAN, bg);
  } else if (wifi_ui_page == 2) {
    deviceUiKeyboard::State keyboardState = {
      wifi_keyboard_upper != 0,
      wifi_keyboard_numbers != 0,
      wifi_keyboard_symbols != 0,
      wifi_password_visible != 0,
      wifi_keyboard_key,
      wifi_candidate_ssid,
      wifi_password_input,
      wifi_keyboard_lock,
      wifi_password_cursor,
      wifiCaretOn(millis()),
      wifi_clear_armed
    };
    wifi_caret_shown = (int8_t)keyboardState.caretOn;
    deviceUiKeyboard::render(wifiKeyboardTftBackend, keyboardState);
  } else if (wifi_ui_page == 3) {
    const uint16_t statusFg = wifi_manager_connect_state == 1 ? TFT_YELLOW : wifi_manager_connect_state == 2 ? TFT_GREEN : TFT_RED;
    deviceUiDrawText(wifi_manager_connect_state == 1 ? "Connecting..." : wifi_manager_connect_state == 2 ? "Connected!" : "Connection failed", 8, 38, statusFg, bg);
    deviceUiDrawTextf(8, 54, TFT_WHITE, bg, "%.20s", wifi_candidate_ssid);
    deviceUiDrawText(wifi_manager_connect_state == 1 ? "Waiting for DHCP..." : wifi_manager_connect_state == 2 ? "Credentials saved" : "Saved settings unchanged", 8, 78, TFT_LIGHTGREY, bg);
    deviceUiDrawText("SELECT: RETURN", 8, 112, TFT_LIGHTGREY, bg);
  }
  if (wifi_ui_page != 2) lcd.drawFastHLine(0, 126, SCREEN_W, TFT_DARKGREY);
}

static void renderMenuScreenTft() {
  if (app_state == STATE_MENU_WIFI && wifi_ui_page != 0) {
    // V63ce: these pages show neither the console nor the status footer, so only a page change (menu_dirty: scan
    // finished, connect state, key press) redraws them. Before, every log line repainted the whole screen (flicker,
    // and with Debug Trace a loop: each render logged a trace line that caused the next render).
    menu_status_dirty = false; menu_console_dirty = false;
    if (!menu_dirty) return;
    menu_dirty = false;
    renderWifiManagerTft();
    return;
  }
  const uint32_t renderStartedUs = micros();
  if (!menu_dirty && (menu_show_log || menu_show_file_log) &&
      (menu_status_dirty || menu_console_dirty))
    menu_dirty = true;
  if (!menu_dirty) {
    if (menu_status_dirty || menu_console_dirty) {
      MinespcloneDiag::setStageQuiet(MinespcloneDiag::STAGE_MENU_RENDER_CONSOLE);
      menuRenderConsole(menu_status_dirty, menu_console_dirty,
                        menu_live_console_top, menu_live_console_rows);
      menu_status_dirty = false;
      menu_console_dirty = false;
      menuRenderDiagFinish(renderStartedUs, "console-only");
    }
    return;
  }
  menu_dirty = false;
  MinespcloneDiag::setStageQuiet(MinespcloneDiag::STAGE_MENU_RENDER_PREPARE);

  DeviceMenuItem items[8] = {};
  char values[8][20] = {};
  int count = 0;
  menuBuildItems(items, values, count);
  menuAssignTftDescriptions(items, count);
  if (count <= 0) {
    menuRenderDiagFinish(renderStartedUs, "empty");
    return;
  }
  if (menu_cursor < 0) menu_cursor = 0;
  if (menu_cursor >= count) menu_cursor = (int8_t)(count - 1);

  const char* title = menuTitleForState();
  MinespcloneDiag::setStageQuiet(MinespcloneDiag::STAGE_MENU_RENDER_CLEAR);
  lcd.fillScreen(rgb565(10, 15, 28));
  MinespcloneDiag::setStageQuiet(MinespcloneDiag::STAGE_MENU_RENDER_HEADER);
  lcd.fillRect(0, 0, SCREEN_W, 16, rgb565(20, 35, 60));
  lcd.drawFastHLine(0, 16, SCREEN_W, TFT_CYAN);
  const uint16_t headerBg = rgb565(20, 35, 60);
  // Use the larger Nx8 font for the title; page text and all other TFT
  // menu elements retain the default Nx7 font. Nx8 title widths fit the
  // 94-pixel title lane beside the page indicator.
  MinespcloneDiag::setStageQuiet(MinespcloneDiag::STAGE_MENU_RENDER_TITLE);
  menuFontDrawTft(title, 4, 4, TFT_CYAN, headerBg, 4, SCREEN_W - 30,
                  &font_kouzuNx8);
  char pageText[12];
  if (menu_show_log) platformSnprintf(pageText, sizeof(pageText), "LIVE-%u", menu_history_scroll);
  else if (menu_show_file_log) platformSnprintf(pageText, sizeof(pageText), "OLD-%u", menu_saved_log_scroll);
  else platformSnprintf(pageText, sizeof(pageText), "%d/%d", (int)menu_cursor + 1, count);
  MinespcloneDiag::setStageQuiet(MinespcloneDiag::STAGE_MENU_RENDER_PAGE);
  const int pageWidth = menuFontWidth(pageText);
  menuFontDrawTft(pageText, SCREEN_W - pageWidth - 4, 4, TFT_LIGHTGREY,
                  headerBg, SCREEN_W - pageWidth - 4, SCREEN_W - 2);

  if (menu_show_log) {
    MinespcloneDiag::setStageQuiet(MinespcloneDiag::STAGE_MENU_RENDER_LOG);
    // Keep the pinned two-line HUD visible even in the full-screen log view.
    // The log viewport occupies everything between the title and bottom HUD.
    const int hudTop = SCREEN_H - 16;
    const unsigned visibleLogRows = (unsigned)(hudTop - 18) / 8U;
    const unsigned maxOffset = menu_console.maxHistoryOffsetFor(visibleLogRows);
    if (menu_history_scroll > maxOffset) menu_history_scroll = maxOffset;
    lcd.fillRect(0, 17, SCREEN_W, hudTop - 17, TFT_BLACK);
    menuFontBeginTft(TFT_BLACK, 4, SCREEN_W - 4);
    for (unsigned row = 0; row < visibleLogRows; ++row) {
      int x = 4;
      const int y = 21 + (int)row * 8; // 3px lower for improved Show Log text alignment.
      for (unsigned col = 0; col < MenuConsole::COLS; ++col) {
        const char ch = menu_console.windowChar(row, col, menu_history_scroll, visibleLogRows);
        const uint16_t color = menu_console.windowColor(row, col, menu_history_scroll, visibleLogRows);
        const int advance = menuFontCharTftRaw(ch, x, y, color);
        if (advance > 0) x += advance;
        if (x >= SCREEN_W - 4) break;
      }
    }
    menuFontEndTft();
    MinespcloneDiag::setStageQuiet(MinespcloneDiag::STAGE_MENU_RENDER_CONSOLE);
    menuRenderConsole(true, false, hudTop, 0);
    menu_status_dirty = false;
    menu_console_dirty = false;
    menuRenderDiagFinish(renderStartedUs, "log");
    return;
  }
  if (menu_show_file_log) {
    MinespcloneDiag::setStageQuiet(MinespcloneDiag::STAGE_MENU_RENDER_LOG);
    const int hudTop = SCREEN_H - 16;
    const unsigned visibleLogRows = (unsigned)(hudTop - 18) / 8U;
    menuLogRenderSavedFile(visibleLogRows);
    MinespcloneDiag::setStageQuiet(MinespcloneDiag::STAGE_MENU_RENDER_CONSOLE);
    menuRenderConsole(true, false, hudTop, 0);
    menu_status_dirty = false;
    menu_console_dirty = false;
    menuRenderDiagFinish(renderStartedUs, "saved-log");
    return;
  }

  const int visible = 4;
  const int focusRow = menu_scroll_direction > 0 ? 2 : 1;
  int top = menu_cursor - focusRow;
  if (top < 0) top = 0;
  const int maxTop = count > visible ? count - visible : 0;
  if (top > maxTop) top = maxTop;
  MinespcloneDiag::setStageQuiet(MinespcloneDiag::STAGE_MENU_RENDER_ITEMS);
  for (int row = 0; row < visible; ++row) {
    const int index = top + row;
    const int y = 18 + row * 10;
    const bool selected = index == menu_cursor;
    const uint16_t bg = selected ? rgb565(16, 185, 129) : rgb565(10, 15, 28);
    const uint16_t fg = selected ? TFT_BLACK : TFT_WHITE;
    lcd.fillRect(0, y, SCREEN_W, 10, bg);
    if (index >= count) continue;
    menuFontDrawTft(selected ? ">" : " ", 3, y + 1, fg, bg, 3, 9);
    const char* label = items[index].label ? items[index].label : "";
    if (items[index].value && items[index].value[0]) {
      const int valueWidth = menuFontWidth(items[index].value);
      const int valueX = SCREEN_W - valueWidth - 4;
      menuFontDrawTft(label, 10, y + 1, fg, bg, 10, valueX - 3);
      menuFontDrawTft(items[index].value, valueX, y + 1, fg, bg, valueX, SCREEN_W - 2);
    } else {
      menuFontDrawTft(label, 10, y + 1, fg, bg, 10, SCREEN_W - 4);
    }
  }
  if (count > visible) {
    const int trackY = 18, trackH = 40;
    const int thumbH = (trackH * visible / count) < 7 ? 7 : trackH * visible / count;
    const int thumbY = trackY + (maxTop ? (trackH - thumbH) * top / maxTop : 0);
    lcd.fillRect(SCREEN_W - 2, trackY, 2, trackH, TFT_DARKGREY);
    lcd.fillRect(SCREEN_W - 2, thumbY, 2, thumbH, TFT_CYAN);
  }

  // Paint a temporary description canvas, then use the renderer's final
  // cursor position as the panel boundary. Empty descriptions create no panel.
  const uint16_t panelBg = rgb565(17, 24, 39);
  // Clear the whole lower viewport first so a previous description cannot
  // leave stale pixels when the newly selected item has no description.
  lcd.fillRect(0, 59, SCREEN_W, SCREEN_H - 75, TFT_BLACK);
  int descriptionBottom = 60;
  const char* selectedDescription = items[(int)menu_cursor].tftDescription;
  const bool descriptionPresent = selectedDescription &&
      menuTftDescriptionChar(selectedDescription, 0, items[(int)menu_cursor].tftDescriptionInProgmem) != '\0';
  if (descriptionPresent) {
    lcd.fillRect(0, 60, SCREEN_W, SCREEN_H - 76, panelBg);
    lcd.drawFastHLine(0, 59, SCREEN_W, TFT_DARKGREY);
  }
  MinespcloneDiag::setStageQuiet(MinespcloneDiag::STAGE_MENU_RENDER_DESCRIPTION);
  const bool hasDescription = menuRenderDescription(items[(int)menu_cursor], descriptionBottom);
  if (hasDescription) {
    if (descriptionBottom > SCREEN_H - 16) descriptionBottom = SCREEN_H - 16;
    lcd.fillRect(0, 60, 2, descriptionBottom - 60, TFT_CYAN);
    lcd.drawFastHLine(0, descriptionBottom, SCREEN_W, TFT_DARKGREY);
    menu_live_console_top = descriptionBottom + 1;
  } else {
    // nullptr and empty strings suppress the panel entirely, including rules.
    menu_live_console_top = 60;
  }

  // The rolling console consumes all remaining space above the fixed bottom HUD.
  const int hudTop = SCREEN_H - 16;
  if (menu_live_console_top < 60) menu_live_console_top = 60;
  if (menu_live_console_top > hudTop) menu_live_console_top = hudTop;
  menu_live_console_rows = (unsigned)(hudTop - menu_live_console_top) / 8U;
  lcd.fillRect(0, menu_live_console_top, SCREEN_W,
               hudTop - menu_live_console_top, TFT_BLACK);
  MinespcloneDiag::setStageQuiet(MinespcloneDiag::STAGE_MENU_RENDER_CONSOLE);
  menuRenderConsole(true, true, menu_live_console_top, menu_live_console_rows);
  menu_status_dirty = false;
  menu_console_dirty = false;
  menuRenderDiagFinish(renderStartedUs, "full");
}


// SSD1306 menu content is separate from input/action handling. The physical
// OLED binds to LovyanGFX's panel buffer. Preview builds allocate their portable
// 1 KiB canvas lazily from the heap, so OLED storage does not occupy static DRAM
// in builds where the feature is disabled.
static OledMenuCanvas oled_menu_canvas;

// OLED-only animation state. The menu itself remains event-driven; these
// clocks request a redraw only while a marquee is moving or a HUD slide changes.
// Plain one-line text of the shared menu description: ANSI colour sequences removed, runs of white space
// collapsed. Reads flash or RAM through menuTftDescriptionChar(). Truncates at cap-1.
static void menuPlainDescription(const DeviceMenuItem& item, char* out, size_t cap) {
  if (!cap) return;
  size_t n = 0; bool space = true;
  const char* text = item.tftDescription;
  if (text) {
    for (size_t i = 0; n + 1 < cap; ) {
      const char ch = menuTftDescriptionChar(text, i++, item.tftDescriptionInProgmem);
      if (!ch) break;
      if ((uint8_t)ch == 0x1B) {                       // ESC [ ... final byte (@..~)
        if (menuTftDescriptionChar(text, i, item.tftDescriptionInProgmem) == '[') {
          ++i;
          for (;;) {
            const char c = menuTftDescriptionChar(text, i++, item.tftDescriptionInProgmem);
            if (!c || (c >= '@' && c <= '~')) break;
          }
        }
        continue;
      }
      if (ch == ' ' || ch == '\t' || ch == '\n') { if (!space) out[n++] = ' '; space = true; continue; }
      out[n++] = ch; space = false;
    }
  }
  while (n && out[n - 1] == ' ') --n;
  out[n] = 0;
}

static uint32_t oled_menu_hud_last_ms = 0;
static OledMarqueeState oled_menu_marquee = {0, 0, 0, 0};
static int oled_menu_row1_w = 0;
static int oled_menu_row2_w = 0;
static int oled_menu_hud_slide = 0;
static int oled_menu_scroll_state = -1;
static int oled_menu_scroll_cursor = -1;

static void oledMenuAnimationTick(uint32_t now) {
  bool redraw = false;
  if (oled_menu_hud_last_ms == 0) oled_menu_hud_last_ms = now;
  if ((uint32_t)(now - oled_menu_hud_last_ms) >= 4000U) {
    const uint32_t steps = (uint32_t)(now - oled_menu_hud_last_ms) / 4000U;
    oled_menu_hud_last_ms += steps * 4000U;
    if (steps & 1U) oled_menu_hud_slide ^= 1;
    redraw = true;
  }

  if (oledMarqueeTick(oled_menu_marquee, now)) redraw = true;
  if (redraw) menu_dirty = true;
}

// V63bs: with an OLED the canvas is bound to the panel at boot; without one (TFT, or the TFT preview build) the
// canvas gets its own 1 KB buffer on first use.
static uint8_t* oled_menu_framebuffer = nullptr;
static bool ensureOledMenuCanvas() {
  if (oled_menu_canvas.hasTarget()) return true;
  if (displayHasOled()) return false;
  oled_menu_framebuffer = (uint8_t*)malloc(OLED_MENU_FB_SIZE);
  if (!oled_menu_framebuffer) return false;
  memset(oled_menu_framebuffer, 0, OLED_MENU_FB_SIZE);
  oled_menu_canvas.bind(oled_menu_framebuffer);
  return true;
}

#if MINESPCLONE_SSD1306_MENU
// Start the SSD1306 found by displayDetect() and point the 1-bit canvas at its page buffer (setup() and host tools).
static bool oledMenuAttachPanel() {
  if (!platformBeginSsd1306Menu()) return false;
  const int direct = platformOledDirectProbe();
  if (direct != 0) {
    oled_menu_canvas.bindDirect(oled.framebuffer(), direct == 2);
    platformLog("[OLED] direct page framebuffer (%s)\n", direct == 2 ? "flip180" : "identity");
  } else {
    oled_menu_canvas.bindPixelSink(&oled, platformOledMenuDrawPixel, platformOledMenuClear);
    platformLog("[OLED] direct probe failed; using per-pixel sink\n");
  }
  return true;
}
#endif

#if MINESPCLONE_OLED_MENU_PREVIEW
static uint16_t oled_preview_row[OLED_MENU_W];
#endif

// Push the finished 128x64 canvas to the panel (SSD1306) or the TFT preview.
static void oledMenuPresent() {
#if MINESPCLONE_SSD1306_MENU
  if (displayHasOled()) {
    if (!platformPresentOledMenu(oled_menu_canvas.pixels, OLED_MENU_FB_SIZE))
      platformLog("[OLED] Menu frame not sent (display unavailable)\n");
    return;
  }
#endif
#if MINESPCLONE_OLED_MENU_PREVIEW
  lcd.fillScreen(TFT_BLACK);
  lcd.startWrite();
  for (int y = 0; y < OLED_MENU_H; ++y) {
    const uint16_t lit = y < 16 ? rgb565(255, 218, 72) : rgb565(38, 145, 210);
    for (int x = 0; x < OLED_MENU_W; ++x)
      oled_preview_row[x] = oled_menu_canvas.pixel(x, y) ? lit : TFT_BLACK;
    lcd.pushImage(0, 32 + y, OLED_MENU_W, 1, oled_preview_row);
  }
  lcd.endWrite();
  lcd.drawRect(0, 31, OLED_MENU_W, OLED_MENU_H + 2, TFT_DARKGREY);
#endif
}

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
    const int cx = 64, y0 = 6, half = 24, side = 26;      // top diamond 48x24, faces 26 px tall
    auto speck = [](int x, int y) { return (unsigned)((x * 31 + y * 17) ^ (x * y)) & 7U; };
    for (int x = cx - half; x < cx + half; ++x) {
      const int d = x < cx ? cx - 1 - x : x - cx;          // 0 at the middle columns
      const int span = half - d;                            // half-height of the diamond at this column
      const int top = y0 + half / 2 - span / 2, bottom = y0 + half / 2 + span / 2;
      for (int y = top; y <= bottom; ++y) {                 // grass top
        const unsigned k = speck(x, y);
        lcd.drawPixel(x, y, k == 0 ? rgb565(52, 140, 44) : k == 1 ? rgb565(110, 204, 86) : rgb565(78, 172, 62));
      }
      const bool left = x < cx;
      const int fringe = 3 + (int)(speck(x, 1) & 3U);       // jagged grass edge down the side
      for (int y = bottom + 1; y <= bottom + side; ++y) {
        const unsigned k = speck(x, y);
        uint16_t c;
        if (y - bottom <= fringe) c = left ? rgb565(62, 150, 50) : rgb565(44, 116, 38);
        else if (left) c = k == 0 ? rgb565(104, 68, 38) : k == 1 ? rgb565(160, 110, 66) : rgb565(134, 90, 52);
        else c = k == 0 ? rgb565(74, 48, 26) : k == 1 ? rgb565(118, 80, 46) : rgb565(98, 64, 36);
        lcd.drawPixel(x, y, c);
      }
    }
    lcd.fillRect(cx - 20, y0 + half + side + 2, 40, 1, rgb565(4, 6, 12));   // soft shadow line
    lcd.fillRect(cx - 14, y0 + half + side + 3, 28, 1, rgb565(4, 6, 12));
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
    static const char title[] = "MINESPCLONE";
    font_load(&font_kouzuNx8, 1);
    const int tw = font_width(title);                       // V63br: title in the bigger Nx8 font
    menuFontDrawTft(title, (SCREEN_W - tw) / 2, 66, TFT_WHITE, bg, 0, SCREEN_W, &font_kouzuNx8);
    static const char ver[] = MINESPCLONE_VERSION;
    const int w = menuFontWidth(ver) + 10, x = (SCREEN_W - w) / 2, y = 80;
    const uint16_t pill = rgb565(34, 197, 94);
    lcd.fillRect(x + 1, y, w - 2, 12, pill); lcd.fillRect(x, y + 1, w, 10, pill);
    deviceUiDrawText(ver, x + 5, y + 2, rgb565(6, 30, 14), pill);
    static const char sub[] = "ESP voxel engine";
    deviceUiDrawText(sub, (SCREEN_W - menuFontWidth(sub)) / 2, 98, rgb565(140, 160, 190), bg);
    char info[32];
    platformSnprintf(info, sizeof info, "%u KB free  loading...", (unsigned)(ESP.getFreeHeap() / 1024));
    deviceUiDrawText(info, (SCREEN_W - menuFontWidth(info)) / 2, 112, rgb565(90, 100, 120), bg);
  }
  }
}

// 1-bit versions of the Wi-Fi manager pages and the live log viewer. Returns true when it drew the frame.
static bool renderOledSpecialScreen() {
  // No dirty-flag test here: renderMenuScreen() clears menu_dirty before it calls us, and a special screen must win
  // over the plain menu page every time it is asked to draw (V63aq).
  const bool wifiPage = app_state == STATE_MENU_WIFI && wifi_ui_page != 0;
  if (!wifiPage && !menu_show_log && !menu_show_file_log) return false;
  if (wifiPage) {
    if (wifi_ui_page == 1) {
      deviceOledScreens::ScanView v{wifi_scan_state, wifi_scan_count, wifi_scan_cursor, wifi_scan_ssids,
                                    wifi_scan_rssi, wifi_scan_locked, (unsigned)(millis() / 250U)};
      deviceOledScreens::renderScan(oled_menu_canvas, v);
    } else if (wifi_ui_page == 2) {
      deviceOledScreens::KeyboardView v{wifi_keyboard_upper != 0, wifi_keyboard_numbers != 0, wifi_keyboard_symbols != 0,
                                        wifi_password_visible != 0, wifi_keyboard_key,
                                        wifi_candidate_ssid, wifi_password_input, wifi_keyboard_lock,
                                        wifi_password_cursor, wifiCaretOn(millis()), wifi_clear_armed};
      wifi_caret_shown = (int8_t)v.caretOn;
      deviceOledScreens::renderKeyboard(oled_menu_canvas, v);
    } else {
      deviceOledScreens::renderConnect(oled_menu_canvas, wifi_manager_connect_state, wifi_candidate_ssid);
    }
  } else if (menu_show_file_log) {
    static const unsigned kRows = deviceOledScreens::LOG_ROWS;
    char lines[kRows][28];
    bool alerts[kRows];
    unsigned maxOffset = 0;
    static char title[16];
    const char* base = strrchr(menu_log_view_path, '/');
    const char* digits = base ? base + 1 + 8 : "";           // "session_000002.txt" -> "000002"
    platformSnprintf(title, sizeof(title), "LOG #%.6s", strlen(digits) >= 6 ? digits : "?");
    if (!menuLogFetchSavedWindow(kRows, lines, alerts, menu_saved_log_scroll, maxOffset))
      platformSnprintf(lines[0], sizeof(lines[0]), "Cannot open file");
    deviceOledScreens::LogWindow w{title, menu_saved_log_scroll, maxOffset, kRows, lines, alerts};
    deviceOledScreens::renderLogWindow(oled_menu_canvas, w);
  } else {
    // 5 rows x 24 columns from the shared MenuConsole window; red cells mark an alert row.
    static const unsigned kRows = deviceOledScreens::LOG_ROWS;
    char lines[kRows][28];
    bool alerts[kRows];
    const unsigned maxOffset = menu_console.maxHistoryOffsetFor(kRows);
    if (menu_history_scroll > maxOffset) menu_history_scroll = maxOffset;
    for (unsigned r = 0; r < kRows; ++r) {
      unsigned n = 0;
      alerts[r] = false;
      for (unsigned col = 0; col < MenuConsole::COLS; ++col) {
        lines[r][n++] = menu_console.windowChar(r, col, menu_history_scroll, kRows);
        if (menu_console.windowColor(r, col, menu_history_scroll, kRows) != 0xC618) alerts[r] = true;
      }
      while (n && lines[r][n - 1] == ' ') --n;
      lines[r][n] = '\0';
    }
    deviceOledScreens::LogWindow w{"LIVE LOG", menu_history_scroll, maxOffset, kRows, lines, alerts};
    deviceOledScreens::renderLogWindow(oled_menu_canvas, w);
  }
  menu_dirty = false; menu_status_dirty = false; menu_console_dirty = false;
  oledMenuPresent();
  return true;
}

static void renderOledMenuScreen() {
  oled_game_clear_pending = true;
  if (!ensureOledMenuCanvas()) {
    platformLog("[OLED] Menu framebuffer unavailable; using TFT menu\n");
    if (displayHasTft()) renderMenuScreenTft();
    return;
  }
  if (renderOledSpecialScreen()) return;
  DeviceMenuItem sharedItems[8] = {};
  char values[8][20] = {};
  int count = 0;
  menuBuildItems(sharedItems, values, count);
  if (count <= 0) return;
  if (menu_cursor < 0) menu_cursor = 0;
  if (menu_cursor >= count) menu_cursor = (int8_t)(count - 1);

  const char* title = menuTitleForState();
  char pageText[12];
  platformSnprintf(pageText, sizeof(pageText), "%d/%d", (int)menu_cursor + 1, count);

  // Both displays read the description from the same shared table (by item ID).
  menuAssignTftDescriptions(sharedItems, count);
  char description1[160];
  char description2[2] = "";
  menuPlainDescription(sharedItems[(int)menu_cursor], description1, sizeof(description1));
  oled_menu_row1_w = OledMenuCanvas::textWidthSmall(description1);
  oled_menu_row2_w = 0;
  const int maxT = oledMarqueeOverflowPx(oled_menu_row1_w);

  // Restart the marquee whenever the selected item/page (or its text length) changes.
  if (oled_menu_scroll_state != (int)app_state ||
      oled_menu_scroll_cursor != (int)menu_cursor ||
      oled_menu_marquee.maxT != maxT) {
    oled_menu_scroll_state = (int)app_state;
    oled_menu_scroll_cursor = (int)menu_cursor;
    oledMarqueeReset(oled_menu_marquee, millis(), maxT);
  }
  const int scroll1 = oledMarqueeScrollPx(oled_menu_marquee.t, oled_menu_row1_w);
  const int scroll2 = 0;

  const bool staAvailable = cfg.wifi_mode != 1;
  const bool apAvailable = cfg.wifi_mode != 2;
  const bool staConnected = staAvailable && ws_ctrl.sta_connected;
  const bool apActive = apAvailable && ws_ctrl.ap_ip_str[0] &&
      strcmp(ws_ctrl.ap_ip_str, "0.0.0.0") != 0;
  char hud1[40], hud2[2];
  if (oled_menu_hud_slide == 0) {
    if (!staAvailable) platformSnprintf(hud1, sizeof(hud1), "STA DISABLED");
    else if (staConnected) platformSnprintf(hud1, sizeof(hud1), "STA READY %s", ws_ctrl.sta_ip_str);
    else if (ws_ctrl.sta_connecting) platformSnprintf(hud1, sizeof(hud1), "STA AVAILABLE / CONNECTING");
    else platformSnprintf(hud1, sizeof(hud1), "STA AVAILABLE / WAITING");
  } else {
    if (!apAvailable) platformSnprintf(hud1, sizeof(hud1), "AP DISABLED");
    else if (apActive) platformSnprintf(hud1, sizeof(hud1), "AP READY %s", ws_ctrl.ap_ip_str);
    else platformSnprintf(hud1, sizeof(hud1), "AP AVAILABLE / INACTIVE");
  }
  hud2[0] = '\0';   // one-line HUD since V63ao

  OledMenuItem oledItems[8] = {};
  for (int i = 0; i < count; ++i) {
    oledItems[i].label = sharedItems[i].label;
    oledItems[i].value = sharedItems[i].value;
  }
  renderOledMenu(oled_menu_canvas, title, pageText, oledItems, count,
                 menu_cursor, description1, description2, hud1, hud2,
                 menu_scroll_direction, true, true,
                 scroll1, scroll2);

  oledMenuPresent();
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
    if (page == MENU_PAGE_WIFI_SETTINGS) wifi_ui_page = 0;
    if (page == MENU_PAGE_LOG_FILES) menuLogRefreshFiles();
    if (page == MENU_PAGE_LOG_STORAGE) menuLogRefreshUsage();
    app_state = menuStateForPage(page);
    menu_cursor = page == MENU_PAGE_WIFI_MODE && cfg.wifi_mode < 3 ? cfg.wifi_mode : 0;   // V63cg: on the current mode
  }
  menu_dirty = true; menu_sync_req = true;
}
static void menuLeavePage(MenuPageId target) {
  const MenuPageId from = menuPageForState(app_state);
  app_state = menuStateForPage(target);
  menu_cursor = 0;
  const int n = menuItemCountForState();
  for (int i = 0; i < n; ++i) {
    MenuDescriptor d = {};
    if (menuDescriptorForId(menuTftItemIdForIndex(i), d) && d.action == MENU_ACTION_ENTER_MENU && menuParamPage(d.parameter) == from) { menu_cursor = i; break; }
  }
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
  const int kind = menu_show_log ? 1 : (menu_show_file_log ? 2 : (app_state == STATE_MENU_WIFI && wifi_ui_page ? 2 + wifi_ui_page : 0));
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
  if (menu_show_log) platformLog("[UI] %s menu | viewing live log\n", UI_MENU_KIND);
  else if (menu_show_file_log) platformLog("[UI] %s menu | viewing saved log %s (%u rows)\n", UI_MENU_KIND, menu_log_view_path, menu_saved_log_total_rows);
  else if (kind >= 3) platformLog("[UI] %s menu | %s\n", UI_MENU_KIND, kind == 3 ? "Wi-Fi scan list" : kind == 4 ? "Wi-Fi password keyboard" : "Wi-Fi connecting");
  else platformLog("[UI] %s menu | page %s\n", UI_MENU_KIND, title);
}

static void handleMenuAction(int nav_dir, int adj_dir, bool select_pressed) {
  if (app_state == STATE_MENU_WIFI && wifi_ui_page != 0) {
    wifiManagerHandleInput(nav_dir, adj_dir, select_pressed);
    return;
  }
  const int max_items = menuItemCountForState();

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
    menu_cursor = (menu_cursor + nav_dir + max_items) % max_items;
    menu_dirty = true;
    menu_sync_req = true;
  }

  if (adj_dir == 0 && !select_pressed) return;
  int delta = (adj_dir != 0) ? adj_dir : 1;

  if (menuRunDescriptorAction(select_pressed)) return;
  if (app_state == STATE_MENU_MAIN) return;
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

static void updateMenuInput() {
  static uint16_t prev_ws_mask = 0;
  static uint32_t last_nav_ms = 0;
  static uint32_t nav_hold_start_ms = 0;
  static uint32_t nav_repeat_ms = 0;
  static int8_t nav_hold_dir = 0;
  uint32_t now = millis();

  int nav_dir = 0, adj_dir = 0;
  bool sel = false;

  uint16_t km = ws_ctrl.key_mask;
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
  if (nav_dir == 0 && heldDir != 0 && nav_hold_start_ms != 0 &&
      (uint32_t)(now - nav_hold_start_ms) >= 500U &&
      (uint32_t)(now - nav_repeat_ms) >= 75U) {
    nav_dir = heldDir;
    nav_repeat_ms = now;
  }
  if (rising & ((1U << 2) | (1U << 6))) adj_dir = -1;
  if (rising & ((1U << 3) | (1U << 7))) adj_dir = +1;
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
    while (Serial.available() > 0) {
      char c = (char)Serial.read();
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
        wifi_ui_page = 0;
        app_state = STATE_MENU_MAIN; menu_cursor = 0; menu_dirty = true; menu_sync_req = true;
      }
    }
  }

  if ((nav_dir != 0 || adj_dir != 0 || sel) && (now - last_nav_ms > 90)) {
    last_nav_ms = now;
    handleMenuAction(nav_dir, adj_dir, sel);
  }
}

// ============================================================================
// 9. PLAYER PHYSICS, SERVER TELEMETRY/CHUNKS & MULTI RENDER MODES
// ============================================================================
static void updatePlayer(float dt) {
  uint32_t now = millis();
  float move_fwd = 0.0f, move_strafe = 0.0f;
  bool sprint_req = false, jump_req = false;
  bool mine_req = ws_ctrl.mine_req;
  bool place_req = ws_ctrl.place_req;
  ws_ctrl.mine_req = false;
  ws_ctrl.place_req = false;

  const uint16_t km = ws_ctrl.key_mask;
  if (ws_ctrl.command_pending) {
    static char queued_command[96];
    memcpy(queued_command, (const void*)ws_ctrl.command_line, sizeof(queued_command));
    queued_command[sizeof(queued_command)-1]='\0';
    ws_ctrl.command_pending=false;
    ws_console_capture=true;
    worldHandleConsoleCommand(queued_command);
    ws_console_capture=false;
  }
  static bool space_was_down=false;
  static uint32_t last_space_press_ms=0;
  static bool have_space_press=false;
  bool space_toggled=false;
  const bool space_down=(km & (1U << 4))!=0;
  if (space_down && !space_was_down) {
    if (have_space_press && (uint32_t)(now-last_space_press_ms)<=350U) {
      player.freefly=!player.freefly;
      player.vy=0.0f; player.on_ground=false;
      space_toggled=true;
      platformLog("[FLY] freefly=%s (double-space)\n",player.freefly?"true":"false");
      have_space_press=false;
    } else { last_space_press_ms=now; have_space_press=true; }
  }
  space_was_down=space_down;
  if (km & (1U << 0)) move_fwd += 1.0f;
  if (km & (1U << 1)) move_fwd -= 1.0f;
  if (km & (1U << 2)) move_strafe -= 1.0f;
  if (km & (1U << 3)) move_strafe += 1.0f;
  if ((km & (1U << 4)) && !space_toggled) jump_req = true;
  if (km & (1U << 5)) sprint_req = true;

  const float arrow_turn_speed  = 1.85f;
  const float arrow_pitch_speed = 1.40f;
  if (km & (1U << 6)) player.yaw -= arrow_turn_speed * dt;
  if (km & (1U << 7)) player.yaw += arrow_turn_speed * dt;
  if (km & (1U << 8)) player.pitch += arrow_pitch_speed * dt;
  if (km & (1U << 9)) player.pitch -= arrow_pitch_speed * dt;

  if (ws_ctrl.pending_dyaw != 0.0f || ws_ctrl.pending_dpitch != 0.0f) {
    player.yaw += ws_ctrl.pending_dyaw;
    player.pitch += ws_ctrl.pending_dpitch;
    ws_ctrl.pending_dyaw = 0.0f;
    ws_ctrl.pending_dpitch = 0.0f;
  }

  // Serial gameplay retains single-key WASD controls while also accepting
  // line commands beginning with "set ". The four-character prefix is held
  // briefly so a fragmented UART packet cannot turn the command into movement.
  static char command_line[96];
  static uint8_t command_len=0;
  static bool command_active=false, command_overflow=false;
  static char set_prefix[4];
  static uint8_t set_prefix_len=0;
  static uint32_t set_prefix_since=0;
  bool stop_requested=false;

  auto applySerialMove = [&](char c) {
    player.auto_demo = false;
    player.last_input_ms = now;
    switch (c) {
      case 'w': case 'W': move_fwd += 1.0f; break;
      case 's': case 'S': move_fwd -= 1.0f; break;
      case 'd': case 'D': move_strafe += 1.0f; break;
      case 'a': case 'A': move_strafe -= 1.0f; break;
      case 'j': case 'J': player.yaw -= 0.14f; break;
      case 'l': case 'L': player.yaw += 0.14f; break;
      case 'i': case 'I': player.pitch += 0.10f; break;
      case 'k': case 'K': player.pitch -= 0.10f; break;
      case ' ': jump_req = true; break;
      case 'e': case 'E': mine_req = true; break;
      case 'q': case 'Q': place_req = true; break;
      case 'm': case 'M':
        if(!stopWorldFromMenu())platformLog("Save/stop did not complete; see [World] diagnostics\n");
        stop_requested=true;
        break;
      case '1': player.selected_block = BLOCK_COBBLESTONE; break;
      case '2': player.selected_block = BLOCK_PLANKS; break;
      case '3': player.selected_block = BLOCK_GRASS; break;
      default: break;
    }
  };

  while (Serial.available() > 0) {
    char c=(char)Serial.read();
    if (command_active) {
      if (c=='\r' || c=='\n') {
        if (command_overflow) platformLog("[CMD] ERR command too long (max 95 characters)\n");
        else { command_line[command_len]='\0'; worldHandleConsoleCommand(command_line); }
        command_active=false; command_overflow=false; command_len=0;
      } else if (c==8 || c==127) {
        if (command_len) --command_len;
      } else if ((unsigned char)c>=32) {
        if (command_len < sizeof(command_line)-1) command_line[command_len++]=c;
        else command_overflow=true;
      }
      continue;
    }

    if (c=='/') {
      command_active=true; command_overflow=false; command_len=0;
      continue;
    }

    if (set_prefix_len) {
      static const char expected[]="set ";
      char lower=c;
      if (lower>='A' && lower<='Z') lower=(char)(lower-'A'+'a');
      if (lower==expected[set_prefix_len]) {
        set_prefix[set_prefix_len++]=c;
        if (set_prefix_len==4) {
          command_active=true; command_overflow=false; command_len=4;
          memcpy(command_line,set_prefix,4);
          set_prefix_len=0;
        }
        continue;
      }
      for (uint8_t i=0;i<set_prefix_len;++i) applySerialMove(set_prefix[i]);
      set_prefix_len=0;
    }

    if (c=='s' || c=='S') {
      set_prefix[0]=c; set_prefix_len=1; set_prefix_since=millis();
      continue;
    }
    applySerialMove(c);
  }

  // A lone S remains a responsive backward movement key when no command follows.
  if (set_prefix_len && (uint32_t)(millis()-set_prefix_since)>=80U) {
    for (uint8_t i=0;i<set_prefix_len;++i) applySerialMove(set_prefix[i]);
    set_prefix_len=0;
  }
  if (stop_requested) return;

  if (!player.auto_demo && ws_ctrl.client_count == 0 && (now - player.last_input_ms > 12000)) {
    player.auto_demo = true;
  }

  if (player.auto_demo) {
    move_fwd = 0.65f;
    player.yaw += 0.35f * dt;
    player.pitch = -0.08f + sinf(now * 0.0012f) * 0.14f;
  }

  engineStepPhysics(dt,now,move_fwd,move_strafe,sprint_req,jump_req,mine_req,place_req);
}
static void renderServerStatsDisplay(float fps) {
  static uint32_t last_lcd_ms = 0;
  uint32_t now = millis();
  if (now - last_lcd_ms < 250) return;
  last_lcd_ms = now;

  int used_slots = active_pool_slots - poolFreeCount();
  uint32_t free_kb = ESP.getFreeHeap() / 1024;
  int wx = (int)floorf(player.x) + stream_offset_x;
  int wy = (int)floorf(player.y);
  int wz = (int)floorf(player.z) + stream_offset_z;
  const uint16_t bg = rgb565(8, 12, 21);
  lcd.fillScreen(bg);
  lcd.fillRect(0, 0, SCREEN_W, 15, rgb565(20, 45, 70));
  deviceUiDrawTextf(6, 4, TFT_CYAN, rgb565(20, 45, 70), "SRV MODE  %.1fFPS", fps);
  deviceUiDrawTextf(6, 22, TFT_GREENYELLOW, bg, "Free RAM: %u KB", free_kb);
  deviceUiDrawTextf(6, 34, TFT_WHITE, bg, "Pool: %2d/%2d slabs", used_slots, active_pool_slots);
  deviceUiDrawTextf(6, 46, TFT_WHITE, bg, "Pos: X%d Y%d Z%d", wx, wy, wz);
  deviceUiDrawTextf(6, 70, TFT_YELLOW, bg, "Slot:%u W:%dx%dx%d", cfg.world_slot + 1, active_world_w, active_world_h, active_world_d);
  deviceUiDrawTextf(6, 84, TFT_CYAN, bg, "WS Clients: %u", ws_ctrl.client_count);
  deviceUiDrawTextf(6, 96, TFT_ORANGE, bg, "AP : %s", ws_ctrl.ap_ip_str);
  deviceUiDrawTextf(6, 108, TFT_GREENYELLOW, bg, "STA: %s", ws_ctrl.sta_ip_str);
}

static void renderLcdWorld(float fps) {
  engineRenderViewport();
  int used_slots = active_pool_slots - poolFreeCount();
  lcd.fillRect(0, VIEW_H, SCREEN_W, HUD_H, TFT_BLACK);
  lcd.drawFastHLine(0, VIEW_H, SCREEN_W, TFT_DARKGREY);
  deviceUiDrawTextf(2, VIEW_H + 1, TFT_GREENYELLOW, TFT_BLACK,
                    "%.1fFPS %2d/%dSL %2dKB", fps, used_slots, active_pool_slots, ESP.getFreeHeap() / 1024);
  if (saveFlashFull()) {
    deviceUiDrawTextf(2, VIEW_H + 9, TFT_RED, TFT_BLACK, "FLASH FULL - quit to save");
  } else if (ws_ctrl.client_count > 0) {
    deviceUiDrawTextf(2, VIEW_H + 9, TFT_CYAN, TFT_BLACK, "WS:%u X%d Y%d Z%d",
                      ws_ctrl.client_count, (int)floorf(player.x) + stream_offset_x,
                      (int)floorf(player.y), (int)floorf(player.z) + stream_offset_z);
  } else {
    deviceUiDrawTextf(2, VIEW_H + 9, TFT_ORANGE, TFT_BLACK, "AP %s", ws_ctrl.ap_ip_str);
  }
}

// OLED gameplay (V63bs: compiled in every build, used when the game is shown on the OLED).
// OLED-only gameplay: strips are dithered into the 1-bit canvas as they are produced (oledGameplayPixels),
// rows 0..15 carry the HUD (refreshed at 4 Hz), rows 16..63 the 48-row centre crop of the 128x112 view.
static void oledGameplayPixelsImpl(int x, int y, int w, int h, const uint16_t* px) {
  if (!px) return;
  const int top = deviceOledScreens::gameCropTop(VIEW_H);
  for (int yy = 0; yy < h; ++yy) {
    const int sy = y + yy - top;
    if (sy < 0 || sy >= deviceOledScreens::GAME_ROWS) continue;
    const int dy = deviceOledScreens::BODY_Y + sy;
    if (oled_dither == DITHER_FS && w == OLED_MENU_W && x == 0) {
      if (!fs_err) fs_err = (int16_t*)calloc(260, sizeof(int16_t));
      if (fs_err) {
        deviceOledScreens::fsDiffuseRow(oled_menu_canvas, px + yy * w, dy, &fs_last_y, fs_err, oled_brightness, oled_invert);
        continue;
      }
    }
    for (int xx = 0; xx < w; ++xx)
      oled_menu_canvas.setPixel(x + xx, dy, deviceOledScreens::ditherPixelMode(px[yy * w + xx], x + xx, dy, oled_dither == DITHER_FS ? (uint8_t)DITHER_THRESHOLD : oled_dither, oled_brightness, oled_invert));
  }
}

static void oledGameplayPixels(int x, int y, int w, int h, const uint16_t* px) {
  RPROF_T0(rp_d);
  oledGameplayPixelsImpl(x, y, w, h, px);
  RPROF_ADD(rp_d, dither_cyc);
}

// Per-second OLED gameplay timing (printed next to [FPS]): render = engine trace + dither into the 1-bit canvas
// (includes platformYield() calls inside the renderer), hud = HUD/crosshair draw, flush = I2C transfer of the canvas.
struct OledGameTiming { uint32_t render_us, hud_us, flush_us, max_render_us, max_flush_us, frames, other_us, period_frames; };
static OledGameTiming oled_game_timing = {};
static void oledGameTimingReport() {
  OledGameTiming& t = oled_game_timing;
  if (!t.frames) return;
  {
    // Render split (V-Sweep only): trace = render - dither - shade - sky - yield. Cycles -> ms at the CPU clock.
    const float mhz = (float)ESP.getCpuFreqMHz();
    const float per = 1000.0f * mhz * t.frames;
    const RenderProf& r = render_prof;
    const float dith = r.dither_cyc / per, shade = r.shade_cyc / per, sky = r.sky_cyc / per, yld = r.yield_cyc / per;
    const float render = t.render_us / 1000.0f / t.frames;
    float trace = render - dith - shade - sky - yld; if (trace < 0) trace = 0;
    platformSerialPrintf("[RENDER-SPLIT] trace %.1f | shade %.1f | dither %.1f | sky %.1f | yield %.1f ms/frame | other(loop outside render) %.1f ms/frame\n",
                         trace, shade, dith, sky, yld, t.period_frames ? t.other_us / 1000.0f / t.period_frames : 0.0f);
    render_prof = RenderProf{};
  }
  platformSerialPrintf("[OLED-TIME] render %.1f ms avg (max %.1f) | hud %.1f ms | flush %.1f ms avg (max %.1f) | %u frames\n",
                       t.render_us / 1000.0f / t.frames, t.max_render_us / 1000.0f, t.hud_us / 1000.0f / t.frames,
                       t.flush_us / 1000.0f / t.frames, t.max_flush_us / 1000.0f, (unsigned)t.frames);
  t = OledGameTiming{};
  const LogTiming& l = log_timing;
  platformSerialPrintf("[LOG-TIME] %lu lines | serial %lu ms (max %lu us) | file %lu ms (max %lu ms) | %lu flushes | cpu %u MHz flash %lu MHz\n",
                       (unsigned long)l.lines, (unsigned long)(l.serial_us / 1000UL), (unsigned long)l.max_serial_us,
                       (unsigned long)(l.file_us / 1000UL), (unsigned long)(l.max_file_us / 1000UL), (unsigned long)l.flushes,
                       (unsigned)ESP.getCpuFreqMHz(), (unsigned long)(ESP.getFlashChipSpeed() / 1000000UL));
  log_timing = LogTiming{};
}

static void renderOledWorld(float fps) {
  if (!ensureOledMenuCanvas()) return;
  // Loop time outside this function (input, physics, streaming, WiFi): gap between frame starts minus the
  // previous frame's time inside this function. Gaps over 1 s (menus, pauses) are ignored.
  static uint32_t prev_start_us = 0, prev_total_us = 0;
  const uint32_t frame_start_us = platformMicros();
  if (prev_start_us) {
    const uint32_t gap = frame_start_us - prev_start_us;
    if (gap < 1000000UL && gap > prev_total_us) { oled_game_timing.other_us += gap - prev_total_us; ++oled_game_timing.period_frames; }
  }
  prev_start_us = frame_start_us;
  if (oled_game_clear_pending) { oled_menu_canvas.clear(); oled_game_clear_pending = false; }
  if (cfg.play_mode == 1) {
    oled_menu_canvas.clear();
    deviceOledScreens::titleBand(oled_menu_canvas, "SRV MODE", nullptr, 10);
    char t[28];
    platformSnprintf(t, sizeof(t), "%.1f fps  %u clients", fps, (unsigned)ws_ctrl.client_count);
    oled_menu_canvas.drawTextClippedSmall(2, 19, t, true, 124);
    platformSnprintf(t, sizeof(t), "AP %s", ws_ctrl.ap_ip_str);
    oled_menu_canvas.drawTextClippedSmall(2, 30, t, true, 124);
    platformSnprintf(t, sizeof(t), "STA %s", ws_ctrl.sta_ip_str);
    oled_menu_canvas.drawTextClippedSmall(2, 41, t, true, 124);
    platformSnprintf(t, sizeof(t), "heap %uK", (unsigned)(ESP.getFreeHeap() / 1024));
    oled_menu_canvas.drawTextClippedSmall(2, 52, t, true, 124);
  } else {
    // Only the 48-row centre crop is shown; do not trace the other 64 rows (renderer.h, row window).
    render_row_lo = deviceOledScreens::gameCropTop(VIEW_H);
    render_row_hi = render_row_lo + deviceOledScreens::GAME_ROWS;
    const uint32_t t_render0 = platformMicros();
    engineRenderViewport();
    const uint32_t render_us = platformMicros() - t_render0;
    oled_game_timing.render_us += render_us;
    if (render_us > oled_game_timing.max_render_us) oled_game_timing.max_render_us = render_us;
    render_row_lo = 0;
    render_row_hi = VIEW_H;
    const uint32_t t_hud0 = platformMicros();
    static uint32_t hud_ms = 0;
    const uint32_t now = millis();
    if (now - hud_ms >= 250U) {
      hud_ms = now;
      char net[28];
      if ((now / 4000U) & 1U) platformSnprintf(net, sizeof(net), "AP %s", ws_ctrl.ap_ip_str);
      else {
        const bool sta_up = ws_ctrl.sta_ip_str[0] && strcmp(ws_ctrl.sta_ip_str, "0.0.0.0") != 0;
        platformSnprintf(net, sizeof(net), "STA %s", sta_up ? ws_ctrl.sta_ip_str : "OFFLINE");
      }
      deviceOledScreens::HudView hv{(int)(fps + 0.5f), net, active_pool_slots - poolFreeCount(), active_pool_slots,
                                    (int)player.selected_block, getBlockName(player.selected_block), (int)(ESP.getFreeHeap() / 1024U), ESP.getFreeHeap() < EMERGENCY_FREE_HEAP_BYTES + 2048U,
                                    saveFlashFull() ? "FLASH FULL" : nullptr};
      deviceOledScreens::gameHud(oled_menu_canvas, hv);
    }
    if (cfg.show_crosshair) deviceOledScreens::gameCrosshair(oled_menu_canvas);
    oled_game_timing.hud_us += platformMicros() - t_hud0;
  }
  const uint32_t t_flush0 = platformMicros();
  oledMenuPresent();
  if (cfg.play_mode != 1) {
    const uint32_t fl = platformMicros() - t_flush0;
    oled_game_timing.flush_us += fl;
    if (fl > oled_game_timing.max_flush_us) oled_game_timing.max_flush_us = fl;
    ++oled_game_timing.frames;
  }
  prev_total_us = platformMicros() - frame_start_us;
}


static void renderFrame(float fps) {
  sweep_stats = {};
  if (displayOledOnly()) { renderOledWorld(fps); return; }
  if (cfg.play_mode == 1) renderServerStatsDisplay(fps);
  else renderLcdWorld(fps);
}

