#pragma once
struct Nosdk32MDNS {
  bool begin(const char*) { return false; }
  void end() {}
  void update() {}
  void addService(const char*, const char*, uint16_t) {}
};
static Nosdk32MDNS MDNS;
