#pragma once
// V63cg host mock of the ESP8266 mDNS responder.
#include <string>
#include <vector>
struct MockMDNS {
  bool running = false; std::string name; std::vector<std::string> services; long updates = 0;
  bool begin(const char* n) { running = true; name = n; return true; }
  bool end() { running = false; services.clear(); return true; }
  void addService(const char* s, const char* p, uint16_t) { services.push_back(std::string(s) + "/" + p); }
  bool update() { ++updates; return true; }
};
static MockMDNS MDNS;
