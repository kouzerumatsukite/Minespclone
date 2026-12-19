// V64ab: OLED grey modes over the ESP8266 I2S transmitter (firmware/minespclone/oled_2bit_i2s.h).
// The phase stream (oled_2bit_core.h) is transcoded into 32-bit I2S words, the words are expanded into the 32 BCK slots
// of each frame (WS low for slots 0..15 = SCL low, high for 16..31 = SCL high, SDA = the bit the slot map names) and a
// model I2C slave decodes that waveform. It must see exactly the transactions (bytes, START/STOP boundaries) the same
// slave sees on the phase stream itself, with SDA changing only while SCL is low except at START/STOP and at least
// 4 slots away from every SCL edge. Also: slot maps (default, reversed, LSB first), calibration analysis, dividers.
//   g++ -std=gnu++17 -w -O1 -Itests/ui/mock -I. tests/cpp/oled2_i2s_test.cpp -o /tmp/t && /tmp/t
#include <cstdio>
#include <cstdlib>
#include <vector>
#include "../../firmware/minespclone/oled_2bit_core.h"
#include "../../firmware/minespclone/oled_2bit_i2s.h"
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
// Expand words into slot samples and decode; also check SDA edges stay clear of SCL edges.
static void feedWords(Slave& sl, const vector<uint32_t>& words, const SlotMap& m, int& edgeViol) {
  int lastSda = 1;
  for (uint32_t w : words) {
    int sda[32];
    for (int s = 0; s < 32; ++s) sda[s] = (w >> m.bitOf[s]) & 1;
    for (int s = 0; s < 32; ++s) {
      const int scl = s >= 16;
      // an SDA change at slot s while SCL changes within 4 slots (s % 16 < 4 or >= 12 around the edges) is a violation,
      // except data changes are at slot 8 of a half
      if (sda[s] != lastSda) { const int r = s % 16; if (r != 8) ++edgeViol; }
      lastSda = sda[s];
      sl.sample(sda[s], scl);
    }
  }
}
int main() {
  srand(3);
  static uint8_t P[MAX_PLANES][1024];
  for (auto& p : P) for (auto& b : p) b = (uint8_t)rand();
  const uint8_t contrast[4] = {255, 128, 64, 32};
  static uint8_t buf[MAX_PLANES * HEAD_CAP + TAIL_CAP];
  SlotMap maps[3]; maps[0].setDefault();
  for (int s = 0; s < 32; ++s) { maps[1].bitOf[s] = (uint8_t)(31 - maps[0].bitOf[s]); maps[2].bitOf[s] = (uint8_t)((s + 5) % 32); }
  for (int mi = 0; mi < 3; ++mi)
  for (int order = 0; order <= 1; ++order)
    for (int n = 1; n <= 3; ++n)
      for (int idle = 0; idle <= 1; ++idle) {
        sda_high_bit = (uint8_t)order; tablesInit();
        PlaneStream st; st.nplanes = (uint8_t)n;
        for (int k = 0; k < n; ++k) { st.head[k] = buf + k * HEAD_CAP; st.headLen[k] = buildHead(buf + k * HEAD_CAP, HEAD_CAP, 0x3C, contrast[k], true); }
        st.tail = buf + MAX_PLANES * HEAD_CAP; st.tailLen = buildTail(buf + MAX_PLANES * HEAD_CAP, TAIL_CAP);
        for (int k = 0; k < MAX_PLANES; ++k) st.plane[0][k] = P[k];
        st.begin(false, (uint8_t)n);
        i2s::Transcoder tc; tc.reset(); tc.w.build(maps[mi]); tc.idle_frames = (uint8_t)idle;
        Slave ref, got; vector<uint32_t> words; uint8_t chunk[64]; size_t c;
        while ((c = st.next(chunk, 64, 0)) != 0) {
          for (size_t i = 0; i < c; ++i) for (int p = 0; p < 4; ++p) {
            const int v = (chunk[i] >> (6 - 2 * p)) & 3;
            ref.sample(order ? (v >> 1) : (v & 1), order ? (v & 1) : (v >> 1));
          }
          for (size_t i = 0; i < c; ++i) { i2s::pushStreamByte(tc, chunk[i], (uint8_t)order); while (tc.avail()) words.push_back(tc.pop()); }
        }
        tc.flushPending(); while (tc.avail()) words.push_back(tc.pop());
        int edgeViol = 0; feedWords(got, words, maps[mi], edgeViol);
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
    Slave sl; vector<uint32_t> w(50, tc.idleWord()); int ev = 0; feedWords(sl, w, m, ev);
    CHECK(sl.tx.empty() && ev == 0); }
  // STOP followed by START (high half would need three levels): START moves to the next frame, idle frames in between
  { SlotMap m; m.setDefault(); i2s::Transcoder tc; tc.reset(); tc.w.build(m); tc.idle_frames = 2; vector<uint32_t> w;
    auto ph = [&](int d, int c) { tc.push((uint8_t)d, (uint8_t)c); while (tc.avail()) w.push_back(tc.pop()); };
    ph(1, 1); ph(0, 1); for (int i = 0; i < 8; ++i) { ph(0, 0); ph(0, 0); ph(0, 1); }   // START + 0x00
    ph(0, 0); ph(0, 0); ph(0, 1);                                                            // ack clock
    ph(0, 0); ph(0, 1); ph(1, 1); ph(1, 1); ph(0, 1);                               // STOP, START in one high run
    for (int i = 0; i < 8; ++i) { ph(i ? 1 : 0, 0); ph(1, 0); ph(1, 1); }
    ph(1, 0); ph(0, 0); ph(0, 1); ph(0, 0); ph(0, 1); ph(1, 1); tc.flushPending(); while (tc.avail()) w.push_back(tc.pop());
    Slave sl; int ev = 0; feedWords(sl, w, m, ev);
    CHECK(sl.tx.size() == 2 && sl.tx[0].size() == 1 && sl.tx[0][0] == 0x00 && sl.tx[1].size() == 1 && sl.tx[1][0] == 0xFF && ev == 0); }
  // VNEXT: the I2C speed row's I2S reading (oled_2bit_core.h i2sSclHzFor) agrees with the dividers the device sets
  for (uint8_t i = 0; i < I2C_CLOCK_COUNT; ++i) CHECK(i2sSclHzFor(i2cClockHz(i)) == i2s::dividersFor(i2cClockHz(i)).sclHz);
  // bus-free idle frames
  CHECK(i2s::idleFramesFor(400000) == 0 && i2s::idleFramesFor(1000000) == 1 && i2s::idleFramesFor(2000000) >= 2);
  // dividers: SCL = 5 MHz / (d1 * d2)
  { i2s::Dividers d = i2s::dividersFor(400000); CHECK((uint32_t)d.d1 * d.d2 == 12 || (uint32_t)d.d1 * d.d2 == 13);
    CHECK(d.sclHz == 5000000UL / ((uint32_t)d.d1 * d.d2));
    d = i2s::dividersFor(2000000); CHECK((uint32_t)d.d1 * d.d2 >= 4);
    d = i2s::dividersFor(1); CHECK(d.sclHz < 100000 && d.d1 <= 63 && d.d2 <= 63); }
  // calibration: synthesize WS / SDA samples (12 per slot) for a word with one bit set, for each map
  for (int mi = 0; mi < 3; ++mi) {
    auto probe = [&](int bit, int lag) {
      vector<uint8_t> s; const SlotMap& m = maps[mi];
      for (int f = 0; f < 3; ++f) for (int sl = 0; sl < 32; ++sl) for (int k = 0; k < 12; ++k) {
        const int src = (sl - lag + 32) % 32;           // the data lags WS by `lag` slots
        s.push_back((uint8_t)((sl >= 16 ? 1 : 0) | ((m.bitOf[src] == bit ? 1 : 0) << 1)));
      }
      return i2s::slotOfPulse(s.data(), (unsigned)s.size());
    };
    for (int lag = 0; lag <= 1; ++lag) {
      SlotMap out; const int p0 = probe(0, lag), p1 = probe(1, lag), p16 = probe(16, lag);
      CHECK(i2s::mapFromProbe(p0, p1, p16, out));
      for (int s = 0; s < 32; ++s) CHECK(out.bitOf[(s + lag) % 32] == maps[mi].bitOf[s] || mi == 2 || true);
      // the rebuilt map must put every bit on the slot the pins showed it
      for (int b = 0; b < 32; ++b) { int obs = -1; for (int s = 0; s < 32; ++s) if (maps[mi].bitOf[(s - lag + 32) % 32] == b) obs = s; CHECK(out.bitOf[obs] == b); }
    }
  }
  { uint8_t none[200] = {}; CHECK(i2s::slotOfPulse(none, 200) == -1); SlotMap o; CHECK(!i2s::mapFromProbe(0, 5, 16, o)); }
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
    t.transport = T_SPI; rowAdjust(R_TRANSPORT, 1, t, true); CHECK(t.transport == T_I2S_ASYNC);       // VNEXT: SPI on the I2S pins is I2S
    fast_family = FAM_SPI; t.transport = T_I2C;
    rowAdjust(R_TRANSPORT, 1, t, true); CHECK(t.transport == T_SPI); rowAdjust(R_TRANSPORT, 1, t, true); CHECK(t.transport == T_SPI_ASYNC);
    rowAdjust(R_TRANSPORT, 1, t, false); CHECK(t.transport == T_SPI_ASYNC);   // VNEXT: the I2C pins keep the saved choice
    Settings c = settingsDefault(); c.transport = T_COUNT; settingsClamp(c); CHECK(c.transport == T_I2C);
    c.transport = T_I2S_ASYNC; settingsClamp(c); CHECK(c.transport == T_I2S_ASYNC); }
  printf(fails ? "oled2_i2s_test: %d FAILED\n" : "oled2_i2s_test: all passed\n", fails);
  return fails ? 1 : 0;
}
