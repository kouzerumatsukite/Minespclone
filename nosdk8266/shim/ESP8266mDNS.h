#pragma once
#include <Arduino.h>
struct NosdkMDNS {
  bool begin(const char*) { return false; }
  void addService(const char*, const char*, uint16_t) {}
  void update() {}
  void end() {}
};
static NosdkMDNS MDNS;
