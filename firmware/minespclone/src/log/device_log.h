#pragma once
// V63cs: session-log recorder, moved out of device_ui.h. Included by device_ui.h after the menu state it uses
// (menu_console, menu_log_files, menu_log_view_path); not meant to be included on its own.
// Contents: Log to Flash state and limits, the PX1 log writer, session start/rotate/close, trimming, options,
// LogReader (reads .txt and .px1 sessions) and platformLogImpl (Serial + file + WebSocket + on-screen console).
static bool menu_log_record_enabled = false;
static bool menu_log_ws_enabled = true; // live log lines to WebSocket clients (default on)
static File menu_log_record_file;
// V63bk: session logs are PX1-compressed (session_NNNNNN.px1, see px1.h; format version 3 since V63do, version 2 since V63cr). The encoder (~2.7 KB) is allocated only
// while recording; if that allocation fails the session falls back to plain session_NNNNNN.txt.
#ifndef MINESPCLONE_LOG_PX1
#define MINESPCLONE_LOG_PX1 1
#endif
// V63dg: PX1 window for new sessions (Log Storage > PX1 window). Bigger: smaller logs, more heap while recording.
// V63di: index LOG_PX1_WINDOW_COUNT means Auto (the default), see logPx1Choose.
static const uint16_t LOG_PX1_WINDOWS[] = {256, 512, 1024, 2048};
static const uint8_t LOG_PX1_WINDOW_COUNT = sizeof(LOG_PX1_WINDOWS) / sizeof(LOG_PX1_WINDOWS[0]);
static const uint8_t LOG_PX1_WINDOW_AUTO = LOG_PX1_WINDOW_COUNT;
static const uint8_t LOG_PX1_WINDOW_DEFAULT = LOG_PX1_WINDOW_AUTO;
// V63ge: Off = no compression: sessions are plain .txt and the compressor takes no heap.
static const uint8_t LOG_PX1_WINDOW_OFF = LOG_PX1_WINDOW_COUNT + 1U;
static uint8_t log_px1_window_index = LOG_PX1_WINDOW_DEFAULT;
// V63dh: match-finder table for new sessions (Log Storage > PX1 table). Same format, only the log size changes.
// V63di: index LOG_PX1_TABLE_COUNT means Auto (the default). V63dj: index 0 is Scan (no table, every distance tried):
// the smallest logs and no table heap, at more CPU per block. V63dq: Scan uses the word scan (ways 1: same output,
// 23-47% less encode time on the ESP8266 in the owner's benchmark), and Auto may pick it.
struct LogPx1Table { uint16_t bytes; uint16_t sets; uint8_t ways; };
static const LogPx1Table LOG_PX1_TABLES[] = {{0, 0, 1}, {256, 64, 2}, {512, 128, 2}, {1024, 128, 4}};
static const uint8_t LOG_PX1_TABLE_SCAN = 0;
// Table name into the caller's buffer ("scan", "256 B", ...); V63dn: built from flash formats, no RAM literals.
static inline const char* logPx1TableName(uint8_t ti, char* out, size_t n) {
  if (ti == LOG_PX1_TABLE_SCAN) platformSnprintf(out, n, "scan");
  else if (ti < sizeof(LOG_PX1_TABLES) / sizeof(LOG_PX1_TABLES[0])) platformSnprintf(out, n, "%u B", (unsigned)LOG_PX1_TABLES[ti].bytes);
  else platformSnprintf(out, n, "?");
  return out;
}
static const uint8_t LOG_PX1_TABLE_COUNT = sizeof(LOG_PX1_TABLES) / sizeof(LOG_PX1_TABLES[0]);
static const uint8_t LOG_PX1_TABLE_AUTO = LOG_PX1_TABLE_COUNT;
static const uint8_t LOG_PX1_TABLE_DEFAULT = LOG_PX1_TABLE_AUTO;
static uint8_t log_px1_table_index = LOG_PX1_TABLE_DEFAULT;
// Log size in hundredths of a percent of the text, [window][table]: host bench, 21 captures, 2,873,283 B
// (V63do, format version 3).
static const uint16_t LOG_PX1_PERCENT[LOG_PX1_WINDOW_COUNT][LOG_PX1_TABLE_COUNT] = {
  {2970, 3090, 3026, 2979}, {1729, 1966, 1824, 1758}, {1389, 1792, 1528, 1443}, {1218, 1780, 1420, 1308}};
// Auto gives the writer at most 1/MINESPCLONE_LOG_PX1_AUTO_DIV of the free heap when a session starts.
#ifndef MINESPCLONE_LOG_PX1_AUTO_DIV
#define MINESPCLONE_LOG_PX1_AUTO_DIV 12
#endif
// The writer is one allocation: this struct, then the encoder's storage (table, then window + CHUNK bytes).
struct LogPx1Writer {
  px1::EncoderCore enc; uint8_t blk[px1::MAX_BLOCK_BYTES]; uint8_t hdr[6]; uint16_t window; uint8_t table;
  uint32_t encUs, encMaxUs, blocks;   // V63dj: encode time, for the session-closed line
};
// Settings, Auto included (0..COUNT).
static inline uint8_t logPx1WindowSetting() { return log_px1_window_index <= LOG_PX1_WINDOW_OFF ? log_px1_window_index : LOG_PX1_WINDOW_DEFAULT; }
static inline bool logPx1Off() { return logPx1WindowSetting() == LOG_PX1_WINDOW_OFF; }   // V63ge
static inline uint8_t logPx1TableSetting() { return log_px1_table_index <= LOG_PX1_TABLE_AUTO ? log_px1_table_index : LOG_PX1_TABLE_DEFAULT; }
static inline uint32_t logPx1WriterBytesFor(uint8_t wi, uint8_t ti) {
  const LogPx1Table& t = LOG_PX1_TABLES[ti < LOG_PX1_TABLE_COUNT ? ti : LOG_PX1_TABLE_COUNT - 1U];
  return (uint32_t)sizeof(LogPx1Writer) +
         px1::EncoderCore::storageBytes(LOG_PX1_WINDOWS[wi < LOG_PX1_WINDOW_COUNT ? wi : LOG_PX1_WINDOW_COUNT - 1U], t.sets, t.ways);
}
static inline uint32_t logPx1WriterBytesOf(const LogPx1Writer& w) {
  return (uint32_t)sizeof(LogPx1Writer) + px1::EncoderCore::storageBytes(w.window, LOG_PX1_TABLES[w.table].sets, LOG_PX1_TABLES[w.table].ways);
}
static inline uint32_t logPx1AutoBudget(uint32_t freeHeap) { return freeHeap / MINESPCLONE_LOG_PX1_AUTO_DIV; }
// Window and table a session started now would use. Auto parts: the smallest log among the combinations that fit the
// budget (with the other setting fixed if it is not Auto); if none fits, the smallest writer. Returns false when both
// are Auto and nothing fits: the session is then plain .txt, so a low heap is left alone.
static bool logPx1Choose(uint8_t& wi, uint8_t& ti, uint32_t freeHeap) {
  const uint8_t ws = logPx1WindowSetting(), ts = logPx1TableSetting();
  if (ws == LOG_PX1_WINDOW_OFF) { wi = 0; ti = LOG_PX1_TABLE_SCAN; return false; }   // V63ge: plain text by choice
  const uint32_t budget = logPx1AutoBudget(freeHeap);
  int bw = -1, bt = -1; int sw = -1, st = -1;
  for (uint8_t w = 0; w < LOG_PX1_WINDOW_COUNT; ++w) {
    if (ws != LOG_PX1_WINDOW_AUTO && w != ws) continue;
    for (uint8_t t = 0; t < LOG_PX1_TABLE_COUNT; ++t) {
      if (ts != LOG_PX1_TABLE_AUTO && t != ts) continue;
      const uint32_t bytes = logPx1WriterBytesFor(w, t);
      if (sw < 0 || bytes < logPx1WriterBytesFor((uint8_t)sw, (uint8_t)st)) { sw = w; st = t; }
      if (bytes <= budget && (bw < 0 || LOG_PX1_PERCENT[w][t] < LOG_PX1_PERCENT[bw][bt])) { bw = w; bt = t; }
    }
  }
  const bool fits = bw >= 0;
  if (!fits) { bw = sw; bt = st; }
  wi = (uint8_t)bw; ti = (uint8_t)bt;
  return fits || ws != LOG_PX1_WINDOW_AUTO || ts != LOG_PX1_TABLE_AUTO;
}
// Hint for the menu: what the current settings use, e.g. "2,280 B now, 17,400 B free" (with commas, fixed unit B).
static void logPx1FormatBytes(char* out, size_t n, uint32_t v) {
  if (v >= 1000000UL) platformSnprintf(out, n, "%lu,%03lu,%03lu", (unsigned long)(v / 1000000UL), (unsigned long)(v / 1000UL % 1000UL), (unsigned long)(v % 1000UL));
  else if (v >= 1000UL) platformSnprintf(out, n, "%lu,%03lu", (unsigned long)(v / 1000UL), (unsigned long)(v % 1000UL));
  else platformSnprintf(out, n, "%lu", (unsigned long)v);
}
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
  const uint32_t t0 = platformMicros();
  const uint32_t n = log_px1->enc.encodeBlock(log_px1->blk);
  if (n) {
    const uint32_t us = platformMicros() - t0;
    log_px1->encUs += us; ++log_px1->blocks; if (us > log_px1->encMaxUs) log_px1->encMaxUs = us;
    menuLogWriteFile(log_px1->blk, n);
  }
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
    const px1::EncoderCore& e = log_px1->enc;
    char tn[8];
    if (e.rawIn) platformSerialPrintf("[LOG] session closed: %lu B of text stored as %lu B PX1 (%lu%%); window %u B, table %s; "
                                      "encode %lu us/block avg, %lu us max (%lu blocks)\n",
                                      (unsigned long)e.rawIn, (unsigned long)(e.packedOut + sizeof(px1::FILE_MAGIC)),
                                      (unsigned long)((e.packedOut + sizeof(px1::FILE_MAGIC)) * 100ULL / e.rawIn),
                                      (unsigned)log_px1->window, logPx1TableName(log_px1->table, tn, sizeof tn),
                                      (unsigned long)(log_px1->blocks ? log_px1->encUs / log_px1->blocks : 0UL),
                                      (unsigned long)log_px1->encMaxUs, (unsigned long)log_px1->blocks);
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
  if (!log_px1_suppressed) {
    uint8_t wi = 0, ti = 0;
    if (logPx1Choose(wi, ti, platformFreeHeap())) log_px1 = (LogPx1Writer*)malloc(logPx1WriterBytesFor(wi, ti));
    else if (logPx1Off()) platformSerialPrintf("[LOG] PX1 window Off: this session is plain text\n");
    else platformSerialPrintf("[LOG] PX1 auto: %lu B free heap is too little, this session is plain text\n", (unsigned long)platformFreeHeap());
    if (log_px1) {
      log_px1->window = LOG_PX1_WINDOWS[wi]; log_px1->table = ti;
      log_px1->enc.attach((uint8_t*)(log_px1 + 1), log_px1->window, LOG_PX1_TABLES[ti].sets, LOG_PX1_TABLES[ti].ways);
      log_px1->enc.reset();
      log_px1->encUs = log_px1->encMaxUs = log_px1->blocks = 0;
      px1::fileHeader(log_px1->hdr, log_px1->window);
    }
  }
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
  if (log_px1) {
    menuLogWriteFile(log_px1->hdr, sizeof(log_px1->hdr));
    char tn[8], line[120]; size_t at = 0;
    platformAppendf(line, sizeof line, at, "[LOG] PX1 window %u B", (unsigned)log_px1->window);
    if (logPx1WindowSetting() == LOG_PX1_WINDOW_AUTO) platformAppendf(line, sizeof line, at, " (auto)");
    platformAppendf(line, sizeof line, at, ", table %s", logPx1TableName(log_px1->table, tn, sizeof tn));
    if (logPx1TableSetting() == LOG_PX1_TABLE_AUTO) platformAppendf(line, sizeof line, at, " (auto)");
    platformSerialPrintf("%s: writer %lu B, free heap %lu B\n", line, (unsigned long)logPx1WriterBytesOf(*log_px1),
                         (unsigned long)platformFreeHeap());
  }
  // V63dn: kept in flash, copied to the stack for the write.
  static const char header_P[] PROGMEM = "\n--- Minespclone " MINESPCLONE_VERSION " session log (built " __DATE__ " " __TIME__ ") ---\n";
  char header[sizeof header_P]; platformFlashCopy(header, sizeof header, header_P);
  menuLogRecordWrite((const uint8_t*)header, sizeof(header) - 1U);
  menuLogRecordFlush();
  menuLogTrimTo(logLimitBytes(log_limit_index), nullptr);   // also refreshes menu_log_other_bytes
  return true;
}

// V63cp: world.h calls this when a spawn preload runs out of Auto-pool slots. The open .px1 session is closed (its
// text so far is kept) and logging continues in a new .txt session, which frees the encoder's heap for the pool.
static bool menuLogReleasePx1ForWorld() {
  if (!log_px1) return false;
  const unsigned writerBytes = (unsigned)logPx1WriterBytesOf(*log_px1);
  log_px1_suppressed = true;
  const bool reopened = menuLogStartSession();
  platformLog("[LOG] PX1 log writer released (%u B) for the world pool; logging continues %s%s\n",
              writerBytes, reopened ? "in " : "nowhere (new session failed)",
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
  const uint8_t v[8] = {8U, (uint8_t)(log_enabled ? 1U : 0U), log_flush_index, log_category_mask,
                        (uint8_t)(kb & 0xFF), (uint8_t)(kb >> 8), logPx1WindowSetting(), logPx1TableSetting()};
  const bool ok = f.write(v, sizeof v) == sizeof v;
  f.flush();
  f.close();
  return ok;
}
static void menuLogLoadOptions() {
  if (!fs_ready || !LittleFS.exists(MENU_LOG_OPTS_PATH)) return;
  File f = LittleFS.open(MENU_LOG_OPTS_PATH, "r");
  if (!f) return;
  uint8_t v[8] = {};
  const int n = f.read(v, sizeof v);
  // v3 (V63bi): version, enabled, flush index, category mask, limit in KB (16-bit LE). V63cq: older versions ignored.
  // v4 (V63dg): + PX1 window index. v5 (V63dh): + PX1 table index. v6 (V63di): either may be Auto (= its count).
  // Older files keep the defaults (Auto) for what they lack.
  // v7 (V63dj): Scan added as table 0, so v5/v6 table indices shift by one (v5 had no Auto).
  // v8 (V63ge): the window may be Off (= its count + 1).
  if ((n == 6 && v[0] == 3U) || (n == 7 && v[0] == 4U) || (n == 8 && v[0] >= 5U && v[0] <= 8U)) {
    const uint8_t autoOk = v[0] >= 6U ? 1U : 0U, offOk = v[0] >= 8U ? 1U : 0U;
    log_px1_window_index = (n >= 7 && v[6] < LOG_PX1_WINDOW_COUNT + autoOk + offOk) ? v[6] : LOG_PX1_WINDOW_DEFAULT;
    const uint8_t t = (n == 8 && v[0] < 7U) ? (uint8_t)(v[7] + 1U) : v[7];
    log_px1_table_index = (n == 8 && t <= LOG_PX1_TABLE_COUNT && (autoOk || t < LOG_PX1_TABLE_COUNT)) ? t : LOG_PX1_TABLE_DEFAULT;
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
// V63ct: a path starting with ':' names a text built into the firmware (the About screen) instead of a file; the
// UI sets this hook to map such a path to a flash string. LogReader then reads that string, so every viewer works.
static const char* (*log_virtual_text)(const char* path) = nullptr;
// V63do: shown for a .px1 of an older format version (v1 before V63cr, v2 before V63do). Flash text.
static const char LOG_OLD_PX1_NOTE[] PROGMEM = "Old PX1 log (format before V63do): not readable. Delete it in /files.\n";
struct LogReader {
  File f;
  px1::Decoder* d = nullptr;
  int la = -2;                     // one byte of lookahead for peek(); -2 = empty
  uint8_t ib[32]; uint8_t in = 0, ipos = 0;
  const char* note = nullptr; uint16_t notePos = 0;  // V63cr: shown instead of an unreadable (version 1) .px1
  bool noteFlash = false, isVirtual = false;           // V63ct: note is a flash string; reading a built-in text
  static int rd(void* c) {
    LogReader& r = *(LogReader*)c;
    if (r.ipos >= r.in) { const int n = r.f.read(r.ib, sizeof r.ib); if (n <= 0) return -1; r.in = (uint8_t)n; r.ipos = 0; }
    return r.ib[r.ipos++];
  }
  bool open(const char* path) {
    if (path && path[0] == ':') {                      // V63ct: built-in text (no file, no heap)
      const char* t = log_virtual_text ? log_virtual_text(path) : nullptr;
      if (!t) return false;
      isVirtual = true; la = -2; note = t; noteFlash = true; notePos = 0;
      return true;
    }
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
    if (isVirtual) { la = -2; notePos = 0; return; }
    la = -2; f.seek(0, SeekSet); in = ipos = 0; note = nullptr; notePos = 0; noteFlash = false;
    if (d) { d->begin(rd, this); if (d->badVersion) { note = LOG_OLD_PX1_NOTE; noteFlash = true; } }
  }
  int fetch() {
    if (note) {
      const char c = noteFlash ? menuDatabaseReadChar(note, notePos) : note[notePos];
      if (!c) return -1;
      ++notePos; return (int)(uint8_t)c;
    }
    return d ? d->get() : f.read();
  }
  int read() { if (la != -2) { const int c = la; la = -2; return c; } return fetch(); }
  int peek() { if (la == -2) la = fetch(); return la; }
  bool available() { return peek() >= 0; }
  void seek(uint32_t, SeekMode) { restart(); }   // the viewers only rewind to 0
  void close() { if (d) { free(d); d = nullptr; } if (f) f.close(); isVirtual = false; note = nullptr; }
  explicit operator bool() const { return isVirtual || (bool)f; }
  ~LogReader() { close(); }
};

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

  // V63fh (SRAM hunt): keywords and colour codes in flash (were 165 B of DRAM).
  static const char RED_WORDS[] PROGMEM = "error\0fail\0blocked\0cannot\0unavailable\0refusing\0";
  static const char YELLOW_WORDS[] PROGMEM = "warn\0retry\0fallback\0cancel\0not implemented\0did not complete\0";
  auto hasAnyP = [](const char* text, const char* list) {
    char w[20];
    for (const char* p = list; pgm_read_byte(p); ) {
      size_t n = 0;
      while (n + 1 < sizeof w && (w[n] = (char)pgm_read_byte(p + n)) != 0) ++n;
      w[n] = 0;
      if (menuContainsIgnoreCase(text, w)) return true;
      while (pgm_read_byte(p)) ++p;
      ++p;
    }
    return false;
  };
  char color[8];
  strcpy_P(color, hasAnyP(message, RED_WORDS) ? PSTR("\x1b[31m") : hasAnyP(message, YELLOW_WORDS) ? PSTR("\x1b[33m") : PSTR("\x1b[37m"));
  menu_console.print(color);
  menu_console.print(message);
  strcpy_P(color, PSTR("\x1b[0m"));
  menu_console.print(color);
  menu_console_dirty = true;
  if (menu_show_log) menu_dirty = true;   // V63ce: the live log is the only screen showing the console; the OLED no
                                         // longer redraws its whole menu for every line (a Debug Trace feedback loop)
}

