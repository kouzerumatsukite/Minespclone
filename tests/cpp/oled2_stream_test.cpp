// V63dz: OLED 2-bit core (firmware/minespclone/oled_2bit_core.h). The SPI-FIFO phase stream is decoded back into
// I2C transactions by a model slave, for both line orders (SPI Lines Normal / Swapped):
//   each plane = command transaction [addr, 0x00, (A8 3F), 81 contrast, 20 00, 21 00 7F, 22 00 07] + data transaction
//   [addr, 0x40, the plane's 1024 bytes]; H at CF then L at the dim contrast; looping alternates until requestStop(),
//   which ends after a complete plane; chunks never exceed the 64-byte FIFO; SDA changes only while SCL is low except
//   at START/STOP; every ACK slot is low. Also the 2-bit tone mapping.
//   g++ -std=gnu++17 -w -O1 -Itests/ui/mock -I. tests/cpp/oled2_stream_test.cpp -o /tmp/t && /tmp/t
#include <cstdio>
#include <cstdlib>
#include <vector>
#include "../../firmware/minespclone/oled_2bit_core.h"
using namespace std;
static int fails = 0;
#define CHECK(c) do { if (!(c)) { ++fails; printf("FAIL line %d: %s\n", __LINE__, #c); } } while (0)

struct Slave {
  int psda = 1, pscl = 1; bool in = false; int bits = 0; unsigned cur = 0;
  vector<vector<uint8_t>> tx; vector<int> acks; int violations = 0;
  void phase(int sda, int scl) {
    if (scl && pscl && sda != psda) { if (!sda) { in = true; bits = 0; cur = 0; tx.emplace_back(); } else in = false; }
    else if (sda != psda && scl != pscl) ++violations;          // SDA and SCL changing in the same phase
    if (!pscl && scl && in) { if (bits < 8) { cur = (cur << 1) | sda; ++bits; } else { tx.back().push_back((uint8_t)cur); acks.push_back(sda); bits = 0; cur = 0; } }
    psda = sda; pscl = scl;
  }
  void feed(const uint8_t* b, size_t n) {
    for (size_t i = 0; i < n; ++i) for (int p = 0; p < 4; ++p) {
      const int v = (b[i] >> (6 - 2 * p)) & 3;
      phase(oled2::sda_high_bit ? (v >> 1) : (v & 1), oled2::sda_high_bit ? (v & 1) : (v >> 1));
    }
  }
};

static void checkPlane(const vector<vector<uint8_t>>& tx, size_t i, uint8_t addr8, uint8_t contrast, bool mux, const uint8_t* plane) {
  CHECK(i + 1 < tx.size());
  if (i + 1 >= tx.size()) return;
  vector<uint8_t> want = {addr8, 0x00};
  if (mux) { want.push_back(0xA8); want.push_back(0x3F); }
  for (uint8_t c : {0x81, (int)contrast, 0x20, 0x00, 0x21, 0, 127, 0x22, 0, 7}) want.push_back((uint8_t)c);
  CHECK(tx[i] == want);
  CHECK(tx[i + 1].size() == 2 + 1024 && tx[i + 1][0] == addr8 && tx[i + 1][1] == 0x40);
  if (tx[i + 1].size() == 2 + 1024) CHECK(memcmp(tx[i + 1].data() + 2, plane, 1024) == 0);
}

int main() {
  srand(7);
  static uint8_t H[1024], L[1024];
  for (int i = 0; i < 1024; ++i) { H[i] = (uint8_t)rand(); L[i] = (uint8_t)rand(); }
  for (int order = 1; order >= 0; --order) {
    for (int mux = 0; mux <= 1; ++mux) {
      oled2::sda_high_bit = (uint8_t)order;
      oled2::tablesInit();
      static uint8_t buf[2 * oled2::HEAD_CAP + oled2::TAIL_CAP];
      oled2::PlaneStream st;
      st.head[0] = buf; st.head[1] = buf + oled2::HEAD_CAP; st.tail = buf + 2 * oled2::HEAD_CAP;
      st.headLen[0] = oled2::buildHead(buf, oled2::HEAD_CAP, 0x3C, 0xCF, mux);
      st.headLen[1] = oled2::buildHead(buf + oled2::HEAD_CAP, oled2::HEAD_CAP, 0x3C, 0x68, mux);
      st.tailLen = oled2::buildTail(buf + 2 * oled2::HEAD_CAP, oled2::TAIL_CAP);
      CHECK(st.headLen[0] && st.headLen[1] && st.tailLen);
      st.plane[0] = H; st.plane[1] = L;

      // Blocking pass: exactly H then L.
      { Slave s; st.begin(false, 2); uint8_t chunk[64]; size_t n, total = 0, mx = 0;
        while ((n = st.next(chunk, 64)) != 0) { s.feed(chunk, n); total += n; if (n > mx) mx = n; }
        CHECK(mx <= 64);
        CHECK(s.tx.size() == 4);
        checkPlane(s.tx, 0, 0x78, 0xCF, mux, H);
        checkPlane(s.tx, 2, 0x78, 0x68, mux, L);
        for (int a : s.acks) CHECK(a == 0);
        CHECK(s.violations == 0);
        CHECK(st.planes_done == 2);
        if (order == 1 && mux == 1)
          printf("[OLED2] one plane = %zu stream bytes; at a 2 MHz phase clock %.1f ms (%.0f planes/s), at 8 MHz %.1f ms\n",
                 total / 2, total / 2 * 4 / 2000.0, 2000000.0 / (total / 2 * 4), total / 2 * 4 / 8000.0);
      }
      // Looping: keeps alternating; requestStop() ends after a complete plane.
      { Slave s; st.planes_done = 0; st.begin(true, 0); uint8_t chunk[64]; size_t n; int chunks = 0;
        while ((n = st.next(chunk, 64)) != 0) { s.feed(chunk, n); if (++chunks == 400) st.requestStop(); }
        const size_t planes = s.tx.size() / 2;
        CHECK(s.tx.size() % 2 == 0 && planes >= 3);
        for (size_t p = 0; p < planes; ++p) checkPlane(s.tx, 2 * p, 0x78, (p & 1) ? 0x68 : 0xCF, mux, (p & 1) ? L : H);
        CHECK(st.planes_done == planes);
        CHECK(s.violations == 0 && s.psda == 1 && s.pscl == 1);   // ends on STOP, bus idle
      }
    }
  }
  // Tone -> level: 0 and 255 are solid, the mean level rises with the tone, every level is reachable.
  oled2::sda_high_bit = 1;
  double prev = -1; bool seen[4] = {};
  for (unsigned t = 0; t < 256; t += 5) {
    double sum = 0;
    for (int y = 0; y < 4; ++y) for (int x = 0; x < 4; ++x) { const unsigned lv = oled2::levelOf(t, x, y); seen[lv] = true; sum += lv; }
    CHECK(sum / 16 >= prev); prev = sum / 16;
  }
  for (int y = 0; y < 4; ++y) for (int x = 0; x < 4; ++x) { CHECK(oled2::levelOf(0, x, y) == 0); CHECK(oled2::levelOf(255, x, y) == 3); }
  for (bool b : seen) CHECK(b);
  printf("oled2_stream_test: %s (%d failed)\n", fails ? "FAIL" : "ok", fails);
  return fails ? 1 : 0;
}
