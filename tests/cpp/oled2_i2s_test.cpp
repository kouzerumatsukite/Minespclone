// V64ab: OLED grey modes over the ESP8266 I2S transmitter (firmware/minespclone/src/oled/oled_2bit_i2s.h).
// The phase stream (oled_2bit_core.h) is transcoded into 32-bit I2S words and the words are played out the way the
// pins show them (V64ah: espemu's hwtest11 I2S model and a logic capture of a real board agree): each word sends bits
// 31..16 while WS is high, then bits 15..0 while WS is low, most significant bit first, with WS leading the data by
// `lag` slots (1 with the core's TRANS_MSB_SHIFT). WS is SCL, so a frame (SCL low, then SCL high) spans two words.
// A model I2C slave decodes that waveform. It must see exactly the transactions (bytes, START/STOP boundaries) the same
// slave sees on the phase stream itself, with SDA changing only while SCL is low except at START/STOP and at least
// 4 slots away from every SCL edge. Also: the probe check (probeLag), dividers, idle frames, Transport row.
//   g++ -std=gnu++17 -w -O1 -Itests/ui/mock -I. tests/cpp/oled2_i2s_test.cpp -o /tmp/t && /tmp/t
#include <cstdio>
#include <cstdlib>
#include <vector>
#include "../../firmware/minespclone/src/oled/oled_2bit_core.h"
#include "../../firmware/minespclone/src/oled/oled_2bit_i2s.h"
using namespace std;
using namespace oled2; using oled2::i2s::SlotMap;
static int fails = 0;
#define CHECK(c) do { if (!(c)) { ++fails; printf("FAIL line %d: %s\n", __LINE__, #c); } } while (0)

struct Slave {                                          // decodes (sda, scl) samples
  vector<vector<uint8_t>> tx; vector<int> acks;
  int psda = 1, pscl = 1, nbit = 0, violations = 0; uint8_t cur = 0; bool inTx = false;
  void sample(int sda, int scl) {
    if (scl && pscl && psda != sda) {
      if (!sda) { tx.emplace_back(); inTx = true; nbit = 0; cur = 0; } else inTx = false;   // START / STOP
    } else if (!scl && !pscl && 0) {}
    if (scl && !pscl && inTx) {                         // rising edge: a bit
      if (nbit < 8) { cur = (uint8_t)((cur << 1) | sda); ++nbit; }
      else { tx.back().push_back(cur); acks.push_back(sda); nbit = 0; cur = 0; }
    }
    if (!scl && pscl) {}
    psda = sda; pscl = scl;
  }
};
// Play words out slot by slot as the pins do and decode; also check SDA edges stay clear of SCL (= WS) edges.
static void feedWords(Slave& sl, const vector<uint32_t>& words, int lag, int& edgeViol) {
  int lastSda = 1;
  const long n = (long)words.size() * 32;
  for (long t = 0; t < n; ++t) {
    const uint32_t w = words[(size_t)(t / 32)];
    const int sda = (int)((w >> (31 - (t % 32))) & 1U);
    const int scl = ((t + lag) % 32) < 16 ? 1 : 0;      // WS high while the high half-word goes out
    if (sda != lastSda) { const int r = (int)((t + lag) % 16); if (r < 4 || r > 12) ++edgeViol; }
    lastSda = sda;
    sl.sample(sda, scl);
  }
}
int main() {
  srand(3);
  static uint8_t P[MAX_PLANES][1024];
  for (auto& p : P) for (auto& b : p) b = (uint8_t)rand();
  const uint8_t contrast[4] = {255, 128, 64, 32};
  static uint8_t buf[MAX_PLANES * HEAD_CAP + TAIL_CAP];
  SlotMap map; map.setDefault();
  for (int lag = 0; lag <= 1; ++lag)
  for (int order = 0; order <= 1; ++order)
    for (int n = 1; n <= 3; ++n)
      for (int idle = 0; idle <= 1; ++idle) {
        sda_high_bit = (uint8_t)order; tablesInit();
        PlaneStream st; st.nplanes = (uint8_t)n;
        for (int k = 0; k < n; ++k) { st.head[k] = buf + k * HEAD_CAP; st.headLen[k] = buildHead(buf + k * HEAD_CAP, HEAD_CAP, 0x3C, contrast[k], true); }
        st.tail = buf + MAX_PLANES * HEAD_CAP; st.tailLen = buildTail(buf + MAX_PLANES * HEAD_CAP, TAIL_CAP);
        for (int k = 0; k < MAX_PLANES; ++k) st.plane[0][k] = P[k];
        st.begin(false, (uint8_t)n);
        i2s::Transcoder tc; tc.reset(); tc.w.build(map); tc.idle_frames = (uint8_t)idle;
        Slave ref, got; vector<uint32_t> words; uint8_t chunk[64]; size_t c;
        while ((c = st.next(chunk, 64, 0)) != 0) {
          for (size_t i = 0; i < c; ++i) for (int p = 0; p < 4; ++p) {
            const int v = (chunk[i] >> (6 - 2 * p)) & 3;
            ref.sample(order ? (v >> 1) : (v & 1), order ? (v & 1) : (v >> 1));
          }
          for (size_t i = 0; i < c; ++i) { i2s::pushStreamByte(tc, chunk[i], (uint8_t)order); while (tc.avail()) words.push_back(tc.pop()); }
        }
        tc.flushPending(); while (tc.avail()) words.push_back(tc.pop());
        words.push_back(tc.idleWord()); words.push_back(tc.idleWord());   // the last high half goes out with the idle words
        int edgeViol = 0; feedWords(got, words, lag, edgeViol);
        CHECK(ref.tx.size() == (size_t)(2 * n));
        CHECK(got.tx == ref.tx);
        CHECK(got.acks.size() == ref.acks.size());
        for (int a : got.acks) CHECK(a == 0);
        CHECK(edgeViol == 0);
        CHECK(got.psda == 1);
        // one word per SCL cycle: 9 frames per byte plus a few for START/STOP
        size_t bytes = 0; for (auto& t : got.tx) bytes += t.size();
        CHECK(words.size() >= bytes * 9 && words.size() < bytes * 9 + 40 * got.tx.size() + 8);
      }
  // idle word: SDA stays high, SCL clocks, nothing decodes
  { SlotMap m; m.setDefault(); i2s::Transcoder tc; tc.reset(); tc.w.build(m);
    Slave sl; vector<uint32_t> w; for (int i = 0; i < 50; ++i) w.push_back(tc.idleWord()); int ev = 0; feedWords(sl, w, 1, ev);
    CHECK(sl.tx.empty() && ev == 0); }
  // STOP followed by START (high half would need three levels): START moves to the next frame, idle frames in between
  { SlotMap m; m.setDefault(); i2s::Transcoder tc; tc.reset(); tc.w.build(m); tc.idle_frames = 2; vector<uint32_t> w;
    auto ph = [&](int d, int c) { tc.push((uint8_t)d, (uint8_t)c); while (tc.avail()) w.push_back(tc.pop()); };
    ph(1, 1); ph(0, 1); for (int i = 0; i < 8; ++i) { ph(0, 0); ph(0, 0); ph(0, 1); }   // START + 0x00
    ph(0, 0); ph(0, 0); ph(0, 1);                                                            // ack clock
    ph(0, 0); ph(0, 1); ph(1, 1); ph(1, 1); ph(0, 1);                               // STOP, START in one high run
    for (int i = 0; i < 8; ++i) { ph(i ? 1 : 0, 0); ph(1, 0); ph(1, 1); }
    ph(1, 0); ph(0, 0); ph(0, 1); ph(0, 0); ph(0, 1); ph(1, 1); tc.flushPending(); while (tc.avail()) w.push_back(tc.pop());
    w.push_back(tc.idleWord()); w.push_back(tc.idleWord());
    Slave sl; int ev = 0; feedWords(sl, w, 1, ev);
    CHECK(sl.tx.size() == 2 && sl.tx[0].size() == 1 && sl.tx[0][0] == 0x00 && sl.tx[1].size() == 1 && sl.tx[1][0] == 0xFF && ev == 0); }
  // V64ai: the I2C speed row's I2S reading (oled_2bit_core.h i2sSclHzFor) agrees with the dividers the device sets
  for (uint8_t i = 0; i < I2C_CLOCK_COUNT; ++i) CHECK(i2sSclHzFor(i2cClockHz(i)) == i2s::dividersFor(i2cClockHz(i)).sclHz);
  // bus-free idle frames
  CHECK(i2s::idleFramesFor(400000) == 0 && i2s::idleFramesFor(1000000) == 1 && i2s::idleFramesFor(2000000) >= 2);
  // dividers: SCL = 5 MHz / (d1 * d2)
  { i2s::Dividers d = i2s::dividersFor(400000); CHECK((uint32_t)d.d1 * d.d2 == 12 || (uint32_t)d.d1 * d.d2 == 13);
    CHECK(d.sclHz == 5000000UL / ((uint32_t)d.d1 * d.d2));
    d = i2s::dividersFor(2000000); CHECK((uint32_t)d.d1 * d.d2 >= 4);
    d = i2s::dividersFor(1); CHECK(d.sclHz < 100000 && d.d1 <= 63 && d.d2 <= 63); }
  // probe check: synthesize WS / SDA samples (12 per slot) for a repeated word with one bit set, as the pins show it
  for (int lag = 0; lag <= 1; ++lag) {
    auto probe = [&](int bit) {
      vector<uint8_t> s;
      for (long t = 0; t < 3 * 32; ++t) for (int k = 0; k < 12; ++k) {
        const int ws = ((t + lag) % 32) < 16 ? 1 : 0;
        const int sda = (31 - (int)(t % 32)) == bit ? 1 : 0;
        s.push_back((uint8_t)(ws | (sda << 1)));
      }
      return i2s::slotOfPulse(s.data(), (unsigned)s.size());
    };
    const int p0 = probe(0), p1 = probe(1), p16 = probe(16);
    CHECK(i2s::probeLag(p0, p1, p16) == lag);
  }
  CHECK(i2s::probeLag(16, 16, 16) == -1);               // what the pins showed before V64ah (stale FIFO words)
  CHECK(i2s::probeLag(15, 16, 31) == -1);               // bits in the other direction
  { uint8_t none[200] = {}; CHECK(i2s::slotOfPulse(none, 200) == -1); }
  // Transport row: the board's family decides what follows I2C; helpers and texts
  { Settings t = settingsDefault(); char la[16], va[24];
    fast_family = FAM_I2S;
    rowAdjust(R_TRANSPORT, 1, t, true); CHECK(t.transport == T_I2S && transportI2s(t.transport) && !transportAsync(t.transport));
    rowText(R_TRANSPORT, t, true, la, sizeof la, va, sizeof va); CHECK(strcmp(va, "I2S") == 0);
    rowText(R_SPI_CLOCK, t, true, la, sizeof la, va, sizeof va); CHECK(strcmp(va, "n/a") == 0);       // I2S speed = the I2C speed row
    rowText(R_I2C_CLOCK, t, true, la, sizeof la, va, sizeof va); CHECK(strcmp(va, "n/a") != 0);
    rowAdjust(R_TRANSPORT, 1, t, true); CHECK(t.transport == T_I2S_ASYNC && transportAsync(t.transport));
    rowText(R_TRANSPORT, t, true, la, sizeof la, va, sizeof va); CHECK(strcmp(va, "I2S async") == 0);
    rowText(R_BUFFER, t, true, la, sizeof la, va, sizeof va); CHECK(strcmp(va, "n/a") != 0);
    rowAdjust(R_TRANSPORT, 1, t, true); CHECK(t.transport == T_I2C);
    rowAdjust(R_TRANSPORT, -1, t, true); CHECK(t.transport == T_I2S_ASYNC);
    t.transport = T_SPI; rowAdjust(R_TRANSPORT, 1, t, true); CHECK(t.transport == T_I2S_ASYNC);       // V64ai: SPI on the I2S pins is I2S
    fast_family = FAM_SPI; t.transport = T_I2C;
    rowAdjust(R_TRANSPORT, 1, t, true); CHECK(t.transport == T_SPI); rowAdjust(R_TRANSPORT, 1, t, true); CHECK(t.transport == T_SPI_ASYNC);
    rowAdjust(R_TRANSPORT, 1, t, false); CHECK(t.transport == T_SPI_ASYNC);   // V64ai: the I2C pins keep the saved choice
    Settings c = settingsDefault(); c.transport = T_COUNT; settingsClamp(c); CHECK(c.transport == T_I2C);
    c.transport = T_I2S_ASYNC; settingsClamp(c); CHECK(c.transport == T_I2S_ASYNC); }
  printf(fails ? "oled2_i2s_test: %d FAILED\n" : "oled2_i2s_test: all passed\n", fails);
  return fails ? 1 : 0;
}
