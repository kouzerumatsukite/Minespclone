#pragma once
// Minimal raw-lwIP HTTP + RFC 6455 WebSocket server shim for Minespclone on ESP8266_NONOS_SDK.
// Replaces ESPAsyncWebServer + ESPAsyncTCP with a ~4-slot raw lwIP TCP server that streams
// PROGMEM HTML and LittleFS files in 512 B chunks directly without copying them into DRAM.
#include <Arduino.h>
#include <ESP8266WiFi.h>
#include <FS.h>

extern "C" {
#include "lwip/tcp.h"
#include "lwip/ip_addr.h"
}

enum WebRequestMethod {
  HTTP_GET = 1,
  HTTP_POST = 2,
  HTTP_DELETE = 4,
  HTTP_PUT = 8,
  HTTP_PATCH = 16,
  HTTP_HEAD = 32,
  HTTP_OPTIONS = 64,
  HTTP_ANY = 127
};
enum AwsEventType { WS_EVT_CONNECT, WS_EVT_DISCONNECT, WS_EVT_PONG, WS_EVT_ERROR, WS_EVT_DATA };
enum AwsFrameOpcode { WS_CONTINUATION = 0, WS_TEXT = 1, WS_BINARY = 2 };

struct AwsFrameInfo {
  uint8_t final = 1, opcode = WS_TEXT;
  uint64_t index = 0, len = 0, num = 0;
};

class AsyncWebHeader {
  String name_, val_;
public:
  AsyncWebHeader() = default;
  AsyncWebHeader(const char* n, const char* v) : name_(n ? n : ""), val_(v ? v : "") {}
  String name() const { return name_; }
  String value() const { return val_; }
};

class AsyncWebParameter {
  String name_, val_;
  bool post_ = false;
public:
  AsyncWebParameter() = default;
  AsyncWebParameter(const char* n, const char* v, bool p) : name_(n ? n : ""), val_(v ? v : ""), post_(p) {}
  String name() const { return name_; }
  String value() const { return val_; }
  bool isPost() const { return post_; }
  bool isFile() const { return false; }
};

namespace nonos_http_detail {

// ---- Compact Base64 encoder (for HTTP Basic Auth & WebSocket Sec-WebSocket-Accept) --------
static inline size_t b64Encode(const uint8_t* in, size_t len, char* out, size_t out_cap) {
  static const char T[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
  size_t o = 0;
  for (size_t i = 0; i < len && o + 4 < out_cap; i += 3) {
    uint32_t v = ((uint32_t)in[i] << 16)
               | ((i + 1 < len) ? ((uint32_t)in[i + 1] << 8) : 0u)
               | ((i + 2 < len) ? (uint32_t)in[i + 2] : 0u);
    out[o++] = T[(v >> 18) & 63u];
    out[o++] = T[(v >> 12) & 63u];
    out[o++] = (i + 1 < len) ? T[(v >> 6) & 63u] : '=';
    out[o++] = (i + 2 < len) ? T[v & 63u] : '=';
  }
  if (o < out_cap) out[o] = '\0';
  return o;
}

// ---- Compact SHA-1 (RFC 3174, strictly for RFC 6455 Sec-WebSocket-Accept) -----------------
static inline uint32_t rol32(uint32_t v, unsigned n) { return (v << n) | (v >> (32u - n)); }

static inline void sha1(const uint8_t* data, size_t len, uint8_t out[20]) {
  uint32_t h[5] = {0x67452301u, 0xEFCDAB89u, 0x98BADCFEu, 0x10325476u, 0xC3D2E1F0u};
  const uint64_t bits = (uint64_t)len * 8u;
  const size_t total = ((len + 9u + 63u) / 64u) * 64u;
  for (size_t off = 0; off < total; off += 64u) {
    uint8_t blk[64];
    for (size_t i = 0; i < 64u; ++i) {
      size_t idx = off + i;
      if (idx < len) blk[i] = data[idx];
      else if (idx == len) blk[i] = 0x80u;
      else if (idx >= total - 8u) blk[i] = (uint8_t)(bits >> ((total - 1u - idx) * 8u));
      else blk[i] = 0u;
    }
    uint32_t w[80];
    for (int i = 0; i < 16; ++i) {
      w[i] = ((uint32_t)blk[i * 4] << 24) | ((uint32_t)blk[i * 4 + 1] << 16)
           | ((uint32_t)blk[i * 4 + 2] << 8) | (uint32_t)blk[i * 4 + 3];
    }
    for (int i = 16; i < 80; ++i) w[i] = rol32(w[i - 3] ^ w[i - 8] ^ w[i - 14] ^ w[i - 16], 1);
    uint32_t a = h[0], b = h[1], c = h[2], d = h[3], e = h[4];
    for (int i = 0; i < 80; ++i) {
      uint32_t f, k;
      if (i < 20)      { f = (b & c) | ((~b) & d);          k = 0x5A827999u; }
      else if (i < 40) { f = b ^ c ^ d;                     k = 0x6ED9EBA1u; }
      else if (i < 60) { f = (b & c) | (b & d) | (c & d);   k = 0x8F1BBCDCu; }
      else             { f = b ^ c ^ d;                     k = 0xCA62C1D6u; }
      uint32_t t = rol32(a, 5) + f + e + k + w[i];
      e = d; d = c; c = rol32(b, 30); b = a; a = t;
    }
    h[0] += a; h[1] += b; h[2] += c; h[3] += d; h[4] += e;
  }
  for (int i = 0; i < 5; ++i) {
    out[i * 4 + 0] = (uint8_t)(h[i] >> 24);
    out[i * 4 + 1] = (uint8_t)(h[i] >> 16);
    out[i * 4 + 2] = (uint8_t)(h[i] >> 8);
    out[i * 4 + 3] = (uint8_t)h[i];
  }
}

static inline int hexNib(char c) {
  if (c >= '0' && c <= '9') return c - '0';
  if (c >= 'a' && c <= 'f') return c - 'a' + 10;
  if (c >= 'A' && c <= 'F') return c - 'A' + 10;
  return -1;
}

static inline String urlDecode(const char* s, size_t n) {
  String out;
  out.reserve(n);
  for (size_t i = 0; i < n; ++i) {
    if (s[i] == '+') out += ' ';
    else if (s[i] == '%' && i + 2 < n) {
      int hi = hexNib(s[i + 1]), lo = hexNib(s[i + 2]);
      if (hi >= 0 && lo >= 0) { out += (char)((hi << 4) | lo); i += 2; }
      else out += s[i];
    } else out += s[i];
  }
  return out;
}

static inline const char* statusText(int code) {
  switch (code) {
    case 200: return "OK";
    case 202: return "Accepted";
    case 204: return "No Content";
    case 302: return "Found";
    case 400: return "Bad Request";
    case 401: return "Unauthorized";
    case 403: return "Forbidden";
    case 404: return "Not Found";
    case 409: return "Conflict";
    case 500: return "Internal Server Error";
    default:  return "OK";
  }
}

static inline bool eqNoCase(const char* a, const char* b, size_t n) {
  for (size_t i = 0; i < n; ++i) {
    if (tolower((unsigned char)a[i]) != tolower((unsigned char)b[i])) return false;
  }
  return true;
}

} // namespace nonos_http_detail

// ---- Response types ------------------------------------------------------------------------
class AsyncWebServerResponse {
public:
  enum Kind : uint8_t { K_RAM = 0, K_PROGMEM = 1, K_FILE = 2, K_CHUNKED = 3 };
  Kind kind = K_RAM;
  int code = 200;
  String content_type;
  String extra_headers;
  String ram_body;
  const uint8_t* pgm_ptr = nullptr;
  size_t total_len = 0;
  size_t sent_off = 0;
  bool has_content_len = true;
  File file;
  size_t (*chunk_fn)(void*, uint8_t*, size_t, size_t) = nullptr;
  void (*chunk_dtor)(void*) = nullptr;
  void* chunk_ctx = nullptr;

  virtual ~AsyncWebServerResponse() {
    if (chunk_dtor && chunk_ctx) chunk_dtor(chunk_ctx);
  }
  void addHeader(const String& n, const String& v) {
    extra_headers += n;
    extra_headers += ": ";
    extra_headers += v;
    extra_headers += "\r\n";
  }
  void setContentLength(size_t n) { total_len = n; has_content_len = true; }
};

class AsyncResponseStream : public AsyncWebServerResponse, public Print {
public:
  AsyncResponseStream(const char* ct) {
    kind = K_RAM;
    code = 200;
    content_type = ct ? ct : "text/plain";
  }
  size_t write(uint8_t c) override {
    ram_body += (char)c;
    total_len = ram_body.length();
    return 1;
  }
  size_t write(const uint8_t* p, size_t n) override {
    if (!p || !n) return 0;
    ram_body.reserve(ram_body.length() + n);
    for (size_t i = 0; i < n; ++i) ram_body += (char)p[i];
    total_len = ram_body.length();
    return n;
  }
};

// Forward declarations
class AsyncWebHandler;
class AsyncWebSocket;
class AsyncWebServer;

// ---- WebSocket Client & Server -------------------------------------------------------------
class AsyncWebSocketClient {
public:
  struct tcp_pcb* pcb_ = nullptr;
  uint32_t id_ = 0;
  bool active_ = false;

  uint32_t id() const { return id_; }
  IPAddress remoteIP() const {
    return pcb_ ? IPAddress((uint32_t)pcb_->remote_ip.addr) : IPAddress();
  }
  bool canSend() const { return active_ && pcb_ && tcp_sndbuf(pcb_) >= 64; }
  size_t queueLen() const { return 0; }
  void sendFrame(uint8_t opcode, const uint8_t* data, size_t len) {
    if (!active_ || !pcb_) return;
    uint8_t hdr[4];
    size_t hlen = 2;
    hdr[0] = (uint8_t)(0x80u | (opcode & 0x0Fu));
    if (len < 126u) {
      hdr[1] = (uint8_t)len;
    } else if (len <= 65535u) {
      hdr[1] = 126u;
      hdr[2] = (uint8_t)(len >> 8);
      hdr[3] = (uint8_t)(len & 0xFFu);
      hlen = 4;
    } else {
      return;
    }
    if (tcp_sndbuf(pcb_) < hlen + len) return;
    if (tcp_write(pcb_, hdr, (u16_t)hlen, TCP_WRITE_FLAG_COPY) == ERR_OK) {
      if (len) tcp_write(pcb_, data, (u16_t)len, TCP_WRITE_FLAG_COPY);
      tcp_output(pcb_);
    }
  }
  void text(const char* s) { if (s) sendFrame(WS_TEXT, (const uint8_t*)s, strlen(s)); }
  void text(const char* s, size_t n) { if (s) sendFrame(WS_TEXT, (const uint8_t*)s, n); }
  void text(const String& s) { sendFrame(WS_TEXT, (const uint8_t*)s.c_str(), s.length()); }
  void binary(const uint8_t* p, size_t n) { if (p) sendFrame(WS_BINARY, p, n); }
  void close(uint16_t = 1000, const char* = nullptr) {
    if (!active_ || !pcb_) return;
    sendFrame(0x8u, nullptr, 0);
    active_ = false;
  }
};

class AsyncWebSocket {
public:
  using EventFn = void (*)(AsyncWebSocket*, AsyncWebSocketClient*, AwsEventType, void*, uint8_t*, size_t);
  static constexpr int MAX_CLIENTS = 3;
  String path_;
  String auth_user_, auth_pass_;
  EventFn cb_ = nullptr;
  AsyncWebSocketClient clients_[MAX_CLIENTS];
  uint32_t next_id_ = 1;

  explicit AsyncWebSocket(const char* path) : path_(path ? path : "/ws") {}
  void onEvent(EventFn fn) { cb_ = fn; }
  void cleanupClients(uint16_t = 4) {}
  size_t count() const {
    size_t n = 0;
    for (int i = 0; i < MAX_CLIENTS; ++i) if (clients_[i].active_) ++n;
    return n;
  }
  void textAll(const char* s) {
    if (!s) return;
    size_t len = strlen(s);
    for (int i = 0; i < MAX_CLIENTS; ++i) if (clients_[i].active_) clients_[i].text(s, len);
  }
  void textAll(const char* s, size_t n) {
    if (!s) return;
    for (int i = 0; i < MAX_CLIENTS; ++i) if (clients_[i].active_) clients_[i].text(s, n);
  }
  void textAll(const String& s) { textAll(s.c_str(), s.length()); }
  void binaryAll(const uint8_t* p, size_t n) {
    if (!p) return;
    for (int i = 0; i < MAX_CLIENTS; ++i) if (clients_[i].active_) clients_[i].binary(p, n);
  }
  void closeAll(uint16_t code = 1000, const char* msg = nullptr) {
    for (int i = 0; i < MAX_CLIENTS; ++i) if (clients_[i].active_) clients_[i].close(code, msg);
  }
  void setAuthentication(const char* u, const char* p) {
    auth_user_ = u ? u : "";
    auth_pass_ = p ? p : "";
  }
  bool availableForWriteAll() const {
    for (int i = 0; i < MAX_CLIENTS; ++i) if (clients_[i].active_ && !clients_[i].canSend()) return false;
    return true;
  }
  AsyncWebSocketClient* allocClient(struct tcp_pcb* pcb) {
    for (int i = 0; i < MAX_CLIENTS; ++i) {
      if (!clients_[i].active_) {
        clients_[i].pcb_ = pcb;
        clients_[i].id_ = next_id_++;
        clients_[i].active_ = true;
        return &clients_[i];
      }
    }
    return nullptr;
  }
  void releaseClient(AsyncWebSocketClient* c) {
    if (!c || !c->active_) return;
    c->active_ = false;
    if (cb_) cb_(this, c, WS_EVT_DISCONNECT, nullptr, nullptr, 0);
    c->pcb_ = nullptr;
  }
};

// ---- HTTP Request --------------------------------------------------------------------------
class AsyncWebServerRequest {
public:
  static constexpr int MAX_PARAMS = 6;
  static constexpr int MAX_HEADERS = 4;
  WebRequestMethod method_ = HTTP_GET;
  String url_;
  String host_;
  String auth_hdr_;
  String ws_key_;
  bool ws_upgrade_ = false;
  AsyncWebParameter params_[MAX_PARAMS];
  int param_count_ = 0;
  AsyncWebHeader headers_[MAX_HEADERS];
  int header_count_ = 0;
  AsyncWebServerResponse* pending_resp_ = nullptr;

  void reset() {
    method_ = HTTP_GET;
    url_ = "";
    host_ = "";
    auth_hdr_ = "";
    ws_key_ = "";
    ws_upgrade_ = false;
    param_count_ = 0;
    header_count_ = 0;
    delete pending_resp_;
    pending_resp_ = nullptr;
  }
  void addParam(const String& k, const String& v, bool post) {
    if (param_count_ < MAX_PARAMS) params_[param_count_++] = AsyncWebParameter(k.c_str(), v.c_str(), post);
  }
  void addHeaderParsed(const char* k, const char* v) {
    if (header_count_ < MAX_HEADERS) headers_[header_count_++] = AsyncWebHeader(k, v);
  }
  void parseQueryStr(const char* q, size_t n, bool post) {
    size_t i = 0;
    while (i < n && param_count_ < MAX_PARAMS) {
      size_t amp = i;
      while (amp < n && q[amp] != '&') ++amp;
      size_t eq = i;
      while (eq < amp && q[eq] != '=') ++eq;
      String k = nonos_http_detail::urlDecode(q + i, eq - i);
      String v = (eq < amp) ? nonos_http_detail::urlDecode(q + eq + 1, amp - eq - 1) : String();
      if (k.length()) addParam(k, v, post);
      i = amp + 1;
    }
  }

  WebRequestMethod method() const { return method_; }
  String url() const { return url_; }
  String host() const { return host_; }

  bool hasParam(const char* name, bool post = false) const { return getParam(name, post) != nullptr; }
  bool hasParam(const String& name, bool post = false) const { return getParam(name.c_str(), post) != nullptr; }
  const AsyncWebParameter* getParam(const char* name, bool post = false) const {
    if (!name) return nullptr;
    for (int i = 0; i < param_count_; ++i) {
      if (params_[i].isPost() == post && params_[i].name() == name) return &params_[i];
    }
    return nullptr;
  }
  const AsyncWebParameter* getParam(const String& name, bool post = false) const { return getParam(name.c_str(), post); }

  bool hasHeader(const char* name) const { return getHeader(name) != nullptr; }
  const AsyncWebHeader* getHeader(const char* name) const {
    if (!name) return nullptr;
    size_t n = strlen(name);
    for (int i = 0; i < header_count_; ++i) {
      if (headers_[i].name().length() == n && nonos_http_detail::eqNoCase(headers_[i].name().c_str(), name, n)) {
        return &headers_[i];
      }
    }
    return nullptr;
  }

  bool authenticate(const char* user, const char* pass) const {
    if (!user || !*user) return true;
    if (!auth_hdr_.startsWith("Basic ")) return false;
    char raw[96], enc[140];
    int n = snprintf(raw, sizeof(raw), "%s:%s", user, pass ? pass : "");
    if (n <= 0 || (size_t)n >= sizeof(raw)) return false;
    nonos_http_detail::b64Encode((const uint8_t*)raw, (size_t)n, enc, sizeof(enc));
    return strcmp(auth_hdr_.c_str() + 6, enc) == 0;
  }
  void requestAuthentication(const char* realm = nullptr) {
    auto* r = beginResponse(401, "text/plain", "Unauthorized");
    String hdr("Basic realm=\"");
    hdr += (realm && *realm) ? realm : "Minespclone";
    hdr += "\"";
    r->addHeader("WWW-Authenticate", hdr);
    send(r);
  }

  void send(AsyncWebServerResponse* resp) {
    delete pending_resp_;
    pending_resp_ = resp;
  }
  void send(int code, const String& ct = String(), const String& body = String()) {
    send(beginResponse(code, ct.length() ? ct.c_str() : "text/plain", body));
  }
  void send_P(int code, const char* ct, const char* pgm_str) {
    send(beginResponse_P(code, ct, pgm_str));
  }
  void send_P(int code, const char* ct, const uint8_t* pgm_buf, size_t len) {
    send(beginResponse_P(code, ct, pgm_buf, len));
  }
  void redirect(const char* loc) {
    auto* r = beginResponse(302, "text/plain", "");
    r->addHeader("Location", loc ? loc : "/");
    send(r);
  }
  void redirect(const String& loc) { redirect(loc.c_str()); }

  AsyncWebServerResponse* beginResponse(int code, const char* ct = "", const String& body = String()) {
    auto* r = new AsyncWebServerResponse();
    r->kind = AsyncWebServerResponse::K_RAM;
    r->code = code;
    r->content_type = (ct && *ct) ? ct : "text/plain";
    r->ram_body = body;
    r->total_len = body.length();
    return r;
  }
  AsyncWebServerResponse* beginResponse(FS& fs, const String& path, const String& ct = String(), bool download = false) {
    auto* r = new AsyncWebServerResponse();
    r->file = fs.open(path, "r");
    if (!r->file) {
      r->kind = AsyncWebServerResponse::K_RAM;
      r->code = 404;
      r->content_type = "text/plain";
      r->ram_body = "Not Found";
      r->total_len = 9;
      return r;
    }
    r->kind = AsyncWebServerResponse::K_FILE;
    r->code = 200;
    r->content_type = ct.length() ? ct : "application/octet-stream";
    r->total_len = r->file.size();
    if (download) {
      int sl = path.lastIndexOf('/');
      String fn = (sl >= 0) ? path.substring((size_t)(sl + 1)) : path;
      r->addHeader("Content-Disposition", String("attachment; filename=\"") + fn + "\"");
    }
    return r;
  }
  AsyncWebServerResponse* beginResponse_P(int code, const char* ct, const uint8_t* buf, size_t len) {
    auto* r = new AsyncWebServerResponse();
    r->kind = AsyncWebServerResponse::K_PROGMEM;
    r->code = code;
    r->content_type = (ct && *ct) ? ct : "text/html";
    r->pgm_ptr = buf;
    r->total_len = len;
    return r;
  }
  AsyncWebServerResponse* beginResponse_P(int code, const char* ct, const char* str) {
    return beginResponse_P(code, ct, (const uint8_t*)str, str ? strlen_P(str) : 0u);
  }
  template <typename ChunkFn>
  AsyncWebServerResponse* beginChunkedResponse(const char* ct, ChunkFn fn) {
    auto* r = new AsyncWebServerResponse();
    r->kind = AsyncWebServerResponse::K_CHUNKED;
    r->code = 200;
    r->content_type = (ct && *ct) ? ct : "application/octet-stream";
    r->has_content_len = false;
    ChunkFn* box = new ChunkFn(fn);
    r->chunk_ctx = box;
    r->chunk_fn = [](void* ctx, uint8_t* buf, size_t maxLen, size_t idx) -> size_t {
      return (*static_cast<ChunkFn*>(ctx))(buf, maxLen, idx);
    };
    r->chunk_dtor = [](void* ctx) { delete static_cast<ChunkFn*>(ctx); };
    return r;
  }
  AsyncResponseStream* beginResponseStream(const char* ct, size_t = 0) {
    return new AsyncResponseStream(ct);
  }
};

class AsyncWebHandler {
public:
  virtual ~AsyncWebHandler() = default;
  virtual bool canHandle(AsyncWebServerRequest*) const { return false; }
  virtual void handleRequest(AsyncWebServerRequest*) {}
  virtual bool isRequestHandlerTrivial() const { return true; }
  virtual void handleBody(AsyncWebServerRequest*, uint8_t*, size_t, size_t, size_t) {}
};

// ---- Raw lwIP AsyncWebServer ---------------------------------------------------------------
class AsyncWebServer {
  static constexpr int MAX_CONNS = 4;
  static constexpr int MAX_HANDLERS = 4;
  static constexpr size_t HDR_BUF_CAP = 512;

  struct Conn {
    AsyncWebServer* srv = nullptr;
    struct tcp_pcb* pcb = nullptr;
    AsyncWebSocketClient* ws_client = nullptr;
    AsyncWebHandler* active_handler = nullptr;
    AsyncWebServerRequest req;
    bool in_use = false;
    bool hdr_done = false;
    bool headers_sent = false;
    size_t hdr_len = 0;
    size_t content_len = 0;
    size_t body_rx = 0;
    char hdr_buf[HDR_BUF_CAP];
    String post_body;

    void reset() {
      in_use = false;
      pcb = nullptr;
      ws_client = nullptr;
      active_handler = nullptr;
      hdr_done = false;
      headers_sent = false;
      hdr_len = 0;
      content_len = 0;
      body_rx = 0;
      post_body = "";
      req.reset();
    }
  };

  uint16_t port_ = 80;
  struct tcp_pcb* listen_pcb_ = nullptr;
  AsyncWebSocket* ws_ = nullptr;
  AsyncWebHandler* handlers_[MAX_HANDLERS] = {};
  int handler_count_ = 0;
  void (*not_found_cb_)(AsyncWebServerRequest*) = nullptr;
  Conn* conns_[MAX_CONNS] = {};

  static void closeConn(Conn* c) {
    if (!c || !c->in_use) return;
    AsyncWebServer* srv = c->srv;
    if (c->ws_client && srv && srv->ws_) {
      srv->ws_->releaseClient(c->ws_client);
      c->ws_client = nullptr;
    }
    if (c->pcb) {
      struct tcp_pcb* p = c->pcb;
      c->pcb = nullptr;
      tcp_arg(p, nullptr);
      tcp_recv(p, nullptr);
      tcp_sent(p, nullptr);
      tcp_err(p, nullptr);
      if (tcp_close(p) != ERR_OK) tcp_abort(p);
    }
    c->reset();
    if (srv) {
      for (int i = 0; i < MAX_CONNS; ++i) {
        if (srv->conns_[i] == c) { srv->conns_[i] = nullptr; break; }
      }
    }
    delete c;
  }

  static void pumpResponse(Conn* c) {
    if (!c || !c->in_use || !c->pcb || !c->req.pending_resp_) return;
    AsyncWebServerResponse* r = c->req.pending_resp_;
    if (!c->headers_sent) {
      char hdr[320];
      int n;
      if (r->has_content_len) {
        n = snprintf(hdr, sizeof(hdr),
                     "HTTP/1.1 %d %s\r\nContent-Type: %s\r\nContent-Length: %u\r\nConnection: close\r\n%s\r\n",
                     r->code, nonos_http_detail::statusText(r->code),
                     r->content_type.c_str(), (unsigned)r->total_len, r->extra_headers.c_str());
      } else {
        n = snprintf(hdr, sizeof(hdr),
                     "HTTP/1.1 %d %s\r\nContent-Type: %s\r\nConnection: close\r\n%s\r\n",
                     r->code, nonos_http_detail::statusText(r->code),
                     r->content_type.c_str(), r->extra_headers.c_str());
      }
      if (n <= 0 || tcp_sndbuf(c->pcb) < (u16_t)n) return;
      if (tcp_write(c->pcb, hdr, (u16_t)n, TCP_WRITE_FLAG_COPY) != ERR_OK) return;
      c->headers_sent = true;
    }

    uint8_t chunk[512];
    while (c->pcb) {
      u16_t avail = tcp_sndbuf(c->pcb);
      if (avail < 64) break;
      size_t want = avail < sizeof(chunk) ? (size_t)avail : sizeof(chunk);
      size_t got = 0;

      if (r->kind == AsyncWebServerResponse::K_RAM) {
        if (r->sent_off >= r->total_len) { tcp_output(c->pcb); closeConn(c); return; }
        size_t rem = r->total_len - r->sent_off;
        got = rem < want ? rem : want;
        memcpy(chunk, r->ram_body.c_str() + r->sent_off, got);
      } else if (r->kind == AsyncWebServerResponse::K_PROGMEM) {
        if (r->sent_off >= r->total_len) { tcp_output(c->pcb); closeConn(c); return; }
        size_t rem = r->total_len - r->sent_off;
        got = rem < want ? rem : want;
        memcpy_P(chunk, r->pgm_ptr + r->sent_off, got);
      } else if (r->kind == AsyncWebServerResponse::K_FILE) {
        if (r->sent_off >= r->total_len) { tcp_output(c->pcb); closeConn(c); return; }
        got = r->file.read(chunk, want);
        if (got == 0) { tcp_output(c->pcb); closeConn(c); return; }
      } else if (r->kind == AsyncWebServerResponse::K_CHUNKED && r->chunk_fn) {
        got = r->chunk_fn(r->chunk_ctx, chunk, want, r->sent_off);
        if (got == 0) { tcp_output(c->pcb); closeConn(c); return; }
      } else {
        tcp_output(c->pcb);
        closeConn(c);
        return;
      }

      if (tcp_write(c->pcb, chunk, (u16_t)got, TCP_WRITE_FLAG_COPY) != ERR_OK) break;
      r->sent_off += got;
      if (r->has_content_len && r->sent_off >= r->total_len) {
        tcp_output(c->pcb);
        closeConn(c);
        return;
      }
    }
    if (c->pcb) tcp_output(c->pcb);
  }

  static void handleWsData(Conn* c, const uint8_t* data, size_t len) {
    if (!c->ws_client || !c->srv || !c->srv->ws_) return;
    size_t pos = 0;
    while (pos + 2 <= len) {
      uint8_t b0 = data[pos], b1 = data[pos + 1];
      uint8_t op = b0 & 0x0Fu;
      bool masked = (b1 & 0x80u) != 0;
      size_t plen = b1 & 0x7Fu;
      size_t off = pos + 2;
      if (plen == 126u) {
        if (off + 2 > len) break;
        plen = ((size_t)data[off] << 8) | data[off + 1];
        off += 2;
      } else if (plen == 127u) {
        break; // >64 KiB single WS frames unused by controller
      }
      uint8_t mask[4] = {0, 0, 0, 0};
      if (masked) {
        if (off + 4 > len) break;
        memcpy(mask, data + off, 4);
        off += 4;
      }
      if (off + plen > len) break;
      if (op == 0x8u) { closeConn(c); return; }
      if (op == 0x9u) { c->ws_client->sendFrame(0xAu, nullptr, 0); pos = off + plen; continue; }
      if (op == WS_TEXT || op == WS_BINARY) {
        uint8_t tmp[256];
        size_t copy_n = plen < sizeof(tmp) ? plen : sizeof(tmp);
        for (size_t i = 0; i < copy_n; ++i) tmp[i] = masked ? (data[off + i] ^ mask[i & 3u]) : data[off + i];
        AwsFrameInfo info;
        info.final = (b0 & 0x80u) ? 1 : 0;
        info.opcode = op;
        info.index = 0;
        info.len = copy_n;
        if (c->srv->ws_->cb_) c->srv->ws_->cb_(c->srv->ws_, c->ws_client, WS_EVT_DATA, &info, tmp, copy_n);
      }
      pos = off + plen;
    }
  }

  static void finishHttpRequest(Conn* c) {
    if (c->req.method_ == HTTP_POST && c->post_body.length()) {
      c->req.parseQueryStr(c->post_body.c_str(), c->post_body.length(), true);
    }
    if (c->active_handler) {
      c->active_handler->handleRequest(&c->req);
    } else if (c->srv->not_found_cb_) {
      c->srv->not_found_cb_(&c->req);
    } else {
      c->req.send(404, "text/plain", "Not Found");
    }
    if (!c->req.pending_resp_) {
      closeConn(c);
      return;
    }
    pumpResponse(c);
  }

  static bool parseHttpHeaders(Conn* c) {
    char* b = c->hdr_buf;
    char* crlf = strstr(b, "\r\n");
    if (!crlf) return false;
    *crlf = '\0';
    // Request line: METHOD SP URI SP HTTP/1.x
    char* sp1 = strchr(b, ' ');
    if (!sp1) return false;
    *sp1 = '\0';
    if (strcmp(b, "GET") == 0) c->req.method_ = HTTP_GET;
    else if (strcmp(b, "POST") == 0) c->req.method_ = HTTP_POST;
    else if (strcmp(b, "DELETE") == 0) c->req.method_ = HTTP_DELETE;
    else if (strcmp(b, "PUT") == 0) c->req.method_ = HTTP_PUT;
    else if (strcmp(b, "HEAD") == 0) c->req.method_ = HTTP_HEAD;
    else c->req.method_ = HTTP_GET;

    char* uri = sp1 + 1;
    char* sp2 = strchr(uri, ' ');
    if (sp2) *sp2 = '\0';
    char* qm = strchr(uri, '?');
    if (qm) {
      *qm = '\0';
      c->req.parseQueryStr(qm + 1, strlen(qm + 1), false);
    }
    c->req.url_ = uri;

    // Header lines
    char* line = crlf + 2;
    while (*line) {
      char* eol = strstr(line, "\r\n");
      if (!eol) break;
      *eol = '\0';
      if (*line == '\0') break;
      char* col = strchr(line, ':');
      if (col) {
        *col = '\0';
        char* val = col + 1;
        while (*val == ' ' || *val == '\t') ++val;
        size_t klen = strlen(line);
        if (klen == 4 && nonos_http_detail::eqNoCase(line, "Host", 4)) c->req.host_ = val;
        else if (klen == 13 && nonos_http_detail::eqNoCase(line, "Authorization", 13)) c->req.auth_hdr_ = val;
        else if (klen == 14 && nonos_http_detail::eqNoCase(line, "Content-Length", 14)) c->content_len = (size_t)atol(val);
        else if (klen == 7 && nonos_http_detail::eqNoCase(line, "Upgrade", 7) && nonos_http_detail::eqNoCase(val, "websocket", 9)) c->req.ws_upgrade_ = true;
        else if (klen == 17 && nonos_http_detail::eqNoCase(line, "Sec-WebSocket-Key", 17)) c->req.ws_key_ = val;
        c->req.addHeaderParsed(line, val);
      }
      line = eol + 2;
    }
    return true;
  }

  static err_t onSent(void* arg, struct tcp_pcb* pcb, u16_t len) {
    (void)pcb; (void)len;
    Conn* c = static_cast<Conn*>(arg);
    if (c && c->in_use && !c->ws_client) pumpResponse(c);
    return ERR_OK;
  }

  static void onErr(void* arg, err_t err) {
    (void)err;
    Conn* c = static_cast<Conn*>(arg);
    if (!c) return;
    c->pcb = nullptr; // lwIP already freed pcb before calling err callback
    closeConn(c);
  }

  static err_t onRecv(void* arg, struct tcp_pcb* pcb, struct pbuf* p, err_t err) {
    Conn* c = static_cast<Conn*>(arg);
    if (!c || !c->in_use) {
      if (p) pbuf_free(p);
      return ERR_OK;
    }
    if (!p || err != ERR_OK) {
      if (p) pbuf_free(p);
      closeConn(c);
      return ERR_OK;
    }

    uint8_t rx[512];
    size_t total = p->tot_len;
    size_t offset = 0;
    while (offset < total && c->in_use) {
      size_t n = total - offset;
      if (n > sizeof(rx)) n = sizeof(rx);
      pbuf_copy_partial(p, rx, (u16_t)n, (u16_t)offset);
      offset += n;

      if (c->ws_client) {
        handleWsData(c, rx, n);
        continue;
      }

      const uint8_t* body_ptr = rx;
      size_t body_n = n;
      if (!c->hdr_done) {
        size_t copy_n = n;
        if (c->hdr_len + copy_n >= HDR_BUF_CAP) copy_n = HDR_BUF_CAP - 1 - c->hdr_len;
        if (copy_n) {
          memcpy(c->hdr_buf + c->hdr_len, rx, copy_n);
          c->hdr_len += copy_n;
          c->hdr_buf[c->hdr_len] = '\0';
        }
        char* sep = strstr(c->hdr_buf, "\r\n\r\n");
        if (!sep) continue;
        size_t hdr_total = (size_t)(sep - c->hdr_buf) + 4u;
        size_t extra = (c->hdr_len > hdr_total) ? (c->hdr_len - hdr_total) : 0u;
        c->hdr_done = true;
        if (!parseHttpHeaders(c)) { closeConn(c); break; }

        // WebSocket upgrade check
        if (c->req.ws_upgrade_ && c->srv->ws_ && c->req.url_ == c->srv->ws_->path_) {
          if (c->srv->ws_->auth_user_.length() &&
              !c->req.authenticate(c->srv->ws_->auth_user_.c_str(), c->srv->ws_->auth_pass_.c_str())) {
            c->req.requestAuthentication();
            pumpResponse(c);
            break;
          }
          AsyncWebSocketClient* wc = c->srv->ws_->allocClient(pcb);
          if (!wc) { closeConn(c); break; }
          char cat[96];
          snprintf(cat, sizeof(cat), "%s258EAFA5-E914-47DA-95CA-C5AB0DC85B11", c->req.ws_key_.c_str());
          uint8_t digest[20];
          char accept_b64[40];
          nonos_http_detail::sha1((const uint8_t*)cat, strlen(cat), digest);
          nonos_http_detail::b64Encode(digest, 20, accept_b64, sizeof(accept_b64));
          char resp[192];
          int rn = snprintf(resp, sizeof(resp),
                            "HTTP/1.1 101 Switching Protocols\r\nUpgrade: websocket\r\nConnection: Upgrade\r\nSec-WebSocket-Accept: %s\r\n\r\n",
                            accept_b64);
          tcp_write(pcb, resp, (u16_t)rn, TCP_WRITE_FLAG_COPY);
          tcp_output(pcb);
          c->ws_client = wc;
          if (c->srv->ws_->cb_) c->srv->ws_->cb_(c->srv->ws_, wc, WS_EVT_CONNECT, nullptr, nullptr, 0);
          continue;
        }

        // Match handler
        for (int i = 0; i < c->srv->handler_count_; ++i) {
          if (c->srv->handlers_[i] && c->srv->handlers_[i]->canHandle(&c->req)) {
            c->active_handler = c->srv->handlers_[i];
            break;
          }
        }
        body_ptr = (const uint8_t*)(c->hdr_buf + hdr_total);
        body_n = extra;
      }

      if (body_n > 0 && c->content_len > 0) {
        if (c->active_handler && !c->active_handler->isRequestHandlerTrivial()) {
          c->active_handler->handleBody(&c->req, const_cast<uint8_t*>(body_ptr), body_n, c->body_rx, c->content_len);
        }
        if (c->post_body.length() < 384u) {
          for (size_t i = 0; i < body_n && c->post_body.length() < 384u; ++i) c->post_body += (char)body_ptr[i];
        }
        c->body_rx += body_n;
      }

      if (c->hdr_done && c->body_rx >= c->content_len) {
        finishHttpRequest(c);
        break;
      }
    }

    tcp_recved(pcb, (u16_t)total);
    pbuf_free(p);
    return ERR_OK;
  }

  static err_t onAccept(void* arg, struct tcp_pcb* newpcb, err_t err) {
    AsyncWebServer* srv = static_cast<AsyncWebServer*>(arg);
    if (err != ERR_OK || !newpcb || !srv) return ERR_VAL;
    int idx = -1;
    for (int i = 0; i < MAX_CONNS; ++i) {
      if (!srv->conns_[i]) { idx = i; break; }
    }
    Conn* slot = (idx >= 0) ? new Conn() : nullptr;
    if (!slot) {
      tcp_abort(newpcb);
      return ERR_ABRT;
    }
    srv->conns_[idx] = slot;
    slot->reset();
    slot->srv = srv;
    slot->pcb = newpcb;
    slot->in_use = true;
    tcp_arg(newpcb, slot);
    tcp_recv(newpcb, onRecv);
    tcp_sent(newpcb, onSent);
    tcp_err(newpcb, onErr);
    return ERR_OK;
  }

public:
  explicit AsyncWebServer(uint16_t port) : port_(port) {}

  void begin() {
    if (listen_pcb_) return;
    struct tcp_pcb* pcb = tcp_new();
    if (!pcb) return;
    if (tcp_bind(pcb, IP_ADDR_ANY, port_) != ERR_OK) {
      tcp_close(pcb);
      return;
    }
    listen_pcb_ = tcp_listen_with_backlog(pcb, MAX_CONNS);
    if (!listen_pcb_) {
      tcp_close(pcb);
      return;
    }
    tcp_arg(listen_pcb_, this);
    tcp_accept(listen_pcb_, onAccept);
  }

  void end() {
    for (int i = 0; i < MAX_CONNS; ++i) if (conns_[i]) closeConn(conns_[i]);
    if (listen_pcb_) {
      tcp_close(listen_pcb_);
      listen_pcb_ = nullptr;
    }
  }

  void addHandler(AsyncWebSocket* ws) { ws_ = ws; }
  void addHandler(AsyncWebHandler* h) {
    if (h && handler_count_ < MAX_HANDLERS) handlers_[handler_count_++] = h;
  }
  template <typename F> void on(const char*, WebRequestMethod, F) {}
  template <typename F, typename U> void on(const char*, WebRequestMethod, F, U) {}
  template <typename F, typename U, typename B> void on(const char*, WebRequestMethod, F, U, B) {}
  void onNotFound(void (*fn)(AsyncWebServerRequest*)) { not_found_cb_ = fn; }
};
