// V63be log limit, rotation and flash reserve, on the real device_ui.h against the LittleFS mock.
//   g++ -std=gnu++17 -w -O0 -Itests/ui/mock -I. tests/ui/log_limit_test.cpp -o /tmp/log_limit && /tmp/log_limit
#define ESP8266 1
#define MINESPCLONE_VERSION "VTEST"
#define ARDUINO_ARCH_ESP8266 1
#include "mock/Arduino.h"
#include "../../firmware/minespclone/device_platform.h"
#include "../../firmware/minespclone/engine.h"
#include "../../firmware/minespclone/device_session.h"
#include "../../firmware/minespclone/device_ui.h"
#include "../../firmware/minespclone/device_app.h"
#include "../../firmware/minespclone/device_scheduler_diagnostics.h"
#include <fstream>
#include <string>
static int fails = 0;
#define CHECK(c) do { if (!(c)) { ++fails; fprintf(stderr, "[LOG-LIMIT] CHECK FAILED line %d: %s\n", __LINE__, #c); } } while (0)
static std::string root = "/tmp/mock_fs_loglimit";
static void writeFile(const char* name, size_t bytes) { std::ofstream f(root + "/logs/" + name, std::ios::binary); f << std::string(bytes, 'x'); }
static bool has(const char* name) { struct stat st; return stat((root + "/logs/" + name).c_str(), &st) == 0; }
static unsigned countSessions() { LogUsage u; menuLogScanUsage(u); return u.count; }

int main() {
  g_fs_root = root;
  system(("rm -rf " + root + " && mkdir -p " + root + "/logs").c_str());
  LittleFS.begin(); fs_ready = true;
  // Five old sessions of 20 KB = 100 KB.
  writeFile("session_000001.txt", 20480); writeFile("session_000002.txt", 20480); writeFile("session_000003.txt", 20480);
  writeFile("session_000004.txt", 20480); writeFile("session_000005.txt", 20480);
  { LogUsage u; menuLogScanUsage(u); CHECK(u.total == 102400 && u.count == 5 && strcmp(u.oldest, "/logs/session_000001.txt") == 0); }

  // 1. Lowering the limit below the stored total goes to the confirmation page, nothing deleted yet.
  log_limit_index = 3;                                // 256 KB
  app_state = STATE_MENU_LOG_STORAGE; menu_cursor = 0;
  log_limit_index = 2;                                // 128 KB, so the next step down (adj-) is 64 KB
  handleMenuAction(0, -1, false);
  CHECK(app_state == STATE_MENU_LOG_TRIM_CONFIRM);
  CHECK(log_limit_pending == 1 && log_limit_index == 2);
  CHECK(countSessions() == 5);
  // 2. Keep Old Logs: limit unchanged, files kept.
  menu_cursor = 0; handleMenuAction(0, 0, true);
  CHECK(app_state == STATE_MENU_LOG_STORAGE && log_limit_index == 2 && log_limit_pending == 0xFF && countSessions() == 5);
  // 3. Again, then Delete Oldest: 64 KB keeps the three newest (60 KB).
  handleMenuAction(0, -1, false);
  CHECK(app_state == STATE_MENU_LOG_TRIM_CONFIRM);
  menu_cursor = 1; handleMenuAction(0, 0, true);
  CHECK(app_state == STATE_MENU_LOG_STORAGE && log_limit_index == 1);
  CHECK(!has("session_000001.txt") && !has("session_000002.txt") && has("session_000003.txt") && has("session_000005.txt"));
  CHECK(menu_log_usage_bytes == 61440);
  // 4. Raising the limit applies at once (no confirmation).
  menu_cursor = 0; handleMenuAction(0, +1, false);
  CHECK(app_state == STATE_MENU_LOG_STORAGE && log_limit_index == 2);
  // 5. Recording: limit 32 KB. Starting a session trims old files to fit; the session rolls over at 16 KB.
  log_limit_index = 0;
  CHECK(menuLogSetRecording(true));
  CHECK(countSessions() <= 2);                        // 20 KB old + new header fits 32 KB; older ones removed
  const std::string first = menu_log_record_path;
  // V63bk: sessions are PX1-compressed and the limit counts compressed bytes, so feed text that does not compress.
  std::string line(200, 'a'); line += "\n";
  uint32_t seed = 12345;
  auto noisy = [&]() { std::string t; for (int k = 0; k < 200; ++k) { seed = seed * 1103515245u + 12345u; t += (char)(33 + (seed >> 16) % 90); } return t + "\n"; };
  CHECK(log_px1 != nullptr && strstr(menu_log_record_path, ".px1") != nullptr);
  for (int i = 0; i < 100; ++i) menuLogAppend(noisy().c_str());   // ~20 KB that stays ~20 KB
  CHECK(first != menu_log_record_path);               // rolled over to a new session file
  { LogUsage u; menuLogScanUsage(u); CHECK(u.total <= 32768 + 512); }
  // 6. Flash reserve: under 128 KB free, nothing more is written to the session file.
  g_mock_fs_used = 2072576 - 100 * 1024; flashguard::probe();
  menuLogAppend(line.c_str());                        // pauses; pending text is flushed once
  CHECK(menu_log_reserve_paused);
  const uint32_t beforeBytes = menu_log_session_bytes;
  for (int i = 0; i < 20; ++i) menuLogAppend(noisy().c_str());
  CHECK(menu_log_reserve_paused && menu_log_session_bytes == beforeBytes);
  g_mock_fs_used = 0; flashguard::probe();
  menu_log_reserve_probe_ms = millis() - 60000;
  menuLogAppend(line.c_str());
  menuLogRecordFlush();                               // the resumed line may still sit in the PX1 chunk
  CHECK(!menu_log_reserve_paused && menu_log_session_bytes > beforeBytes);
  // 7. Options file v2 round trip keeps the limit; a v1 file still loads.
  log_limit_index = 4; CHECK(menuLogSaveOptions()); log_limit_index = 0; menuLogLoadOptions(); CHECK(log_limit_index == 4);
  { std::ofstream f(root + "/logs/opts.cfg", std::ios::binary); const char v1[4] = {1, 1, 5, (char)0x7F}; f.write(v1, 4); }
  log_limit_index = 2; menuLogLoadOptions(); CHECK(log_limit_index == 2 && log_flush_index == 5);
  // 8. (V63bi) Steps depend on the partition: 2 MB mock (2024 KB - 128 KB reserve) offers up to 1536 KB.
  flashguard::probe();
  CHECK(logLimitMaxIndex() == 7 && LOG_LIMIT_KB[7] == 1536);
  app_state = STATE_MENU_LOG_STORAGE; menu_cursor = 0; log_limit_index = 7;
  handleMenuAction(0, +1, false);                     // wraps past the largest step that fits
  CHECK(app_state == STATE_MENU_LOG_STORAGE && log_limit_index == 0);
  log_limit_index = 6; handleMenuAction(0, +1, false); CHECK(log_limit_index == 7);
  log_limit_index = 12; CHECK(logLimitBytes(log_limit_index) == 1536UL * 1024UL);   // stored larger: clamped
  flashguard::state.known = false; CHECK(logLimitMaxIndex() == 6);                   // unknown size: up to 1024 KB
  flashguard::probe();
  // opts v3 stores KB.
  log_limit_index = 7; CHECK(menuLogSaveOptions()); log_limit_index = 0; menuLogLoadOptions(); CHECK(log_limit_index == 7);
  // V63cq: an older (v2) options file is ignored: settings stay as they are.
  { std::ofstream f(root + "/logs/opts.cfg", std::ios::binary); const char v2[5] = {2, 1, 5, (char)0x7F, 5}; f.write(v2, 5); }
  log_limit_index = 0; menuLogLoadOptions(); CHECK(log_limit_index == 0);
  // 9. (V63bk) PX1 session round trip through the viewer path: what was logged is what the viewer reads back.
  log_limit_index = 3; flashguard::probe();
  CHECK(menuLogSetRecording(false));
  CHECK(menuLogSetRecording(true));
  const std::string path = menu_log_record_path;
  std::string expect = "\n--- Minespclone VTEST session log (built " __DATE__ " " __TIME__ ") ---\n";
  for (int i = 0; i < 400; ++i) {
    char l[96]; snprintf(l, sizeof l, "[chunk] generated %d,%d,%d region %d,%d in %d us\n", i % 7, i % 3, i % 5, i / 40, i / 50, 2400 + (i * 37) % 900);
    menuLogAppend(l); expect += l;
  }
  menuLogRecordFlush();
  {
    LogReader r; CHECK(r.open(path.c_str()));
    std::string got; int c; while ((c = r.read()) >= 0) got += (char)c;
    CHECK(got == expect);
    r.seek(0, SeekSet); std::string again; while (r.available()) again += (char)r.read();
    CHECK(again == expect);
    struct stat st; stat((root + path).c_str(), &st);
    fprintf(stderr, "[LOG-LIMIT] px1 session: %zu B text -> %ld B on flash\n", expect.size(), (long)st.st_size);
    CHECK((size_t)st.st_size < expect.size() / 2);
  }
  // 10. (V63cp) The world pool asks for the PX1 writer's heap: the .px1 session is kept, logging continues in a new
  // .txt session, rotations stay .txt, and turning Log to Flash on again brings PX1 back.
  {
    const std::string px1Path = menu_log_record_path;
    CHECK(log_px1 != nullptr && world_pool_release_hook != nullptr);
    CHECK(world_pool_release_hook());
    CHECK(log_px1 == nullptr && menu_log_record_enabled);
    CHECK(strstr(menu_log_record_path, ".txt") != nullptr && px1Path != menu_log_record_path);
    { struct stat st; CHECK(stat((root + px1Path).c_str(), &st) == 0); }   // earlier session kept
    CHECK(!world_pool_release_hook());                                   // nothing left to free
    menuLogAppend("after release\n");
    CHECK(menuLogStartSession() && log_px1 == nullptr && strstr(menu_log_record_path, ".txt") != nullptr);
    CHECK(menuLogSetRecording(false));
    CHECK(menuLogSetRecording(true));
    CHECK(log_px1 != nullptr && strstr(menu_log_record_path, ".px1") != nullptr);
  }
  // A plain .txt session from older builds still reads.
  writeFile("session_000900.txt", 0);
  { std::ofstream f(root + "/logs/session_000900.txt"); f << "old plain log\nline two\n"; }
  { LogReader r; CHECK(r.open("/logs/session_000900.txt")); std::string got; int c; while ((c = r.read()) >= 0) got += (char)c; CHECK(got == "old plain log\nline two\n"); }
  // V63dg: each PX1 window: the session header names it, the viewer reads it back, the option survives a reload,
  // and the writer takes window + CHUNK bytes of history.
  log_px1_table_index = 3;   // V63di: fixed 1024 B table (the default is Auto)
  for (uint8_t wi = 0; wi < LOG_PX1_WINDOW_COUNT; ++wi) {
    log_px1_window_index = wi; CHECK(menuLogSaveOptions());
    log_px1_window_index = LOG_PX1_WINDOW_DEFAULT; menuLogLoadOptions(); CHECK(log_px1_window_index == wi);
    CHECK(menuLogStartSession() && log_px1 && log_px1->window == LOG_PX1_WINDOWS[wi]);
    const std::string path = menu_log_record_path;
    std::string text;
    for (int i = 0; i < 120; ++i) { char line[64]; snprintf(line, sizeof line, "[WIN] line %d window %u abcdefgh\n", i, (unsigned)LOG_PX1_WINDOWS[wi]); menuLogAppend(line); text += line; }
    CHECK(menuLogStartSession());                                           // closes the one above
    { std::ifstream f(root + path, std::ios::binary); std::string b((std::istreambuf_iterator<char>(f)), {});
      CHECK(b.size() > 6 && (uint8_t)b[5] == px1::windowLog2(LOG_PX1_WINDOWS[wi])); }
    { LogReader r; CHECK(r.open(path.c_str())); std::string got; int c; while ((c = r.read()) >= 0) got += (char)c;
      CHECK(got.find(text) != std::string::npos); }
    CHECK(logPx1WriterBytesFor(wi, 3) == sizeof(LogPx1Writer) + 1024U + LOG_PX1_WINDOWS[wi] + px1::CHUNK);
  }
  // V63ge: window Off: the option survives a reload (v8), sessions are plain .txt with no writer, Auto/fixed still work
  // after it, and an older file version cannot carry Off.
  { log_px1_window_index = LOG_PX1_WINDOW_OFF; CHECK(menuLogSaveOptions());
    log_px1_window_index = LOG_PX1_WINDOW_DEFAULT; menuLogLoadOptions(); CHECK(log_px1_window_index == LOG_PX1_WINDOW_OFF && logPx1Off());
    uint8_t wi = 9, ti = 9; CHECK(!logPx1Choose(wi, ti, 200000) && wi == 0 && ti == LOG_PX1_TABLE_SCAN);
    CHECK(menuLogStartSession() && !log_px1);
    const std::string path = menu_log_record_path; CHECK(path.size() > 4 && path.substr(path.size() - 4) == ".txt");
    menuLogAppend("[OFF] plain line\n"); CHECK(menuLogStartSession());
    { std::ifstream f(root + path, std::ios::binary); std::string b((std::istreambuf_iterator<char>(f)), {}); CHECK(b.find("[OFF] plain line") != std::string::npos); }
    { std::ofstream f(root + "/logs/opts.cfg", std::ios::binary); const char v7[8] = {7, 1, 5, (char)0x7F, 0, 1, (char)LOG_PX1_WINDOW_OFF, 0}; f.write(v7, 8); }
    log_px1_window_index = 1; menuLogLoadOptions(); CHECK(log_px1_window_index == LOG_PX1_WINDOW_DEFAULT);   // v7 has no Off
    log_px1_window_index = 3; }
  { std::ofstream f(root + "/logs/opts.cfg", std::ios::binary); const char v3[6] = {3, 1, 5, (char)0x7F, 0, 1}; f.write(v3, 6); }
  log_px1_window_index = 0; menuLogLoadOptions(); CHECK(log_px1_window_index == LOG_PX1_WINDOW_DEFAULT);   // v3: default window
  log_px1_window_index = 2;
  // V63dh: each table size at a 1024 B window: the writer takes table + window + CHUNK, the log reads back, the option is
  // saved (v5) and a v4 file keeps the default table.
  for (uint8_t ti = 0; ti < LOG_PX1_TABLE_COUNT; ++ti) {
    log_px1_window_index = 2; log_px1_table_index = ti; CHECK(menuLogSaveOptions());
    log_px1_table_index = LOG_PX1_TABLE_DEFAULT; menuLogLoadOptions(); CHECK(log_px1_table_index == ti);
    CHECK(LOG_PX1_TABLES[ti].bytes == 2U * LOG_PX1_TABLES[ti].sets * LOG_PX1_TABLES[ti].ways);
    CHECK(logPx1WriterBytesFor(2, ti) == sizeof(LogPx1Writer) + LOG_PX1_TABLES[ti].bytes + 1024U + px1::CHUNK);
    CHECK(menuLogStartSession() && log_px1 && log_px1->table == ti);
    const std::string path = menu_log_record_path;
    std::string text;
    for (int i = 0; i < 150; ++i) { char line[64]; snprintf(line, sizeof line, "[TBL] line %d table %u pos %d\n", i, (unsigned)ti, i * 7 % 13); menuLogAppend(line); text += line; }
    CHECK(menuLogStartSession());
    LogReader r; CHECK(r.open(path.c_str())); std::string got; int c; while ((c = r.read()) >= 0) got += (char)c;
    CHECK(got.find(text) != std::string::npos);
  }
  { std::ofstream f(root + "/logs/opts.cfg", std::ios::binary); const char v4[7] = {4, 1, 5, (char)0x7F, 0, 1, 1}; f.write(v4, 7); }
  log_px1_table_index = 0; menuLogLoadOptions();
  CHECK(log_px1_table_index == LOG_PX1_TABLE_DEFAULT && log_px1_window_index == 1);   // v4: its window, default table
  log_px1_table_index = LOG_PX1_TABLE_DEFAULT; log_px1_window_index = LOG_PX1_WINDOW_DEFAULT;
  // V63di: Auto. The choice is the smallest log among the combinations within free heap / AUTO_DIV, else the smallest
  // writer; a fixed half stays fixed. A session started on Auto uses that choice; v6 saves Auto.
  {
    CHECK(log_px1_window_index == LOG_PX1_WINDOW_AUTO && log_px1_table_index == LOG_PX1_TABLE_AUTO);
    const uint32_t heaps[] = {3000, 15000, 20000, 30000, 40000, 60000, 200000};
    for (uint32_t heap : heaps) {
      uint8_t wi = 9, ti = 9; const bool on = logPx1Choose(wi, ti, heap);
      CHECK(wi < LOG_PX1_WINDOW_COUNT && ti < LOG_PX1_TABLE_COUNT);
      const uint32_t budget = logPx1AutoBudget(heap), bytes = logPx1WriterBytesFor(wi, ti);
      bool anyFits = false;
      for (uint8_t w = 0; w < LOG_PX1_WINDOW_COUNT; ++w) for (uint8_t t = 0; t < LOG_PX1_TABLE_COUNT; ++t) {
        const uint32_t b = logPx1WriterBytesFor(w, t);
        if (b <= budget) { anyFits = true; CHECK(LOG_PX1_PERCENT[wi][ti] <= LOG_PX1_PERCENT[w][t]); }
      }
      CHECK(anyFits ? bytes <= budget : (wi == 0 && ti == LOG_PX1_TABLE_SCAN)); CHECK(on == anyFits);   // V63dq: Scan is the smallest writer
      std::printf("[LOG-LIMIT] auto at %lu B free: window %u B, table %u B, writer %lu B\n", (unsigned long)heap,
                  (unsigned)LOG_PX1_WINDOWS[wi], (unsigned)LOG_PX1_TABLES[ti].bytes, (unsigned long)bytes);
    }
    { uint8_t wi = 0, ti = 9; logPx1Choose(wi, ti, 200000); CHECK(wi == 3 && ti == LOG_PX1_TABLE_SCAN); }   // plenty: the best of all (V63dq: 2048 + Scan)
    log_px1_window_index = 1;                                  // window fixed at 512 B, table Auto
    { uint8_t wi = 0, ti = 9; logPx1Choose(wi, ti, 200000); CHECK(wi == 1 && ti == LOG_PX1_TABLE_SCAN);
      ti = 9; CHECK(logPx1Choose(wi, ti, 1000) && wi == 1 && ti == LOG_PX1_TABLE_SCAN); }   // a fixed half records PX1 even on a low heap
    log_px1_window_index = LOG_PX1_WINDOW_AUTO; log_px1_table_index = 1;   // table fixed at 256 B, window Auto
    { uint8_t wi = 0, ti = 0; logPx1Choose(wi, ti, 200000); CHECK(wi == 3 && ti == 1); }
    log_px1_table_index = LOG_PX1_TABLE_AUTO;
    g_mock_free_heap = 40000;
    CHECK(menuLogStartSession() && log_px1);
    { uint8_t wi = 0, ti = 0; logPx1Choose(wi, ti, 40000); CHECK(log_px1->window == LOG_PX1_WINDOWS[wi] && log_px1->table == ti); }
    g_mock_free_heap = 3000;                                   // both Auto, nothing fits: plain .txt session
    CHECK(menuLogStartSession() && !log_px1 && std::string(menu_log_record_path).find(".txt") != std::string::npos);
    CHECK(std::string(menuPx1Hint(0)).find("plain text") != std::string::npos);   // the menu says so
    g_mock_free_heap = 30000;
    { const std::string h = menuPx1Hint(1); std::printf("[LOG-LIMIT] hint: %s\n", h.c_str() + 5);
      char u[40]; logPx1FormatBytes(u, sizeof u, logPx1WriterBytesFor(2, LOG_PX1_TABLE_SCAN)); const std::string uses = std::string("Uses ") + u + " B heap";
      CHECK(h.find(uses) != std::string::npos && h.find("window 1024 B auto, table scan auto") != std::string::npos
            && h.find("Free heap 30,000 B; Auto takes at most 2,500 B") != std::string::npos); }
    log_px1_window_index = 2; log_px1_table_index = 2;
    { const std::string h = menuPx1Hint(0); std::printf("[LOG-LIMIT] hint: %s\n", h.c_str() + 5);
      CHECK(h.find("(window 1024 B, table 512 B)") != std::string::npos && h.find("Auto takes") == std::string::npos); }
    // V63dj: Scan, picked by hand: no table in the writer, the log reads back, hint and value say Scan, v7 keeps it.
    log_px1_window_index = 3; log_px1_table_index = LOG_PX1_TABLE_SCAN;
    CHECK(logPx1WriterBytesFor(3, LOG_PX1_TABLE_SCAN) == sizeof(LogPx1Writer) + 2048U + px1::CHUNK);
    { char vb[16]; CHECK(std::string(mvLgTable(vb, sizeof vb)) == "Scan");
      const std::string h = menuPx1Hint(1); std::printf("[LOG-LIMIT] hint: %s\n", h.c_str() + 5);
      CHECK(h.find("table scan)") != std::string::npos && h.find("12.1%") != std::string::npos && h.find("more CPU") != std::string::npos); }
    { CHECK(menuLogStartSession() && log_px1 && log_px1->table == LOG_PX1_TABLE_SCAN);
      CHECK(log_px1->enc.sets == 0 && log_px1->enc.ways == 1);   // V63dq: Scan from the menu is the word scan
      const std::string path = menu_log_record_path; std::string text;
      for (int i = 0; i < 300; ++i) { char line[80]; snprintf(line, sizeof line, "[SCAN] chunk %d,%d region %d slot %d\n", i % 9, i % 4, i % 3, i * 7 % 20); menuLogAppend(line); text += line; }
      CHECK(log_px1->blocks > 0);
      CHECK(menuLogStartSession());
      LogReader r; CHECK(r.open(path.c_str())); std::string got; int c; while ((c = r.read()) >= 0) got += (char)c;
      CHECK(got.find(text) != std::string::npos); }
    CHECK(menuLogSaveOptions()); log_px1_table_index = 1; menuLogLoadOptions(); CHECK(log_px1_table_index == LOG_PX1_TABLE_SCAN);
    { std::ofstream f(root + "/logs/opts.cfg", std::ios::binary); const char v6[8] = {6, 1, 5, (char)0x7F, 0, 1, 2, 1}; f.write(v6, 8); }
    menuLogLoadOptions(); CHECK(log_px1_window_index == 2 && log_px1_table_index == 2);   // v6 512 B table -> index 2
    { std::ofstream f(root + "/logs/opts.cfg", std::ios::binary); const char v6[8] = {6, 1, 5, (char)0x7F, 0, 1, 4, 3}; f.write(v6, 8); }
    menuLogLoadOptions(); CHECK(log_px1_window_index == LOG_PX1_WINDOW_AUTO && log_px1_table_index == LOG_PX1_TABLE_AUTO);
    log_px1_window_index = LOG_PX1_WINDOW_AUTO; log_px1_table_index = LOG_PX1_TABLE_AUTO;
    g_mock_free_heap = 20000;
    CHECK(menuLogSaveOptions());
    log_px1_window_index = 0; log_px1_table_index = 0; menuLogLoadOptions();
    CHECK(log_px1_window_index == LOG_PX1_WINDOW_AUTO && log_px1_table_index == LOG_PX1_TABLE_AUTO);
    { std::ofstream f(root + "/logs/opts.cfg", std::ios::binary); const char v5[8] = {5, 1, 5, (char)0x7F, 0, 1, 4, 3}; f.write(v5, 8); }
    log_px1_window_index = 0; log_px1_table_index = 0; menuLogLoadOptions();   // v5 has no Auto: out of range = default
    CHECK(log_px1_window_index == LOG_PX1_WINDOW_DEFAULT && log_px1_table_index == LOG_PX1_TABLE_DEFAULT);
  }
  // V63cr: a version 1 .px1 (before PX1-K) is not decoded; the viewers show one line saying so.
  { std::ofstream f(root + "/logs/session_000901.px1", std::ios::binary); const char v1[10] = {'P','X','1','L',1,10,(char)0xA0,0,1,0x21}; f.write(v1, 10); }
  { LogReader r; CHECK(r.open("/logs/session_000901.px1")); std::string got; int c; while ((c = r.read()) >= 0) got += (char)c;
    CHECK(got.find("Old PX1 log") == 0 && got.back() == '\n'); r.seek(0, SeekSet); CHECK(r.read() == 'O'); }
  fprintf(stderr, "[LOG-LIMIT] %s (%d failed checks)\n", fails ? "FAIL" : "ok", fails);
  return fails ? 1 : 0;
}
