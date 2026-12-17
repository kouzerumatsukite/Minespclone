#pragma once
#include <Arduino.h>

struct IPAddress {
  uint8_t o[4] = {0, 0, 0, 0};
  IPAddress() = default;
  IPAddress(uint8_t a, uint8_t b, uint8_t c, uint8_t d) : o{a, b, c, d} {}
  String toString() const {
    char b[20];
    snprintf(b, sizeof(b), "%u.%u.%u.%u", o[0], o[1], o[2], o[3]);
    return String(b);
  }
  uint8_t operator[](int i) const { return o[i & 3]; }
};

enum WiFiMode_t { WIFI_OFF = 0, WIFI_STA = 1, WIFI_AP = 2, WIFI_AP_STA = 3 };
enum wl_status_t { WL_IDLE_STATUS = 0, WL_NO_SSID_AVAIL = 1, WL_SCAN_COMPLETED = 2, WL_CONNECTED = 3, WL_CONNECT_FAILED = 4, WL_CONNECTION_LOST = 5, WL_DISCONNECTED = 6 };
enum { WIFI_AUTH_OPEN = 0, ENC_TYPE_NONE = 0, WIFI_SCAN_RUNNING = -1, WIFI_SCAN_FAILED = -2 };

struct Nosdk32WiFi {
  void mode(WiFiMode_t) {}
  WiFiMode_t getMode() const { return WIFI_OFF; }
  void persistent(bool) {}
  void setAutoReconnect(bool) {}
  void setSleep(bool) {}
  void setSleepMode(int) {}
  void setHostname(const char*) {}
  void hostname(const char*) {}
  void begin(const char*, const char* = nullptr) {}
  void disconnect(bool = false, bool = false) {}
  void reconnect() {}
  bool softAP(const char*, const char* = nullptr, int = 1, int = 0, int = 4) { return false; }
  bool softAPConfig(const IPAddress&, const IPAddress&, const IPAddress&) { return false; }
  bool softAPdisconnect(bool = false) { return true; }
  wl_status_t status() const { return WL_DISCONNECTED; }
  IPAddress localIP() const { return IPAddress(); }
  IPAddress softAPIP() const { return IPAddress(); }
  String SSID() const { return String(); }
  String SSID(int) const { return String(); }
  int32_t RSSI() const { return 0; }
  int32_t RSSI(int) const { return 0; }
  uint8_t encryptionType(int) const { return WIFI_AUTH_OPEN; }
  int softAPgetStationNum() const { return 0; }
  int scanNetworks(bool = false, bool = false) { return 0; }
  int scanComplete() const { return 0; }
  void scanDelete() {}
};

static Nosdk32WiFi WiFi;
