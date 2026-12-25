// V63gf: log conversion (Log storage > Convert logs). Compress all, recompress all, uncompress all and a picked file on
// the mock LittleFS: text survives every round trip, the open session is never touched, progress numbers add up,
// a recompress that is not smaller keeps the original, a cancelled job leaves the original and no temp file, and the
// progress screen draws on both displays.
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
#include <string>

static int fails = 0;
#define CHECK(c) do { if (!(c)) { ++fails; fprintf(stderr, "[LOG-CONVERT] CHECK FAILED line %d: %s\n", __LINE__, #c); } } while (0)
static std::string root = "/tmp/mock_fs_logconv";
static bool has(const std::string& name) { struct stat st; return stat((root + "/logs/" + name).c_str(), &st) == 0; }
static size_t sizeOf(const std::string& name) { struct stat st; return stat((root + "/logs/" + name).c_str(), &st) == 0 ? (size_t)st.st_size : 0; }
static std::string text(int id, int lines) {
  std::string t;
  for (int i = 0; i < lines; ++i) { char b[96]; snprintf(b, sizeof b, "[CHUNK] session %d line %d generated column %d,%d free %u\n", id, i, i % 17, i % 5, 20000u + (unsigned)(i * 13 % 997)); t += b; }
  return t;
}
static std::string readLog(const std::string& name) {
  LogReader r; std::string got; if (!r.open(("/logs/" + name).c_str())) return "<open failed>";
  int c; while ((c = r.read()) >= 0) got += (char)c; return got;
}
static void writeTxt(int id, const std::string& t) {
  char n[40]; snprintf(n, sizeof n, "session_%06d.txt", id);
  std::ofstream f(root + "/logs/" + n, std::ios::binary); f << t;
}
static void runToEnd() { for (int i = 0; i < 100000 && logconv::running(); ++i) { g_mock_millis += 1; logconv::service(); } }

int main() {
  g_fs_root = root;
  system(("rm -rf " + root + " && mkdir -p " + root + "/logs").c_str());
  fs_ready = true; g_mock_free_heap = 30000;
  const std::string t1 = text(1, 300), t2 = text(2, 40), t3 = text(3, 900);
  writeTxt(1, t1); writeTxt(2, t2); writeTxt(3, t3);
  // The open session (id 9) must never be converted.
  platformSnprintf(g_menu.log_record_path, sizeof g_menu.log_record_path, "/logs/session_000009.txt");
  writeTxt(9, "open session\n");

  // 1. Compress all: three .txt -> .px1, text identical, totals add up.
  CHECK(logconv::start(logconv::OP_COMPRESS));
  CHECK(logconv::st.filesTotal == 3 && logconv::st.allIn == t1.size() + t2.size() + t3.size());
  bool sawPartial = false;
  for (int i = 0; i < 100000 && logconv::running(); ++i) {
    logconv::service();
    if (logconv::running() && logconv::st.fileInPos > 0 && logconv::st.fileInPos < logconv::st.fileIn) sawPartial = true;
  }
  CHECK(sawPartial);
  CHECK(logconv::st.phase == logconv::DONE && logconv::st.filesDone == 3 && logconv::st.allInDone == logconv::st.allIn);
  CHECK(has("session_000001.px1") && has("session_000002.px1") && has("session_000003.px1"));
  CHECK(!has("session_000001.txt") && !has("session_000003.txt") && has("session_000009.txt"));
  CHECK(!has("convert_tmp.px1") && !has("convert_tmp.txt"));
  CHECK(readLog("session_000001.px1") == t1 && readLog("session_000002.px1") == t2 && readLog("session_000003.px1") == t3);
  CHECK(sizeOf("session_000003.px1") < t3.size() / 2);
  CHECK(logconv::st.allOut == sizeOf("session_000001.px1") + sizeOf("session_000002.px1") + sizeOf("session_000003.px1"));
  logconv::dismiss(); CHECK(!logconv::visible());

  // 2. Recompress all with less heap than the first time: nothing gets bigger; text still identical.
  const size_t before3 = sizeOf("session_000003.px1");
  g_mock_free_heap = 4000;
  CHECK(logconv::start(logconv::OP_RECOMPRESS)); runToEnd();
  CHECK(logconv::st.phase == logconv::DONE && logconv::st.filesDone == 3);
  CHECK(sizeOf("session_000003.px1") <= before3 && logconv::st.kept >= 1);   // a smaller window does not win: kept
  CHECK(readLog("session_000003.px1") == t3);
  logconv::dismiss();
  g_mock_free_heap = 30000;

  // 3. Uncompress all: back to the same text bytes.
  CHECK(logconv::start(logconv::OP_UNCOMPRESS)); runToEnd();
  CHECK(logconv::st.phase == logconv::DONE && logconv::st.filesDone == 3);
  CHECK(has("session_000001.txt") && !has("session_000001.px1"));
  { std::ifstream f(root + "/logs/session_000003.txt", std::ios::binary); std::string b((std::istreambuf_iterator<char>(f)), {}); CHECK(b == t3); }
  logconv::dismiss();

  // 4. A picked file only (from Saved logs in pick mode): compresses session 2, leaves 1 and 3 as they are.
  app_state = STATE_MENU_LOG_CONVERT; menu_cursor = (int8_t)menuRowOfItem(MENU_ITEM_LOG_COMPRESS_PICK);
  handleMenuAction(0, 0, true); CHECK(app_state == STATE_MENU_LOG_FILES && log_pick_mode);
  int row = -1; for (unsigned i = 0; i < g_menu.log_file_count; ++i) if (strcmp(g_menu.log_files[i], "session_000002.txt") == 0) row = (int)i;
  CHECK(row >= 0);
  menu_cursor = (int8_t)row; handleMenuAction(0, 0, true);
  CHECK(logconv::running() && logconv::st.single && logconv::st.filesTotal == 1);
  g_display.mode = DISPLAY_TFT; menu_dirty = true; renderMenuScreen();              // progress screen on the TFT
  g_display.mode = DISPLAY_OLED; menu_dirty = true; renderMenuScreen();             // and the OLED
  runToEnd();
  CHECK(has("session_000002.px1") && has("session_000001.txt") && has("session_000003.txt"));
  CHECK(readLog("session_000002.px1") == t2);
  menu_dirty = true; renderMenuScreen();                                         // result screen
  handleMenuAction(0, 0, true); CHECK(!logconv::visible() && app_state == STATE_MENU_LOG_FILES);
  menu_cursor = (int8_t)g_menu.log_file_count; handleMenuAction(0, 0, true);        // Back from the pick list
  CHECK(!log_pick_mode && app_state == STATE_MENU_LOG_CONVERT && menuTftItemIdForIndex(menu_cursor) == MENU_ITEM_LOG_COMPRESS_PICK);
  g_display.mode = DISPLAY_TFT;

  // 5. Cancel mid-file from the progress screen: the original stays, no temp file, a STOPPED result to close.
  CHECK(logconv::start(logconv::OP_COMPRESS));
  for (int i = 0; i < 3; ++i) logconv::service();
  handleMenuAction(0, 0, true); CHECK(logconv::st.phase == logconv::STOPPED && logconv::visible());
  CHECK(!has("convert_tmp.px1"));
  CHECK(readLog("session_000003.txt") == t3 || readLog("session_000003.px1") == t3);
  CHECK(has("session_000001.txt") || has("session_000001.px1"));
  handleMenuAction(0, 0, true); CHECK(!logconv::visible());

  // 6. From Memory view > Log, Select menu > Compress all: the view closes and the job runs.
  app_state = STATE_MENU_OTHERS; menuOpenMemDiag(); g_menu.mem_view_page = 2;
  handleMenuAction(0, 0, true); CHECK(g_menu.mem_view_menu);
  handleMenuAction(0, 0, true);                                                  // first item: Compress all
  CHECK(!g_menu.show_mem_diag && logconv::visible());
  runToEnd(); CHECK(logconv::st.phase == logconv::DONE);
  CHECK(readLog("session_000001.px1") == t1 && readLog("session_000003.px1") == t3);
  handleMenuAction(0, 0, true);

  // 7. Nothing to do: a DONE screen that says so.
  CHECK(!logconv::start(logconv::OP_COMPRESS) && logconv::st.phase == logconv::DONE && logconv::st.why == logconv::W_NOTHING);
  logconv::dismiss();
  CHECK(has("session_000009.txt"));                                              // the open session, untouched throughout

  std::printf("[LOG-CONVERT] %s (%d failed)\n", fails ? "FAIL" : "ok", fails);
  return fails ? 1 : 0;
}
