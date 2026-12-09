#pragma once
#include "Arduino.h"
#include <vector>
#include <string>
enum WiFiMode_t { WIFI_OFF = 0, WIFI_STA = 1, WIFI_AP = 2, WIFI_AP_STA = 3 };
enum WiFiSleepType_t { WIFI_NONE_SLEEP = 0, WIFI_LIGHT_SLEEP = 1, WIFI_MODEM_SLEEP = 2 };
enum wl_status_t { WL_IDLE_STATUS = 0, WL_NO_SSID_AVAIL = 1, WL_CONNECTED = 3, WL_CONNECT_FAILED = 4, WL_DISCONNECTED = 6 };
#define ENC_TYPE_NONE 7
#define WIFI_SCAN_RUNNING (-1)
#define WIFI_SCAN_FAILED (-2)
struct IPAddress {
  uint8_t o[4] = {0, 0, 0, 0};
  IPAddress() {}
  IPAddress(uint8_t a, uint8_t b, uint8_t c, uint8_t d) { o[0] = a; o[1] = b; o[2] = c; o[3] = d; }
  String toString() const { char b[20]; snprintf(b, sizeof b, "%u.%u.%u.%u", o[0], o[1], o[2], o[3]); return String(b); }
  operator uint32_t() const { return o[0] | (o[1] << 8) | (o[2] << 16) | ((uint32_t)o[3] << 24); }
  bool operator==(const IPAddress& x) const { return !memcmp(o, x.o, 4); }
  uint8_t operator[](int i) const { return o[i]; }
};
struct MockWiFi {
  WiFiMode_t m = WIFI_OFF; wl_status_t st = WL_DISCONNECTED; int scan = WIFI_SCAN_FAILED;
  std::vector<String> ssids;
  bool mode(WiFiMode_t x) { m = x; return true; }
  WiFiMode_t getMode() { return m; }
  std::string ap_ssid, ap_pass;   // V63ci: last softAP() arguments
  bool softAP(const char* n, const char* p = nullptr, int = 1, int = 0, int = 4) { ap_ssid = n ? n : ""; ap_pass = p ? p : ""; return true; }
  IPAddress softAPIP() { return IPAddress(192, 168, 4, 1); }
  IPAddress localIP() { return st == WL_CONNECTED ? IPAddress(192, 168, 100, 90) : IPAddress(); }
  void setSleepMode(WiFiSleepType_t) {}
  bool setSleep(bool) { return true; }
  bool persistent(bool) { return true; }
  bool disconnect(bool = false) { st = WL_DISCONNECTED; return true; }
  wl_status_t begin(const char* = nullptr, const char* = nullptr) { return st; }
  wl_status_t status() { return st; }
  int scanNetworks(bool = false, bool = false) { scan = (int)ssids.size(); return scan; }
  int scanComplete() { return scan; }
  void scanDelete() { scan = WIFI_SCAN_FAILED; }
  String SSID(int i = -1) { return i >= 0 && i < (int)ssids.size() ? ssids[i] : String(""); }
  int32_t RSSI(int = -1) { return -60; }
  uint8_t encryptionType(int) { return ENC_TYPE_NONE; }
  bool isConnected() { return st == WL_CONNECTED; }
  void setAutoReconnect(bool) {}
  int softAPgetStationNum() { return 0; }
};
static MockWiFi WiFi;
