// V63cg: Wi-Fi Mode page (mode changes only by picking it there) and the captive portal + DNS + mDNS switch.
// Run from tests/ui/run.sh, or:
//   g++ -std=gnu++17 -w -O0 -Itests/ui/mock -I. tests/ui/wifi_menu_test.cpp -o /tmp/wifi_menu && /tmp/wifi_menu
#define ESP8266 1
#define ARDUINO_ARCH_ESP8266 1
#include "mock/Arduino.h"
#include "../../firmware/minespclone/src/app/device_platform.h"
#include "../../firmware/minespclone/src/core/engine.h"
#include "../../firmware/minespclone/src/app/device_session.h"
#include "../../firmware/minespclone/src/ui/device_ui.h"
#include "../../firmware/minespclone/src/app/device_app.h"
static int fails = 0;
#define CHECK(c) do { if (!(c)) { ++fails; printf("FAIL line %d: %s\n", __LINE__, #c); } } while (0)

static AsyncWebServerRequest request(const char* host, const char* url) {
  AsyncWebServerRequest r; r.host_ = host; r.url_ = url; r.method_ = HTTP_GET; r.authed = true;
  http_server.dispatch(&r);
  return r;
}
static void openModePage() {
  app_state = STATE_MENU_WIFI; menu_cursor = (int8_t)menuRowOfItem(MENU_ITEM_WIFI_MODE);
  handleMenuAction(0, 0, true);
}

int main() {
  setDefaultConfig();
  initWifiAndWebSocket();
  const int routes = (int)msc_routes.n;

  // 1. The Wi-Fi Settings row only opens the page: left/right there change nothing.
  cfg.wifi_mode = 0; app_state = STATE_MENU_WIFI; menu_cursor = (int8_t)menuRowOfItem(MENU_ITEM_WIFI_MODE);
  handleMenuAction(0, +1, false); handleMenuAction(0, -1, false);
  CHECK(cfg.wifi_mode == 0 && app_state == STATE_MENU_WIFI);

  // 2. Entering puts the cursor on the current mode, for each mode.
  for (uint8_t m = 0; m < 3; ++m) {
    cfg.wifi_mode = m; openModePage();
    CHECK(app_state == STATE_MENU_WIFI_MODE && menu_cursor == m);
    CHECK(menuItemCountForState() == 3);
    app_state = STATE_MENU_WIFI;
  }

  // 3. Picking the current mode returns without touching Wi-Fi; left/right on the page do nothing.
  cfg.wifi_mode = 0; WiFi.m = WIFI_AP_STA; openModePage();
  handleMenuAction(0, +1, false); CHECK(app_state == STATE_MENU_WIFI_MODE && cfg.wifi_mode == 0);
  Serial.out.clear();
  handleMenuAction(0, 0, true);
  CHECK(app_state == STATE_MENU_WIFI && menuTftItemIdForIndex(menu_cursor) == MENU_ITEM_WIFI_MODE);
  CHECK(cfg.wifi_mode == 0 && Serial.out.find("Mode set") == std::string::npos);

  // 4. Picking another mode applies it and returns to the Wi-Fi Mode row.
  strcpy(cfg.sta_ssid, "Home");
  openModePage(); menu_cursor = 1; handleMenuAction(0, 0, true);          // AP only
  CHECK(cfg.wifi_mode == 1 && WiFi.m == WIFI_AP && app_state == STATE_MENU_WIFI);
  CHECK(Serial.out.find("[WIFI] Mode set to AP only") != std::string::npos);
  openModePage(); CHECK(menu_cursor == 1);
  menu_cursor = 2; handleMenuAction(0, 0, true);                            // STA only
  CHECK(cfg.wifi_mode == 2 && WiFi.m == WIFI_STA);
  openModePage(); menu_cursor = 0; handleMenuAction(0, 0, true);          // back to AP+STA
  CHECK(cfg.wifi_mode == 0 && WiFi.m == WIFI_AP_STA);
  // The page's descriptions say what AP and STA stand for.
  { app_state = STATE_MENU_WIFI_MODE; DeviceMenuItem items[8] = {}; char values[8][20] = {}; int n = 0;
    menuBuildItems(items, values, n); menuAssignTftDescriptions(items, n);
    char d[160]; menuPlainDescription(items[0], d, sizeof d); CHECK(strstr(d, "AP (Access Point)") && strstr(d, "STA (Station)"));
    CHECK(items[0].value && !strcmp(items[0].value, "current") && !items[1].value);
    app_state = STATE_MENU_WIFI; }

  // 5. Portal + DNS: DNS answers every name with the AP address while the AP is up; mDNS name in every mode.
  CHECK(g_net.portal_enabled);
  CHECK(g_net.dns.running && g_net.dns.port == 53 && g_net.dns.domain == "*" && g_net.dns.ip == IPAddress(192, 168, 4, 1));
  CHECK(g_net.dns.err == DNSReplyCode::NoError);
  CHECK(MDNS.running && MDNS.name == MINESPCLONE_HOSTNAME && MDNS.services.size() == 1 && MDNS.services[0] == "http/tcp");
  cfg.wifi_mode = 2; applyWifiConfig(); CHECK(!g_net.dns.running && MDNS.running);   // STA only: no AP, no DNS
  cfg.wifi_mode = 0; applyWifiConfig(); CHECK(g_net.dns.running);
  { const long p0 = g_net.dns.polls, u0 = MDNS.updates; netPortalService(); CHECK(g_net.dns.polls == p0 + 1 && MDNS.updates == u0 + 1); }

  // 6. HTTP: other host names get the landing page (OS connectivity checks), this device's names get the routes.
  { auto r = request("connectivitycheck.gstatic.com", "/generate_204");
    CHECK(r.sentCode == 200 && r.sentBody.find("Open the controller") != std::string::npos);
    CHECK(r.sentBody.find("http://192.168.4.1/") != std::string::npos && r.sentBody.find(MINESPCLONE_LOCAL_NAME) != std::string::npos); }
  { auto r = request("captive.apple.com", "/hotspot-detect.html"); CHECK(r.sentCode == 200 && r.sentBody.find("Minespclone") != std::string::npos); }
  { auto r = request("192.168.4.1", "/nope"); CHECK(r.sentCode == 404); }                 // own address: normal routing
  { auto r = request("192.168.4.1:80", "/nope"); CHECK(r.sentCode == 404); }
  { auto r = request(MINESPCLONE_LOCAL_NAME, "/admin"); CHECK(r.sentCode == 200); }
  { std::string up = MINESPCLONE_LOCAL_NAME; for (char& ch : up) ch = (char)toupper((unsigned char)ch);
    auto r = request(up.c_str(), "/nope"); CHECK(r.sentCode == 404); }
  CHECK((int)msc_routes.n == routes);                                                    // no route added

  // 7. The switch: off stops DNS and mDNS (foreign names then get 404), on starts them again; saved in EEPROM.
  app_state = STATE_MENU_WIFI; menu_cursor = (int8_t)menuRowOfItem(MENU_ITEM_WIFI_PORTAL);
  handleMenuAction(0, +1, false);
  CHECK(!g_net.portal_enabled && !g_net.dns.running && !MDNS.running);
  { auto r = request("connectivitycheck.gstatic.com", "/generate_204"); CHECK(r.sentCode == 404); }
  loadConfig(); CHECK(!g_net.portal_enabled);                                              // persisted off
  handleMenuAction(0, -1, false);
  CHECK(g_net.portal_enabled && g_net.dns.running && MDNS.running);
  loadConfig(); CHECK(g_net.portal_enabled);
  EEPROM.write(sizeof(DeviceConfigV1) + 18, 0xFF); EEPROM.commit(); loadConfig(); CHECK(g_net.portal_enabled);   // older EEPROM: on

  // 9. V63ci: names come from net_names.h (run.sh also builds this test with another AP name and host name).
  CHECK(WiFi.ap_ssid == MINESPCLONE_AP_SSID && WiFi.ap_pass == MINESPCLONE_AP_PASS);
  CHECK(MDNS.name == MINESPCLONE_HOSTNAME);
  { app_state = STATE_MENU_WIFI_MODE; DeviceMenuItem items[8] = {}; char values[8][20] = {}; int n = 0;
    menuBuildItems(items, values, n); menuAssignTftDescriptions(items, n);
    char d[160]; menuPlainDescription(items[0], d, sizeof d); CHECK(strstr(d, MINESPCLONE_AP_SSID) != nullptr);
    menuPlainDescription(items[2], d, sizeof d); CHECK(strstr(d, MINESPCLONE_LOCAL_NAME) != nullptr);
    app_state = STATE_MENU_WIFI; }
  { auto r = request(MINESPCLONE_LOCAL_NAME, "/nope"); CHECK(r.sentCode == 404); }   // own name: normal routing
  { auto r = request("example.com", "/"); CHECK(r.sentBody.find(MINESPCLONE_LOCAL_NAME) != std::string::npos); }
  // V63cj: web login from net_names.h, for HTTP pages and the WebSocket; the landing page names the user.
  { auto r = request(MINESPCLONE_AP_IP_TEXT, "/admin"); CHECK(r.auth_user == MINESPCLONE_HTTP_USER && r.auth_pass == MINESPCLONE_HTTP_PASS); }
  CHECK(ws_server.auth_user == MINESPCLONE_HTTP_USER && ws_server.auth_pass == MINESPCLONE_HTTP_PASS);
  { auto r = request("example.com", "/"); CHECK(r.sentBody.find("(user " MINESPCLONE_HTTP_USER ")") != std::string::npos);
    CHECK(r.sentBody.find(MINESPCLONE_HTTP_PASS) == std::string::npos); }                // never the password
  printf("[WIFI-MENU] AP \"%s\", host %s, web user %s\n", MINESPCLONE_AP_SSID, MINESPCLONE_LOCAL_NAME, MINESPCLONE_HTTP_USER);

  // 8. The Scan row is found by item, wherever it sits on the page.
  app_state = STATE_MENU_WIFI; CHECK(menuTftItemIdForIndex(menuRowOfItem(MENU_ITEM_WIFI_SCAN)) == MENU_ITEM_WIFI_SCAN);

  printf(fails ? "[WIFI-MENU] %d failed checks\n" : "[WIFI-MENU] ok\n", fails);
  return fails ? 1 : 0;
}
