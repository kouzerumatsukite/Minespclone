#pragma once
#include "Arduino.h"
#include "ESP8266WiFi.h"
#include <map>
#include <string>
#include <vector>
#include <functional>
#include <memory>
enum { HTTP_GET = 1, HTTP_POST = 2 };
struct Param { String v; const String& value() const { return v; } };
struct AsyncWebServerResponse { int code = 0; std::string type, body; std::map<std::string, std::string> hdr;
  std::function<size_t(uint8_t*, size_t, size_t)> chunk;   // V63bm: chunked responses (pumped by send)
  void addHeader(const char* k, const char* v) { hdr[k] = v; } };
struct AsyncResponseStream : AsyncWebServerResponse {
  size_t write(const uint8_t* b, size_t n) { body.append((const char*)b, n); return n; }
  size_t print(const char* c) { body += c; return strlen(c); }
  size_t printf(const char* f, ...) { va_list a; va_start(a, f); char b[512]; int n = vsnprintf(b, sizeof b, f, a); va_end(a); body += b; return n > 0 ? n : 0; }
  // V63du: the real stream is a Print, so it has the flash overloads too (platformStreamPrintf / platformFlash)
  size_t print(const __FlashStringHelper* c) { return print((const char*)c); }
  size_t printf_P(PGM_P f, ...) { va_list a; va_start(a, f); char b[512]; int n = vsnprintf(b, sizeof b, f, a); va_end(a); body += b; return n > 0 ? n : 0; }
  void addHeader(const char* k, const char* v) { hdr[k] = v; } };
struct AsyncWebServerRequest {
  std::string url_ = "/"; uint16_t method_ = HTTP_GET; std::string host_ = "192.168.4.1";   // V63cg: Host header
  String host() const { return String(host_.c_str()); }
  const String& url() const { static String u; u = String(url_.c_str()); return u; }
  uint16_t method() const { return method_; }
  std::map<std::string, Param> q; std::map<std::string, std::string> headers;
  int sentCode = 0; std::string sentBody; AsyncWebServerResponse* resp = nullptr; bool authed = true;
  bool hasParam(const char* k, bool = false) const { return q.count(k) > 0; }
  const Param* getParam(const char* k, bool = false) const { return &q.at(k); }
  bool hasHeader(const char* k) const { return headers.count(k) > 0; }
  std::string auth_user, auth_pass;   // V63cj: credentials the handler checked
  bool authenticate(const char* u, const char* p) { auth_user = u; auth_pass = p; return authed; }
  void requestAuthentication() { sentCode = 401; }
  AsyncResponseStream* beginResponseStream(const char* t) { auto* s = new AsyncResponseStream; s->type = t; return s; }
  AsyncWebServerResponse* beginResponse(int c, const char* t, const String& b) { auto* r = new AsyncWebServerResponse; r->code = c; r->type = t; r->body = b.c_str(); return r; }
  AsyncWebServerResponse* beginResponse(int c, const char* t, const char* b) { auto* r = new AsyncWebServerResponse; r->code = c; r->type = t; r->body = b; return r; }
  template<class FS_, class S_> AsyncWebServerResponse* beginResponse(FS_&, const S_&, const char* t, bool) { auto* r = new AsyncWebServerResponse; r->type = t; return r; }
  void send(int c, const char* = nullptr, const char* b = "") { sentCode = c; sentBody = b; }
  void send(int c, const char*, const String& b) { sentCode = c; sentBody = b.c_str(); }
  AsyncWebServerResponse* beginChunkedResponse(const char* t, std::function<size_t(uint8_t*, size_t, size_t)> f) { auto* r = new AsyncWebServerResponse; r->code = 200; r->type = t; r->chunk = f; return r; }
  void send(AsyncWebServerResponse* r) {
    if (r->chunk) { uint8_t b[128]; size_t i = 0; for (;;) { const size_t n = r->chunk(b, sizeof b, i); if (!n) break; r->body.append((const char*)b, n); i += n; } r->chunk = nullptr; }
    sentCode = r->code; sentBody = r->body; resp = r; }
  void send_P(int c, const char*, const char* b) { sentCode = c; sentBody = b; }
};
typedef void (*ArRequestHandlerFunction)(AsyncWebServerRequest*);
struct AsyncWebHandler {
  virtual ~AsyncWebHandler() {}
  virtual bool canHandle(AsyncWebServerRequest*) const { return false; }   // const, as in ESPAsyncWebServer 3.x
  virtual void handleRequest(AsyncWebServerRequest*) {}
  virtual bool isRequestHandlerTrivial() const { return true; }
  virtual void handleBody(AsyncWebServerRequest*, uint8_t*, size_t, size_t, size_t) {}
};
struct AsyncWebServer {
  std::vector<std::string> order; std::map<std::string, std::function<void(AsyncWebServerRequest*)>> routes; bool started = false;
  AsyncWebServer(uint16_t) {}
  template<class F> void on(const char* p, int, F f) { routes[p] = f; order.push_back(p); }
  std::vector<AsyncWebHandler*> handlers;
  void addHandler(AsyncWebHandler* h) { handlers.push_back(h); }
  // Dispatch like the real server: first handler whose canHandle() accepts the request.
  bool dispatch(AsyncWebServerRequest* r) { for (auto* h : handlers) if (h->canHandle(r)) { h->handleRequest(r); return true; } r->sentCode = 404; return false; }
  void begin() { started = true; }
};
enum AwsEventType { WS_EVT_CONNECT, WS_EVT_DISCONNECT, WS_EVT_ERROR, WS_EVT_PONG, WS_EVT_DATA };
struct AwsFrameInfo { uint8_t final = 1; uint64_t index = 0, len = 0; uint8_t opcode = 1; };
#define WS_TEXT 1
struct AsyncWebSocketClient {
  uint32_t id() const { return 1; }
  void text(const char*) {} void text(const String&) {} void text(const char*, size_t) {} void text(const __FlashStringHelper*) {}
  IPAddress remoteIP() const { return IPAddress(); }
  bool canSend() const { return true; }
};
struct AsyncWebSocket : AsyncWebHandler {
  std::vector<std::string> sent; size_t clients = 0;
  AsyncWebSocket(const char*) {}
  template<class F> void onEvent(F) {}
  std::string auth_user, auth_pass;   // V63cj
  void setAuthentication(const char* u, const char* p) { auth_user = u; auth_pass = p; }
  size_t count() const { return clients; }
  void textAll(const char* m) { sent.push_back(m); }
  void textAll(const String& m) { sent.push_back(m.c_str()); }
  void textAll(const __FlashStringHelper* m) { sent.push_back((const char*)m); }
  void cleanupClients(uint16_t = 8) {}
  bool availableForWriteAll() { return true; }
  size_t printfAll(const char*, ...) { return 0; }
};
