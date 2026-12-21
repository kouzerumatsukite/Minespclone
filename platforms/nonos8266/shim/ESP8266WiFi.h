#pragma once
// Real ESP8266_NONOS_SDK Wi-Fi shim (STA + SoftAP + scan) without Arduino ESP8266WiFi.a.
#include <Arduino.h>
extern "C" {
#include "c_types.h"
#include "user_interface.h"
}

struct IPAddress {
  uint8_t o[4] = {0, 0, 0, 0};
  IPAddress() = default;
  IPAddress(uint8_t a, uint8_t b, uint8_t c, uint8_t d) : o{a, b, c, d} {}
  explicit IPAddress(uint32_t raw) {
    o[0] = (uint8_t)(raw & 0xFFu);
    o[1] = (uint8_t)((raw >> 8) & 0xFFu);
    o[2] = (uint8_t)((raw >> 16) & 0xFFu);
    o[3] = (uint8_t)((raw >> 24) & 0xFFu);
  }
  uint32_t raw() const {
    return (uint32_t)o[0] | ((uint32_t)o[1] << 8) | ((uint32_t)o[2] << 16) | ((uint32_t)o[3] << 24);
  }
  String toString() const {
    char b[20];
    snprintf(b, sizeof(b), "%u.%u.%u.%u", o[0], o[1], o[2], o[3]);
    return String(b);
  }
  uint8_t operator[](int i) const { return o[i & 3]; }
};

enum WiFiMode_t { WIFI_OFF = 0, WIFI_STA = 1, WIFI_AP = 2, WIFI_AP_STA = 3 };
enum wl_status_t {
  WL_IDLE_STATUS = 0,
  WL_NO_SSID_AVAIL = 1,
  WL_SCAN_COMPLETED = 2,
  WL_CONNECTED = 3,
  WL_CONNECT_FAILED = 4,
  WL_CONNECTION_LOST = 5,
  WL_DISCONNECTED = 6
};
enum { ENC_TYPE_NONE = 7, WIFI_SCAN_RUNNING = -1, WIFI_SCAN_FAILED = -2 };
#define WIFI_NONE_SLEEP 0

namespace nonos_wifi_detail {
struct ScanEntry {
  char ssid[33];
  int8_t rssi;
  uint8_t auth;
};
static ScanEntry g_scan[12];
static int g_scan_count = 0;
static bool g_scan_busy = false;

static void ICACHE_FLASH_ATTR onScanDone(void* arg, STATUS status) {
  g_scan_busy = false;
  g_scan_count = 0;
  if (status != OK || !arg) return;
  struct bss_info* b = (struct bss_info*)arg;
  while (b && g_scan_count < 12) {
    size_t n = b->ssid_len;
    if (n > 32) n = 32;
    memcpy(g_scan[g_scan_count].ssid, b->ssid, n);
    g_scan[g_scan_count].ssid[n] = '\0';
    g_scan[g_scan_count].rssi = b->rssi;
    g_scan[g_scan_count].auth = (b->authmode == AUTH_OPEN) ? ENC_TYPE_NONE : (uint8_t)b->authmode;
    ++g_scan_count;
    b = STAILQ_NEXT(b, next);
  }
}
} // namespace nonos_wifi_detail

struct NonosWiFi {
  void mode(WiFiMode_t m) {
    uint8_t op = NULL_MODE;
    if (m == WIFI_STA) op = STATION_MODE;
    else if (m == WIFI_AP) op = SOFTAP_MODE;
    else if (m == WIFI_AP_STA) op = STATIONAP_MODE;
    wifi_set_opmode_current(op);
  }
  WiFiMode_t getMode() const {
    uint8_t op = wifi_get_opmode();
    if (op == STATION_MODE) return WIFI_STA;
    if (op == SOFTAP_MODE) return WIFI_AP;
    if (op == STATIONAP_MODE) return WIFI_AP_STA;
    return WIFI_OFF;
  }
  void persistent(bool) {}
  void setAutoReconnect(bool en) { wifi_station_set_auto_connect(en ? 1 : 0); }
  void setSleepMode(int mode) {
    wifi_set_sleep_type(mode == WIFI_NONE_SLEEP ? NONE_SLEEP_T : MODEM_SLEEP_T);
  }
  void hostname(const char* h) {
    if (h && *h) wifi_station_set_hostname(const_cast<char*>(h));
  }
  void begin(const char* ssid, const char* pass = nullptr) {
    if (!ssid || !*ssid) return;
    struct station_config cfg;
    memset(&cfg, 0, sizeof(cfg));
    strncpy((char*)cfg.ssid, ssid, sizeof(cfg.ssid) - 1);
    if (pass) strncpy((char*)cfg.password, pass, sizeof(cfg.password) - 1);
    wifi_station_disconnect();
    wifi_station_set_config_current(&cfg);
    wifi_station_connect();
  }
  void disconnect(bool wifioff = false) {
    wifi_station_disconnect();
    if (wifioff) mode(WIFI_OFF);
  }
  void reconnect() {
    wifi_station_disconnect();
    wifi_station_connect();
  }
  bool softAP(const char* ssid, const char* pass = nullptr, int ch = 1, int hidden = 0, int max_conn = 4) {
    if (!ssid || !*ssid) return false;
    struct softap_config cfg;
    memset(&cfg, 0, sizeof(cfg));
    size_t slen = strlen(ssid);
    if (slen > 32) slen = 32;
    memcpy(cfg.ssid, ssid, slen);
    cfg.ssid_len = (uint8)slen;
    if (pass && strlen(pass) >= 8) {
      strncpy((char*)cfg.password, pass, sizeof(cfg.password) - 1);
      cfg.authmode = AUTH_WPA2_PSK;
    } else {
      cfg.authmode = AUTH_OPEN;
    }
    cfg.channel = (uint8)(ch > 0 && ch <= 13 ? ch : 1);
    cfg.ssid_hidden = (uint8)(hidden ? 1 : 0);
    cfg.max_connection = (uint8)(max_conn > 0 && max_conn <= 4 ? max_conn : 4);
    cfg.beacon_interval = 100;
    bool ok = wifi_softap_set_config_current(&cfg);
    if (ok) wifi_softap_dhcps_start();
    return ok;
  }
  bool softAPConfig(const IPAddress& ip, const IPAddress& gw, const IPAddress& mask) {
    wifi_softap_dhcps_stop();
    struct ip_info info;
    info.ip.addr = ip.raw();
    info.gw.addr = gw.raw();
    info.netmask.addr = mask.raw();
    bool ok = wifi_set_ip_info(SOFTAP_IF, &info);
    wifi_softap_dhcps_start();
    return ok;
  }
  bool softAPdisconnect(bool wifioff = false) {
    wifi_softap_dhcps_stop();
    if (wifioff) mode(WIFI_OFF);
    return true;
  }
  wl_status_t status() const {
    uint8_t s = wifi_station_get_connect_status();
    if (s == STATION_GOT_IP) return WL_CONNECTED;
    if (s == STATION_NO_AP_FOUND) return WL_NO_SSID_AVAIL;
    if (s == STATION_WRONG_PASSWORD || s == STATION_CONNECT_FAIL) return WL_CONNECT_FAILED;
    if (s == STATION_CONNECTING) return WL_IDLE_STATUS;
    return WL_DISCONNECTED;
  }
  IPAddress localIP() const {
    struct ip_info info;
    memset(&info, 0, sizeof(info));
    wifi_get_ip_info(STATION_IF, &info);
    return IPAddress((uint32_t)info.ip.addr);
  }
  IPAddress softAPIP() const {
    struct ip_info info;
    memset(&info, 0, sizeof(info));
    wifi_get_ip_info(SOFTAP_IF, &info);
    return IPAddress((uint32_t)info.ip.addr);
  }
  String SSID() const {
    struct station_config cfg;
    memset(&cfg, 0, sizeof(cfg));
    wifi_station_get_config(&cfg);
    char b[33];
    memcpy(b, cfg.ssid, 32);
    b[32] = '\0';
    return String(b);
  }
  String SSID(int i) const {
    return (i >= 0 && i < nonos_wifi_detail::g_scan_count) ? String(nonos_wifi_detail::g_scan[i].ssid) : String();
  }
  int32_t RSSI() const { return (int32_t)wifi_station_get_rssi(); }
  int32_t RSSI(int i) const {
    return (i >= 0 && i < nonos_wifi_detail::g_scan_count) ? (int32_t)nonos_wifi_detail::g_scan[i].rssi : 0;
  }
  uint8_t encryptionType(int i) const {
    return (i >= 0 && i < nonos_wifi_detail::g_scan_count) ? nonos_wifi_detail::g_scan[i].auth : ENC_TYPE_NONE;
  }
  int softAPgetStationNum() const { return (int)wifi_softap_get_station_num(); }
  int scanNetworks(bool async = false, bool show_hidden = false) {
    struct scan_config sc;
    memset(&sc, 0, sizeof(sc));
    sc.show_hidden = show_hidden ? 1 : 0;
    nonos_wifi_detail::g_scan_busy = true;
    nonos_wifi_detail::g_scan_count = 0;
    if (!wifi_station_scan(&sc, nonos_wifi_detail::onScanDone)) {
      nonos_wifi_detail::g_scan_busy = false;
      return WIFI_SCAN_FAILED;
    }
    return async ? WIFI_SCAN_RUNNING : nonos_wifi_detail::g_scan_count;
  }
  int scanComplete() const {
    return nonos_wifi_detail::g_scan_busy ? WIFI_SCAN_RUNNING : nonos_wifi_detail::g_scan_count;
  }
  void scanDelete() { nonos_wifi_detail::g_scan_count = 0; }
};

static NonosWiFi WiFi;
