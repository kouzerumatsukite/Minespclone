#pragma once
// V63y: one compact route table behind ONE web handler (see MscRouter in server.h).
// ESPAsyncWebServer allocates a handler object, a URI String and a std::function for every on() call
// (about 140 B of heap each, 11 routes at boot). Here a route is 12 bytes of static RAM, and the path text
// stays in flash. Matching is exact on the URL path (a single trailing '/' is ignored) and on the method.
// Library-independent on purpose, so it can be tested on the host.
#include <stdint.h>
#include <string.h>
#include "../core/platform_flash.h"

class AsyncWebServerRequest;
typedef void (*MscRouteFn)(AsyncWebServerRequest*);

static constexpr unsigned MSC_MAX_ROUTES = 16;   // V63bm: +4 /files routes (op, opstatus, upload, logflush)

struct MscRoute {
  const char* path;   // PGM_P on ESP8266 (use MSC_ROUTE)
  MscRouteFn fn;
  uint16_t method;    // HTTP_GET / HTTP_POST bit(s) of the web library
};

struct MscRouteTable {
  MscRoute r[MSC_MAX_ROUTES];
  uint8_t n = 0;

  bool add(const char* pathPgm, uint16_t method, MscRouteFn fn) {
    if (!pathPgm || !fn || !method || n >= MSC_MAX_ROUTES) return false;
    r[n].path = pathPgm; r[n].fn = fn; r[n].method = method; ++n;
    return true;
  }

  // First route whose method bit and path match; nullptr when none (the caller answers 404).
  MscRouteFn find(const char* url, uint16_t method) const {
    if (!url) return nullptr;
    size_t len = strlen(url);
    if (len > 1 && url[len - 1] == '/') --len;           // "/files/" == "/files"
    char buf[40];
    if (len >= sizeof(buf)) return nullptr;              // no route path is this long
    memcpy(buf, url, len); buf[len] = 0;
    for (uint8_t i = 0; i < n; ++i)
      if ((r[i].method & method) && platformStrcmpP(buf, r[i].path) == 0) return r[i].fn;
    return nullptr;
  }
};

static MscRouteTable msc_routes;
static inline bool mscRoute(const char* pathPgm, uint16_t method, MscRouteFn fn) { return msc_routes.add(pathPgm, method, fn); }
// Path must be a string literal: it is kept in flash on ESP8266.
// Variadic so a lambda body containing commas passes through the preprocessor intact.
#define MSC_ROUTE(path, method, ...) mscRoute(platformFlashP(path), (method), __VA_ARGS__)
