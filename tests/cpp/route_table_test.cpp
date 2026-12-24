#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../../firmware/minespclone/src/net/route_table.h"

static int calls = 0;
static void a(AsyncWebServerRequest*) { calls |= 1; }
static void b(AsyncWebServerRequest*) { calls |= 2; }
int main() {
  MscRouteTable t;
  assert(t.n == 0 && t.find("/x", 1) == nullptr);
  assert(!t.add(nullptr, 1, a) && !t.add("/x", 1, nullptr) && !t.add("/x", 0, a));
  assert(t.add("/admin", 1, a));
  assert(t.add("/admin/command", 2, b));
  assert(t.add("/", 1, a));
  assert(t.find("/admin", 1) == a);
  assert(t.find("/admin/", 1) == a);                 // one trailing slash ignored
  assert(t.find("/admin//", 1) == nullptr);
  assert(t.find("/admin/command", 2) == b);
  assert(t.find("/admin/command", 1) == nullptr);    // wrong method
  assert(t.find("/admin/foo", 1) == nullptr);        // no prefix matching
  assert(t.find("/", 1) == a);
  assert(t.find("", 1) == nullptr && t.find(nullptr, 1) == nullptr);
  assert(t.find("/admin", 3) == a);                  // method is a bit mask: GET|POST matches a GET route
  char longUrl[100]; memset(longUrl, 'a', sizeof longUrl - 1); longUrl[0] = '/'; longUrl[99] = 0;
  assert(t.find(longUrl, 1) == nullptr);             // over-long URLs never match (and never overflow)
  for (unsigned i = t.n; i < MSC_MAX_ROUTES; ++i) assert(t.add("/f", 1, a));
  assert(!t.add("/more", 1, a));                     // capacity is fixed: no allocation
  static_assert(sizeof(MscRoute) <= 3 * sizeof(void*), "a route is two pointers plus a padded method word: 12 bytes on ESP8266");
  printf("route table tests passed\n");
  return 0;
}
