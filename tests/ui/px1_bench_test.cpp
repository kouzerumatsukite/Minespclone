// V63dk: Experimental > Benchmark PX1-K on the real device_ui.h against the LittleFS mock: runs every option on the
// newest logs (topped up with built-in text), writes /logs/px1bench.txt, reads every PX1 output back, cleans up its
// temporary files, pauses and resumes logging, and stops when the page is left.
//   g++ -std=gnu++17 -w -O0 -Itests/ui/mock -I. tests/ui/px1_bench_test.cpp -o /tmp/px1b && /tmp/px1b
#define ESP8266 1
#define MINESPCLONE_VERSION "VTEST"
#define ARDUINO_ARCH_ESP8266 1
#include "mock/Arduino.h"
#include "../../firmware/minespclone/src/app/device_platform.h"
#include "../../firmware/minespclone/src/core/engine.h"
#include "../../firmware/minespclone/src/app/device_session.h"
#include "../../firmware/minespclone/src/ui/device_ui.h"
#include "../../firmware/minespclone/src/app/device_app.h"
#include <fstream>
#include <sstream>
#include <string>
static int fails = 0;
#define CHECK(c) do { if (!(c)) { ++fails; fprintf(stderr, "[PX1-BENCH] CHECK FAILED line %d: %s\n", __LINE__, #c); } } while (0)
static std::string root = "/tmp/mock_fs_px1bench";
static bool has(const char* path) { struct stat st; return stat((root + path).c_str(), &st) == 0; }
static std::string readAll(const char* path) { std::ifstream f(root + path, std::ios::binary); std::stringstream s; s << f.rdbuf(); return s.str(); }
static int runToEnd() {
  int calls = 0;
  while (px1bench::running() && calls < 100000) { px1bench::service(); ++calls; g_mock_millis += 1; }
  return calls;
}
static int count(const std::string& s, const std::string& sub) { int n = 0; for (size_t p = s.find(sub); p != std::string::npos; p = s.find(sub, p + 1)) ++n; return n; }

int main() {
  g_fs_root = root;
  system(("rm -rf " + root + " && mkdir -p " + root + "/logs").c_str());
  LittleFS.begin(); fs_ready = true; setDefaultConfig();
  g_mock_free_heap = 40000;
  // A recording session with some text: the benchmark closes it, uses it as input and starts a new one after.
  menu_log_record_enabled = true; log_px1_window_index = 2; log_px1_table_index = 3;
  CHECK(menuLogStartSession());
  std::string logged;
  for (int i = 0; i < 400; ++i) { char l[80]; snprintf(l, sizeof l, "[chunk] generated %d,%d,%d region %d in %d us\n", i % 9, i % 4, i % 7, i % 3, i * 37 % 9000); menuLogAppend(l); logged += l; }
  const std::string firstSession = menu_log_record_path;

  // 1. The row is first on the Experimental page, idle value "Run".
  app_state = STATE_MENU_EXPERIMENTAL; menu_cursor = (int8_t)menuRowOfItem(MENU_ITEM_EXP_PX1_BENCH);
  CHECK(menu_cursor == 0);
  { char b[16]; CHECK(std::string(mvExPx1Bench(b, sizeof b)) == "Run"); }
  // 2. Select starts it: logging paused, the session closed.
  handleMenuAction(0, 0, true);
  CHECK(px1bench::running() && !menu_log_record_enabled && !log_px1);
  { char b[16]; CHECK(std::string(mvExPx1Bench(b, sizeof b)) == "Text"); }
  CHECK(std::string(menuPx1BenchHint()).find("Collecting log text") != std::string::npos);
  px1bench::service();
  CHECK(px1bench::st.phase == px1bench::RUN && px1bench::st.textBytes == px1bench::TEXT_BYTES);
  CHECK(px1bench::st.fromLogs >= logged.size() && px1bench::st.fromLogs < px1bench::TEXT_BYTES);   // the session, then built-in lines
  { const std::string src = readAll(px1bench::path(px1bench::P_SRC)); CHECK(src.size() == px1bench::TEXT_BYTES && src.find(logged) != std::string::npos); }
  { char b[16]; CHECK(std::string(mvExPx1Bench(b, sizeof b)) == "1/21"); }
  // 3. Run to the end: 21 result lines (V63dl: + scan-w at each window), every PX1 read-back ok, sizes sane, temporary files gone, logging resumed.
  runToEnd();
  CHECK(px1bench::st.phase == px1bench::DONE);
  { char b[16]; CHECK(std::string(mvExPx1Bench(b, sizeof b)) == "Done"); }
  const std::string res = readAll(px1bench::path(px1bench::P_RESULT));
  std::printf("%s", res.c_str());
  CHECK(res.find("[PX1B] Minespclone VTEST, CPU 160 MHz") != std::string::npos);
  CHECK(count(res, "[PX1B] plain text: 32768 B (100%)") == 1);
  CHECK(count(res, " ok\n") == 20 && res.find("MISMATCH") == std::string::npos);
  CHECK(res.find("2048 scan   : ") != std::string::npos && res.find(" 256 256 B  : ") != std::string::npos);
  CHECK(!has(px1bench::path(px1bench::P_SRC)) && !has(px1bench::path(px1bench::P_OUT)) && !has(px1bench::path(px1bench::P_RAW)));
  CHECK(menu_log_record_enabled && log_px1 && firstSession != menu_log_record_path);
  // The results also went into the new session through platformLog.
  CHECK(menuLogStartSession());
  { LogReader r; std::string prev = "/logs/session_000002.px1"; CHECK(r.open(prev.c_str())); std::string got; int c; while ((c = r.read()) >= 0) got += (char)c;
    CHECK(count(got, "[PX1B] ") >= 22 && got.find("[PX1B] done in") != std::string::npos); }
  CHECK(std::string(menuPx1BenchHint()).find("Done.") != std::string::npos);
  // Every PX1 line: output smaller than the text; Scan beats the 1024 B table at each window.
  { std::istringstream in(res); std::string line; unsigned long scan[4] = {}, scanw[4] = {}, big[4] = {}; int w = 0;
    while (std::getline(in, line)) {
      unsigned win = 0; unsigned long out = 0; const size_t colon = line.find(" : ");
      if (line.compare(0, 7, "[PX1B] ") || colon == std::string::npos || sscanf(line.c_str() + 7, "%u", &win) != 1 ||
          sscanf(line.c_str() + colon + 3, "%lu B", &out) != 1) continue;
      std::string tbl = line.substr(12, colon - 12); while (!tbl.empty() && tbl.back() == ' ') tbl.pop_back();
      CHECK(out > 6 && out < px1bench::TEXT_BYTES);
      w = win == 256 ? 0 : win == 512 ? 1 : win == 1024 ? 2 : 3;
      if (tbl == "scan") scan[w] = out; if (tbl == "scan-w") scanw[w] = out; if (tbl == "1024 B") big[w] = out;
    }
    for (int k = 0; k < 4; ++k) CHECK(scan[k] && big[k] && scan[k] <= big[k] && scanw[k] == scan[k]); }   // word scan: same bytes
  // 4. A second run, started again from the row.
  handleMenuAction(0, 0, true); CHECK(px1bench::running());
  px1bench::service();   // source
  // 5. Leaving the page stops it and cleans up; logging resumes.
  app_state = STATE_MENU_OTHERS; px1bench::service();
  CHECK(px1bench::st.phase == px1bench::STOPPED && menu_log_record_enabled && log_px1);
  CHECK(!has(px1bench::path(px1bench::P_SRC)) && !has(px1bench::path(px1bench::P_OUT)));
  app_state = STATE_MENU_EXPERIMENTAL;
  CHECK(std::string(menuPx1BenchHint()).find("Stopped:") != std::string::npos);
  // 6. Selecting again while running stops it.
  handleMenuAction(0, 0, true); CHECK(px1bench::running());
  handleMenuAction(0, 0, true); CHECK(px1bench::st.phase == px1bench::STOPPED);
  // 7. With logging off it runs and leaves logging off.
  menu_log_record_enabled = false; menuLogCloseRecorder();
  handleMenuAction(0, 0, true); runToEnd();
  CHECK(px1bench::st.phase == px1bench::DONE && !menu_log_record_enabled && !log_px1);
  std::printf("[PX1-BENCH] %s (%d failed checks)\n", fails ? "FAIL" : "ok", fails);
  return fails ? 1 : 0;
}
