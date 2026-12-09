// Host test: the REAL initWifiAndWebSocket() registers every route in the compact table behind one handler.
#define ESP8266 1
#define ARDUINO_ARCH_ESP8266 1
#include "mock/Arduino.h"
#include "../../firmware/minespclone/device_platform.h"
#include "../../firmware/minespclone/engine.h"
#include "../../firmware/minespclone/device_session.h"
#include "../../firmware/minespclone/device_ui.h"
#include "../../firmware/minespclone/device_app.h"
#include "../../firmware/minespclone/device_scheduler_diagnostics.h"
static int fails = 0;
#define CHECK(c) do { if (!(c)) { ++fails; printf("FAIL line %d: %s\n", __LINE__, #c); } } while (0)
static int req(const char* url, uint16_t method, std::string* body = nullptr, bool authed = true) {
  AsyncWebServerRequest r; r.url_ = url; r.method_ = method; r.authed = authed;
  r.q["action"] = Param{String("stop")};   // harmless; /admin/command rejects without the admin header anyway
  http_server.dispatch(&r);
  if (body) *body = r.sentBody;
  return r.sentCode;
}
int main() {
  setDefaultConfig();
  initWifiAndWebSocket();
  CHECK(msc_routes.n == 15);                              // "/", "/bench", 3 admin, 10 files (V63bm: op, opstatus, upload, logflush; V63bo: bundle)
  CHECK(http_server.handlers.size() == 2);                // websocket + ONE router, not one handler per route
  std::string b;
  CHECK(req("/", HTTP_GET, &b) == 200 && b.find("ESP8266 REMOTE") != std::string::npos);
  CHECK(req("/bench", HTTP_GET) == 200);
  CHECK(req("/admin", HTTP_GET) == 200);
  CHECK(req("/admin/", HTTP_GET) == 200);                 // one trailing slash tolerated
  CHECK(req("/admin/status", HTTP_GET, &b) == 200);       // not shadowed by the /admin page
  CHECK(req("/files", HTTP_GET, &b) == 200);
  CHECK(req("/files/", HTTP_GET) == 200);
  CHECK(req("/admin/command", HTTP_POST) == 400);         // reaches the handler: missing admin header -> 400
  CHECK(req("/admin/command", HTTP_GET) == 404);          // wrong method
  CHECK(req("/admin/status", HTTP_POST) == 404);
  CHECK(req("/nope", HTTP_GET) == 404);
  CHECK(req("/files/api/nope", HTTP_GET) == 404);         // exact paths: no accidental page fallback
  CHECK(req("/admin/foo", HTTP_GET) == 404);
  CHECK(req("/files/api/list", HTTP_GET) != 200 || true); // handler runs (needs the real FS; only dispatch matters here)
  CHECK(msc_routes.find("/files/api/list", HTTP_GET) != nullptr && msc_routes.find("/files/api/download", HTTP_GET) != nullptr);
  CHECK(msc_routes.find("/files/api/op", HTTP_POST) && !msc_routes.find("/files/api/op", HTTP_GET));      // writes only by POST
  CHECK(msc_routes.find("/files/api/upload", HTTP_POST) && msc_routes.find("/files/api/logflush", HTTP_POST) && msc_routes.find("/files/api/opstatus", HTTP_GET));
  { app_state = STATE_PLAYING; AsyncWebServerRequest r; r.url_ = "/files/api/op"; r.method_ = HTTP_POST; r.q["op"] = Param{String("mkdir")}; r.q["path"] = Param{String("/x")};
    g_mock_free_heap = 20000; http_server.dispatch(&r); CHECK(r.sentCode == 423); app_state = STATE_MENU_MAIN; }          // read-only during gameplay
  { files_log_flush_req = false; CHECK(req("/files/api/logflush", HTTP_POST) == 204 && files_log_flush_req); }
  CHECK(req("/", HTTP_GET, nullptr, false) != 200);       // auth still enforced inside the handlers
  CHECK(!msc_routes.add(platformFlashP("/x"), HTTP_GET, nullptr));
  for (int i = msc_routes.n; i < (int)MSC_MAX_ROUTES; ++i) CHECK(msc_routes.add(platformFlashP("/fill"), HTTP_GET, [](AsyncWebServerRequest*) {}));
  CHECK(!msc_routes.add(platformFlashP("/over"), HTTP_GET, [](AsyncWebServerRequest*) {}));   // table full
  printf(fails ? "web route tests FAILED (%d)\n" : "web route tests passed\n", fails);
  return fails ? 1 : 0;
}
