// g++ -std=gnu++17 -I examples/oled_2bit_test tests/cpp/oled_phase_test.cpp -o /tmp/oled_phase_test && /tmp/oled_phase_test
// Decodes the phase stream with an independent I2C slave model and checks it reproduces the bytes that were sent.
#include "oled_i2c_phase.h"
#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <vector>
using namespace std;

struct Slave {
  int psda = 1, pscl = 1; bool in = false; int bits = 0; unsigned cur = 0;
  vector<vector<uint8_t>> tx; vector<int> acks; int violations = 0;
  void phase(int sda, int scl) {
    if (scl && pscl && sda != psda) {                       // SDA moved while SCL high: START or STOP
      if (!sda) { in = true; bits = 0; cur = 0; tx.emplace_back(); } else { in = false; }
    } else if (sda != psda && scl && !pscl) ++violations;   // SDA changed in the same phase SCL rose
    else if (sda != psda && !scl && pscl) ++violations;     // SDA changed in the same phase SCL fell
    if (!pscl && scl && in) {                               // SCL rising edge: sample
      if (bits < 8) { cur = (cur << 1) | sda; ++bits; }
      else { tx.back().push_back((uint8_t)cur); acks.push_back(sda); bits = 0; cur = 0; }
    }
    psda = sda; pscl = scl;
  }
};
static void feed(Slave& s, const uint8_t* b, size_t n) {
  for (size_t i = 0; i < n; ++i)
    for (int p = 0; p < 4; ++p) {
      const int v = (b[i] >> (6 - 2 * p)) & 3;
      const int sda = OLED_PHASE_SDA_BIT ? (v >> 1) : (v & 1), scl = OLED_PHASE_SDA_BIT ? (v & 1) : (v >> 1);
      s.phase(sda, scl);
    }
}
static void cb(void* c, const uint8_t* b, size_t n) { feed(*(Slave*)c, b, n); }

int main() {
  srand(7);
  // 1) command transaction + a 1 KB data transaction, chunked at 64 bytes, must decode exactly.
  Slave s; OledPhaseWriter w; w.fn = cb; w.ctx = &s;
  w.idle();
  w.start(); w.byte(0x78); w.byte(0x00); const uint8_t cmds[] = {0xA8, 0x3F, 0x81, 0xCF, 0x20, 0x00};
  for (uint8_t c : cmds) w.byte(c);
  w.stop();
  vector<uint8_t> data(1024); for (auto& d : data) d = (uint8_t)rand();
  w.start(); w.byte(0x78); w.byte(0x40); for (uint8_t d : data) w.byte(d); w.stop(); w.flush();
  assert(s.tx.size() == 2);
  assert(s.tx[0].size() == 2 + sizeof(cmds) && s.tx[0][0] == 0x78 && s.tx[0][1] == 0x00);
  for (size_t i = 0; i < sizeof(cmds); ++i) assert(s.tx[0][2 + i] == cmds[i]);
  assert(s.tx[1].size() == 2 + data.size() && s.tx[1][0] == 0x78 && s.tx[1][1] == 0x40);
  for (size_t i = 0; i < data.size(); ++i) assert(s.tx[1][2 + i] == data[i]);
  for (int a : s.acks) assert(a == 0);                       // master holds SDA low in every ACK slot
  assert(s.violations == 0);
  // 2) random lengths: chunk boundaries (and last-state padding) must never corrupt a transaction.
  for (int t = 0; t < 200; ++t) {
    Slave q; OledPhaseWriter x; x.fn = cb; x.ctx = &q;
    const int len = 1 + rand() % 40; vector<uint8_t> d(len); for (auto& v : d) v = (uint8_t)rand();
    x.start(); x.byte(0x78); for (uint8_t v : d) x.byte(v); x.stop(); x.flush();
    assert(q.tx.size() == 1 && q.tx[0].size() == (size_t)len + 1 && q.violations == 0);
    for (int i = 0; i < len; ++i) assert(q.tx[0][1 + i] == d[i]);
  }
  const unsigned framePhases = 3 + 27 * 2 + 3 + 27 * 1024 + 3;   // start+addr+ctrl+1024 data+stop (approx)
  printf("oled_phase_test passed; 1 KB plane = %u phases (%u FIFO bytes)\n", framePhases, framePhases / 4);
  printf("at 10 MHz phase clock: %.2f ms per plane (I2C bit rate %.2f MHz)\n", framePhases / 10000.0, 10.0 / 3);
  return 0;
}
