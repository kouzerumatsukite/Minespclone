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
  // V63cr: a version 1 .px1 (before PX1-K) is not decoded; the viewers show one line saying so.
  { std::ofstream f(root + "/logs/session_000901.px1", std::ios::binary); const char v1[10] = {'P','X','1','L',1,10,(char)0xA0,0,1,0x21}; f.write(v1, 10); }
  { LogReader r; CHECK(r.open("/logs/session_000901.px1")); std::string got; int c; while ((c = r.read()) >= 0) got += (char)c;
    CHECK(got.find("Old PX1 v1 log") == 0 && got.back() == '\n'); r.seek(0, SeekSet); CHECK(r.read() == 'O'); }
  fprintf(stderr, "[LOG-LIMIT] %s (%d failed checks)\n", fails ? "FAIL" : "ok", fails);
  return fails ? 1 : 0;
}
