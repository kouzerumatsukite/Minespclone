#pragma once
// V63cg host mock: records start/stop and counts processNextRequest() calls.
#include "ESP8266WiFi.h"
enum class DNSReplyCode { NoError = 0, NonExistentDomain = 3 };
struct DNSServer {
  bool running = false; int port = 0; std::string domain; IPAddress ip; long polls = 0; DNSReplyCode err = DNSReplyCode::NonExistentDomain;
  void setErrorReplyCode(DNSReplyCode c) { err = c; }
  bool start(uint16_t p, const char* d, const IPAddress& a) { running = true; port = p; domain = d; ip = a; return true; }
  void stop() { running = false; }
  void processNextRequest() { ++polls; }
};
