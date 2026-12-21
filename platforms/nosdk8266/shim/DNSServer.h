#pragma once
#include <Arduino.h>
struct IPAddress;
enum class DNSReplyCode : uint8_t { NoError = 0 };
class DNSServer {
public:
  void setErrorReplyCode(DNSReplyCode) {}
  bool start(uint16_t, const String&, const IPAddress&) { return false; }
  void stop() {}
  void processNextRequest() {}
};
