#pragma once
#include <Arduino.h>
#include <ESP8266WiFi.h>
#include <FS.h>

enum WebRequestMethod { HTTP_GET = 1, HTTP_POST = 2, HTTP_DELETE = 4, HTTP_PUT = 8, HTTP_PATCH = 16, HTTP_HEAD = 32, HTTP_OPTIONS = 64, HTTP_ANY = 127 };
enum AwsEventType { WS_EVT_CONNECT, WS_EVT_DISCONNECT, WS_EVT_PONG, WS_EVT_ERROR, WS_EVT_DATA };
enum AwsFrameOpcode { WS_CONTINUATION = 0, WS_TEXT = 1, WS_BINARY = 2 };

struct AwsFrameInfo {
  uint8_t final = 1, opcode = WS_TEXT;
  uint64_t index = 0, len = 0, num = 0;
};

class AsyncWebHeader {
public:
  String name() const { return String(); }
  String value() const { return String(); }
};

class AsyncWebParameter {
public:
  String name() const { return String(); }
  String value() const { return String(); }
  bool isPost() const { return false; }
  bool isFile() const { return false; }
};

class AsyncWebServerResponse {
public:
  virtual ~AsyncWebServerResponse() = default;
  void addHeader(const String&, const String&) {}
  void setContentLength(size_t) {}
};

class AsyncResponseStream : public AsyncWebServerResponse, public Print {
public:
  size_t write(uint8_t) override { return 1; }
  size_t write(const uint8_t*, size_t n) override { return n; }
};

class AsyncWebServerRequest {
public:
  WebRequestMethod method() const { return HTTP_GET; }
  String url() const { return String(); }
  String host() const { return String(); }
  bool hasParam(const char*, bool = false) const { return false; }
  bool hasParam(const String&, bool = false) const { return false; }
  const AsyncWebParameter* getParam(const char*, bool = false) const { return nullptr; }
  const AsyncWebParameter* getParam(const String&, bool = false) const { return nullptr; }
  bool hasHeader(const char*) const { return false; }
  const AsyncWebHeader* getHeader(const char*) const { return nullptr; }
  bool authenticate(const char*, const char*) const { return false; }
  void requestAuthentication(const char* = nullptr) {}
  void send(int, const String& = String(), const String& = String()) {}
  void send(AsyncWebServerResponse*) {}
  void send_P(int, const char*, const char*) {}
  void send_P(int, const char*, const uint8_t*, size_t) {}
  void redirect(const char*) {}
  void redirect(const String&) {}
  AsyncWebServerResponse* beginResponse(int, const char* = "", const String& = String()) { return nullptr; }
  AsyncWebServerResponse* beginResponse(FS&, const String&, const String& = String(), bool = false) { return nullptr; }
  AsyncWebServerResponse* beginResponse_P(int, const char*, const uint8_t*, size_t) { return nullptr; }
  AsyncWebServerResponse* beginResponse_P(int, const char*, const char*) { return nullptr; }
  template <typename F> AsyncWebServerResponse* beginChunkedResponse(const char*, F) { return nullptr; }
  AsyncResponseStream* beginResponseStream(const char*, size_t = 0) { return nullptr; }
};

class AsyncWebSocketClient {
public:
  uint32_t id() const { return 0; }
  IPAddress remoteIP() const { return IPAddress(); }
  bool canSend() const { return false; }
  size_t queueLen() const { return 0; }
  void text(const char*) {}
  void text(const char*, size_t) {}
  void text(const String&) {}
  void binary(const uint8_t*, size_t) {}
  void close(uint16_t = 1000, const char* = nullptr) {}
};

class AsyncWebSocket {
public:
  explicit AsyncWebSocket(const char*) {}
  template <typename F> void onEvent(F) {}
  void cleanupClients(uint16_t = 4) {}
  size_t count() const { return 0; }
  void textAll(const char*) {}
  void textAll(const char*, size_t) {}
  void textAll(const String&) {}
  void binaryAll(const uint8_t*, size_t) {}
  void closeAll(uint16_t = 1000, const char* = nullptr) {}
  void setAuthentication(const char*, const char*) {}
  bool availableForWriteAll() const { return false; }
};

class AsyncWebHandler {
public:
  virtual ~AsyncWebHandler() = default;
  virtual bool canHandle(AsyncWebServerRequest*) const { return false; }
  virtual void handleRequest(AsyncWebServerRequest*) {}
  virtual bool isRequestHandlerTrivial() const { return true; }
  virtual void handleBody(AsyncWebServerRequest*, uint8_t*, size_t, size_t, size_t) {}
};

class AsyncWebServer {
public:
  explicit AsyncWebServer(uint16_t) {}
  void begin() {}
  void end() {}
  void addHandler(AsyncWebSocket*) {}
  void addHandler(AsyncWebHandler*) {}
  template <typename F> void on(const char*, WebRequestMethod, F) {}
  template <typename F, typename U> void on(const char*, WebRequestMethod, F, U) {}
  template <typename F, typename U, typename B> void on(const char*, WebRequestMethod, F, U, B) {}
  template <typename F> void onNotFound(F) {}
};
