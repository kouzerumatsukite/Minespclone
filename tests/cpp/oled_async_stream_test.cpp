// g++ -std=gnu++17 -I examples/oled_2bit_test tests/cpp/oled_async_stream_test.cpp -o /tmp/t && /tmp/t
#include "oled_async_stream.h"
#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>
using namespace std;
struct Slave {
  int psda = 1, pscl = 1; bool in = false; int bits = 0; unsigned cur = 0;
  vector<vector<uint8_t>> tx; vector<int> acks; int violations = 0;
  void phase(int sda, int scl) {
    if (scl && pscl && sda != psda) { if (!sda) { in = true; bits = 0; cur = 0; tx.emplace_back(); } else in = false; }
    else if (sda != psda && scl && !pscl) ++violations;
    else if (sda != psda && !scl && pscl) ++violations;
    if (!pscl && scl && in) { if (bits < 8) { cur = (cur << 1) | sda; ++bits; } else { tx.back().push_back((uint8_t)cur); acks.push_back(sda); bits = 0; cur = 0; } }
    psda = sda; pscl = scl;
  }
  void feed(const uint8_t* b, size_t n) {
    for (size_t i = 0; i < n; ++i) for (int p = 0; p < 4; ++p) {
      const int v = (b[i] >> (6 - 2 * p)) & 3;
      phase(OLED_PHASE_SDA_BIT ? (v >> 1) : (v & 1), OLED_PHASE_SDA_BIT ? (v & 1) : (v >> 1));
    }
  }
};
struct Sink { uint8_t* d; size_t n; };
static void sinkCb(void* c, const uint8_t* b, size_t n) { Sink* s = (Sink*)c; memcpy(s->d + s->n, b, n); s->n += n; }

int main() {
  srand(3); oledNibbleInit();
  uint8_t head[256], tail[16]; Sink hs{head, 0}, ts{tail, 0};
  OledPhaseWriter w; w.fn = sinkCb; w.ctx = &hs;
  const uint8_t cmds[] = {0xA8, 0x3F, 0x81, 0xCF, 0x20, 0x00, 0x21, 0, 127, 0x22, 0, 7};
  w.start(); w.byte(0x78); w.byte(0x00); for (uint8_t c : cmds) w.byte(c); w.stop();
  w.start(); w.byte(0x78); w.byte(0x40); w.flush();
  OledPhaseWriter t; t.fn = sinkCb; t.ctx = &ts; t.stop(); t.flush();
  uint8_t col[128]; for (auto& c : col) c = (uint8_t)rand();

  OledAsyncStream st; st.begin(head, (uint16_t)hs.n, col, tail, (uint16_t)ts.n);
  Slave s; uint8_t chunk[64]; size_t total = 0, chunks = 0, mx = 0;
  for (size_t n; (n = st.next(chunk, 63)) != 0;) { assert(n <= 63); s.feed(chunk, n); total += n; ++chunks; if (n > mx) mx = n; }
  assert(s.tx.size() == 2);
  assert(s.tx[0].size() == 2 + sizeof(cmds) && s.tx[0][0] == 0x78 && s.tx[0][1] == 0x00);
  for (size_t i = 0; i < sizeof(cmds); ++i) assert(s.tx[0][2 + i] == cmds[i]);
  assert(s.tx[1].size() == 2 + 1024 && s.tx[1][0] == 0x78 && s.tx[1][1] == 0x40);
  for (int i = 0; i < 1024; ++i) assert(s.tx[1][2 + i] == col[i & 127]);
  for (int a : s.acks) assert(a == 0);
  assert(s.violations == 0);
  printf("oled_async_stream_test passed: %zu stream bytes in %zu chunks (max %zu B), head %zu B, tail %zu B\n", total, chunks, mx, hs.n, ts.n);
  printf("at a 10 MHz phase clock: %.2f ms of shifting, %.2f ms with a 30 us chunk period\n", total * 4 / 10000.0, chunks * 0.030);
}
