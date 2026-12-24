// V63dz/V63ea: OLED grey-mode core (firmware/minespclone/src/oled/oled_2bit_core.h).
// Stream: the SPI-FIFO phase stream is decoded back into I2C transactions by a model slave, for 1..4 planes, both line
// orders, with and without the mux re-write: per plane a command transaction [addr, 0x00, (A8 3F), 81 contrast, 20 00,
// 21 00 7F, 22 00 07] and a data transaction [addr, 0x40, the plane's 1024 bytes], planes in order with their own
// contrast; looping cycles until requestStop(), which ends after a whole plane; double buffering switches sets only
// between full cycles; plane time holds each plane; chunks never exceed the 64-byte FIFO; every ACK low; SDA changes
// only while SCL is low except at START/STOP; a setup command transaction decodes exactly.
// Levels, demos and the HUD settings logic are checked too.
//   g++ -std=gnu++17 -w -O1 -Itests/ui/mock -I. tests/cpp/oled2_stream_test.cpp -o /tmp/t && /tmp/t
#include <cstdio>
#include <cstdlib>
#include <vector>
#include "../../firmware/minespclone/src/oled/oled_2bit_core.h"
using namespace std;
using namespace oled2;
static int fails = 0;
#define CHECK(c) do { if (!(c)) { ++fails; printf("FAIL line %d: %s\n", __LINE__, #c); } } while (0)

// V63em: I2C timing in phases. Collects every START hold (SDA fell with SCL high -> SCL falls), STOP setup (SCL rose
// -> SDA rises with SCL high) and bus-free time (STOP -> next START, both high) seen in a phase stream.
struct Timing {
  int psda = 1, pscl = 1, highSince = 0, n = 0, startAt = -1, stopAt = -1;
  int minHstart = 1 << 30, minSstop = 1 << 30, minFree = 1 << 30, starts = 0, stops = 0;
  bool inStart = false;
  void phase(int sda, int scl) {
    if (scl && !pscl) highSince = n;
    if (scl && pscl && psda && !sda) {                     // START
      ++starts; inStart = true; startAt = n;
      if (stopAt >= 0 && n - stopAt < minFree) minFree = n - stopAt;
    }
    if (inStart && !scl) { if (n - startAt < minHstart) minHstart = n - startAt; inStart = false; }
    if (scl && pscl && !psda && sda) {                     // STOP
      ++stops; stopAt = n;
      if (n - highSince < minSstop) minSstop = n - highSince;
    }
    psda = sda; pscl = scl; ++n;
  }
  void feed(const uint8_t* b, size_t len) {
    for (size_t i = 0; i < len; ++i) for (int p = 0; p < 4; ++p) {
      const int v = (b[i] >> (6 - 2 * p)) & 3;
      phase(sda_high_bit ? (v >> 1) : (v & 1), sda_high_bit ? (v & 1) : (v >> 1));
    }
  }
};
// V63fd: the panel's ACK is modelled: it pulls SDA low (wired-AND) from the SCL fall after a byte's 8th bit until the
// SCL fall after the ACK clock, as a real SSD1306 does. A STOP sent while it still holds SDA low is never seen (the
// V63fb capture: SDA stuck low through every STOP block, transactions running together).
struct Slave {
  int psda = 1, pscl = 1; bool in = false; int bits = 0; unsigned cur = 0; bool pull = false, next_pull = false;
  vector<vector<uint8_t>> tx; vector<int> acks; int violations = 0;
  void phase(int sda, int scl) {
    pull = next_pull;                                    // it reacts one phase after the SCL fall (its hold time)
    if (pscl && !scl) next_pull = in && bits == 8;
    if (pull) sda = 0;
    if (scl && pscl && sda != psda) { if (!sda) { in = true; bits = 0; cur = 0; tx.emplace_back(); } else in = false; }
    else if (sda != psda && scl != pscl) ++violations;
    if (!pscl && scl && in) { if (bits < 8) { cur = (cur << 1) | sda; ++bits; } else { tx.back().push_back((uint8_t)cur); acks.push_back(sda); bits = 0; cur = 0; } }
    psda = sda; pscl = scl;
  }
  void feed(const uint8_t* b, size_t n) {
    for (size_t i = 0; i < n; ++i) for (int p = 0; p < 4; ++p) {
      const int v = (b[i] >> (6 - 2 * p)) & 3;
      phase(sda_high_bit ? (v >> 1) : (v & 1), sda_high_bit ? (v & 1) : (v >> 1));
    }
  }
};
static vector<uint8_t> headBytes(uint8_t addr8, uint8_t contrast, bool mux) {
  vector<uint8_t> w = {addr8, 0x00};
  if (mux) { w.push_back(0xA8); w.push_back(0x3F); }
  for (int c : {0x81, (int)contrast, 0x20, 0x00, 0x21, 0, 127, 0x22, 0, 7}) w.push_back((uint8_t)c);
  return w;
}
static bool planeIs(const vector<vector<uint8_t>>& tx, size_t i, uint8_t contrast, bool mux, const uint8_t* plane) {
  if (i + 1 >= tx.size()) return false;
  if (tx[i] != headBytes(0x78, contrast, mux)) return false;
  if (tx[i + 1].size() != 2 + 1024 || tx[i + 1][0] != 0x78 || tx[i + 1][1] != 0x40) return false;
  return memcmp(tx[i + 1].data() + 2, plane, 1024) == 0;
}

// V63fk: the defaults these tests were written against (V63fj); settingsDefault() is now the owner's tuned setup.
static Settings oldDefaults() {
  Settings s = settingsDefault();
  s.demo = D_BANDS; s.plane_t10 = 0; s.mux_sync = MUX_PULSE; s.precharge1 = 1; s.precharge2 = 15; s.osc = 8; s.vcomh = 3;
  s.mux_low = 2; s.scan_flip = 1; s.write_rev = 0; s.release_page = 8; s.disp_offset = 0; s.start_line = 0;
  s.spi_clock = SPI_CLOCK_DEFAULT;                       // V64ai: the old 10 MHz default (spi_clock now follows i2c_clock)
  return s;
}
int main() {
  srand(7);
  static uint8_t P[2][MAX_PLANES][1024];
  for (auto& s : P) for (auto& p : s) for (auto& b : p) b = (uint8_t)rand();
  const uint8_t contrast[4] = {255, 128, 64, 32};
  static uint8_t buf[MAX_PLANES * HEAD_CAP + TAIL_CAP];
  size_t onePlane = 0;
  for (int order = 1; order >= 0; --order)
    for (int mux = 0; mux <= 1; ++mux)
      for (int n = 1; n <= MAX_PLANES; ++n) {
        sda_high_bit = (uint8_t)order; tablesInit();
        PlaneStream st; st.nplanes = (uint8_t)n;
        for (int k = 0; k < n; ++k) { st.head[k] = buf + k * HEAD_CAP; st.headLen[k] = buildHead(buf + k * HEAD_CAP, HEAD_CAP, 0x3C, contrast[k], mux); CHECK(st.headLen[k]); }
        st.tail = buf + MAX_PLANES * HEAD_CAP; st.tailLen = buildTail(buf + MAX_PLANES * HEAD_CAP, TAIL_CAP); CHECK(st.tailLen);
        for (int s = 0; s < 2; ++s) for (int k = 0; k < MAX_PLANES; ++k) st.plane[s][k] = P[s][k];
        // Blocking pass: exactly planes 0..n-1.
        { Slave sl; st.begin(false, (uint8_t)n); uint8_t chunk[64]; size_t c, total = 0, mx = 0;
          while ((c = st.next(chunk, 64, 0)) != 0) { sl.feed(chunk, c); total += c; if (c > mx) mx = c; }
          CHECK(st.finished && mx <= 64 && sl.tx.size() == (size_t)(2 * n));
          for (int k = 0; k < n; ++k) CHECK(planeIs(sl.tx, 2 * k, contrast[k], mux, P[0][k]));
          for (int a : sl.acks) CHECK(a == 0);
          CHECK(sl.violations == 0 && sl.psda == 1 && sl.pscl == 1);
          if (n == 1 && mux) onePlane = total;
        }
        // Looping with a set swap requested mid-way: set 0 until the cycle ends, then set 1; stop ends on a whole plane.
        { Slave sl; st.set = 0; st.swap_req = false; st.planes_done = 0; st.cycles_done = 0; st.begin(true, 0);
          uint8_t chunk[64]; size_t c; int chunks = 0; uint32_t swapAtPlane = 0;
          while ((c = st.next(chunk, 64, 0)) != 0) {
            sl.feed(chunk, c); ++chunks;
            if (chunks == 150) { st.swap_req = true; swapAtPlane = st.planes_done; }
            if (chunks == 900) st.requestStop();
          }
          const size_t planes = sl.tx.size() / 2;
          CHECK(sl.tx.size() % 2 == 0 && planes == st.planes_done && planes >= 4);
          // planes before the end of the cycle that was running when the swap was asked come from set 0
          const size_t firstSet1 = ((swapAtPlane / n) + 1) * n;
          for (size_t i = 0; i < planes; ++i) CHECK(planeIs(sl.tx, 2 * i, contrast[i % n], mux, P[i < firstSet1 ? 0 : 1][i % n]));
          CHECK(st.set == 1 && !st.swap_req);
          CHECK(sl.violations == 0 && sl.psda == 1 && sl.pscl == 1);
        }
      }
  // Plane time: with hold 1000 "cycles", a plane cannot start before 1000 have passed since the previous one started.
  { sda_high_bit = 1; tablesInit();
    PlaneStream st; st.nplanes = 2;
    for (int k = 0; k < 2; ++k) { st.head[k] = buf + k * HEAD_CAP; st.headLen[k] = buildHead(buf + k * HEAD_CAP, HEAD_CAP, 0x3C, contrast[k], true); }
    st.tail = buf + MAX_PLANES * HEAD_CAP; st.tailLen = buildTail(st.tail == nullptr ? buf : buf + MAX_PLANES * HEAD_CAP, TAIL_CAP);
    st.plane[0][0] = P[0][0]; st.plane[0][1] = P[0][1];
    st.hold_cycles = 1000; st.begin(false, 2);
    uint8_t chunk[64]; uint32_t now = 0; vector<uint32_t> starts; uint32_t lastDone = 0; bool startedPlane = false;
    while (!st.finished) {
      const size_t c = st.next(chunk, 64, now);
      if (c && !startedPlane) { starts.push_back(now); startedPlane = true; }
      if (st.planes_done != lastDone) { lastDone = st.planes_done; startedPlane = false; }
      now += 7;
    }
    CHECK(starts.size() == 2 && starts[1] - starts[0] >= 1000);
  }
  // V63hv: per-plane time. Plane 0 holds 5000, plane 1 2000 (from its own start), looping; hold_cycles is ignored.
  { sda_high_bit = 1; tablesInit();
    PlaneStream st; st.nplanes = 2;
    for (int k = 0; k < 2; ++k) { st.head[k] = buf + k * HEAD_CAP; st.headLen[k] = buildHead(buf + k * HEAD_CAP, HEAD_CAP, 0x3C, contrast[k], true); }
    st.tail = buf + MAX_PLANES * HEAD_CAP; st.tailLen = buildTail(buf + MAX_PLANES * HEAD_CAP, TAIL_CAP);
    st.plane[0][0] = P[0][0]; st.plane[0][1] = P[0][1];
    st.hold_cycles = 100; st.per_plane_time = true; st.hold_k[0] = 5000; st.hold_k[1] = 2000; st.begin(false, 5);
    uint8_t chunk[64]; uint32_t now = 0; vector<uint32_t> starts; uint32_t lastDone = 0; bool startedPlane = false;
    while (!st.finished) {
      const size_t c = st.next(chunk, 64, now);
      if (c && !startedPlane) { starts.push_back(now); startedPlane = true; }
      if (st.planes_done != lastDone) { lastDone = st.planes_done; startedPlane = false; }
      now += 7;
    }
    CHECK(starts.size() == 5);
    bool ok = starts.size() == 5;
    for (size_t i = 1; ok && i < starts.size(); ++i) {
      const uint32_t gap = starts[i] - starts[i - 1], want = (i - 1) % 2 ? 2000 : 5000;
      ok = gap >= want && gap < want + 100;
    }
    CHECK(ok); printf("  per-plane time: plane gaps %u, %u, %u, %u\n", starts[1] - starts[0], starts[2] - starts[1], starts[3] - starts[2], starts[4] - starts[3]);
  }
  // V63ed: mux pulse. Per plane: [addr 00 A8 01] (2 rows), then the head (A8 3F, contrast, addressing), then data;
  // the head does not start until the hold has passed since the pulse was queued.
  for (int order = 1; order >= 0; --order) {
    sda_high_bit = (uint8_t)order; tablesInit();
    PlaneStream st; st.nplanes = 2;
    for (int k = 0; k < 2; ++k) { st.head[k] = buf + k * HEAD_CAP; st.headLen[k] = buildHead(buf + k * HEAD_CAP, HEAD_CAP, 0x3C, contrast[k], true); }
    st.tail = buf + MAX_PLANES * HEAD_CAP; st.tailLen = buildTail(buf + MAX_PLANES * HEAD_CAP, TAIL_CAP);
    st.plane[0][0] = P[0][0]; st.plane[0][1] = P[0][1];
    static uint8_t pre[48]; const uint8_t pulse[2] = {0xA8, 0x01};
    st.pre = pre; st.preLen = buildCommands(pre, sizeof pre, 0x3C, pulse, 2); CHECK(st.preLen > 0 && st.preLen <= 48);
    st.pre_hold_cycles = 500;
    Slave sl; st.begin(false, 2); uint8_t chunk[64]; uint32_t now = 0; vector<uint32_t> waits; uint32_t blockedSince = 0; bool blocked = false;
    while (!st.finished) {
      const size_t c = st.next(chunk, 64, now);
      sl.feed(chunk, c);
      if (!c && !blocked) { blocked = true; blockedSince = now; }
      if (c && blocked) { waits.push_back(now - blockedSince); blocked = false; }
      now += 10;
    }
    CHECK(sl.tx.size() == 6);
    const vector<uint8_t> pulseTx = {0x78, 0x00, 0xA8, 0x01};
    for (int k = 0; k < 2 && sl.tx.size() == 6; ++k) { CHECK(sl.tx[3 * k] == pulseTx); CHECK(planeIs(sl.tx, 3 * k + 1, contrast[k], true, P[0][k])); }
    CHECK(waits.size() >= 2);
    for (uint32_t w : waits) CHECK(w >= 480);              // hold 500 measured from the pulse's last byte (10-step clock)
    CHECK(sl.violations == 0 && sl.psda == 1 && sl.pscl == 1);
  }
  // V63eg: the measured ESP8266 order (high bit of each pair on MISO = SCL) is the default and "Normal".
  { Settings d = oldDefaults(); CHECK(d.sda_swap == 0 && sdaHighBitFor(d) == 0); d.sda_swap = 1; CHECK(sdaHighBitFor(d) == 1); }
  // V63el: every grey session first sends the clean-state list (fade/zoom/scroll off, geometry, timing, display on),
  // then its own D5/D9/DB, in one command transaction that decodes cleanly and fits the 256-byte SPI setup buffer.
  for (int order = 1; order >= 0; --order) {
    sda_high_bit = (uint8_t)order; tablesInit();
    Settings d = oldDefaults(); uint8_t cmds[SESSION_CMDS_MAX];
    const unsigned n = sessionCommands(d, cmds);
    CHECK(n == SSD1306_CLEAN_LEN + 10 && n <= SESSION_CMDS_MAX);
    for (int i = 0; i < 6; ++i) CHECK(cmds[i] == 0xE3);                  // V63em: NOP padding first
    CHECK(cmds[6] == 0x2E && cmds[7] == 0x23 && cmds[8] == 0x00 && cmds[9] == 0xD6 && cmds[10] == 0x00 && cmds[n - 11] == 0xAF);
    uint8_t setup[12]; CHECK(setupCommands(d, setup) == 10 && setup[6] == 0xC8 && setup[7] == 0xD3 && setup[8] == 0 && setup[9] == 0x40);   // V63en/V63ex                          // the clean list's timing = the defaults
    bool sameTiming = false;
    for (unsigned i = 0; i + 5 < SSD1306_CLEAN_LEN; ++i) if (!memcmp(cmds + i, setup, 6)) sameTiming = true;
    CHECK(sameTiming && !memcmp(cmds + SSD1306_CLEAN_LEN, setup, 10));
    static uint8_t sbuf[480]; const uint16_t len = buildCommands(sbuf, sizeof sbuf, 0x3C, cmds, n);
    CHECK(len > 0 && len <= 480);   // V63fa: 4-phase command bits
    Slave sl; sl.feed(sbuf, len);
    CHECK(sl.tx.size() == 1 && sl.violations == 0 && sl.psda == 1 && sl.pscl == 1);
    if (sl.tx.size() == 1) { vector<uint8_t> want = {0x78, 0x00}; want.insert(want.end(), cmds, cmds + n); CHECK(sl.tx[0] == want); }
    d.mux_low = 3; d.precharge1 = 2; const unsigned n2 = sessionCommands(d, cmds); CHECK(n2 == n && cmds[n2 - 7] == 0xF2);
  }
  // V63em: START hold, STOP setup and bus-free time meet the SSD1306 minimums (0.6 / 0.6 / 1.3 us) at every SPI clock,
  // the transactions still decode to the same bytes, and every stream piece fits its buffer.
  for (uint8_t ci = 0; ci < SPI_CLOCK_COUNT; ++ci) {     // V63ff: all 29 clocks, 400 kHz .. 80 MHz
    const uint32_t clk = SPI_CLOCKS[ci]; const double ph = 1e9 / clk;
    phaseTiming(clk); sda_high_bit = 0; tablesInit();
    static uint8_t hb[2][HEAD_CAP], tb[TAIL_CAP], pb[96], sb[480];
    const uint16_t h0 = buildHead(hb[0], HEAD_CAP, 0x3C, 200, true), h1 = buildHead(hb[1], HEAD_CAP, 0x3C, 100, true);
    const uint16_t tl = buildTail(tb, TAIL_CAP);
    const uint8_t pulse[2] = {0xA8, 0x01}; const uint16_t pl = buildCommands(pb, sizeof pb, 0x3C, pulse, 2);
    uint8_t cmds[SESSION_CMDS_MAX]; const unsigned nc = sessionCommands(oldDefaults(), cmds);
    const uint16_t sl = buildCommands(sb, sizeof sb, 0x3C, cmds, nc);
    CHECK(h0 && h1 && tl && pl && sl);                     // nothing overflowed
    PlaneStream st; st.nplanes = 2; st.head[0] = hb[0]; st.head[1] = hb[1]; st.headLen[0] = h0; st.headLen[1] = h1;
    st.tail = tb; st.tailLen = tl; st.plane[0][0] = P[0][0]; st.plane[0][1] = P[0][1];
    st.pre = pb; st.preLen = pl; st.pre_hold_cycles = 0;
    Slave slv; Timing tm; tm.feed(sb, sl); slv.feed(sb, sl);
    st.begin(false, 2); uint8_t chunk[64]; size_t c;
    while ((c = st.next(chunk, 64, 0)) != 0) { slv.feed(chunk, c); tm.feed(chunk, c); }
    CHECK(slv.tx.size() == 7 && slv.violations == 0);     // setup + 2 x (pulse, head, data)
    if (slv.tx.size() == 7) { CHECK(planeIs(slv.tx, 2, 200, true, P[0][0]) && planeIs(slv.tx, 5, 100, true, P[0][1])); }
    CHECK(tm.starts == 7 && tm.stops == 7);
    // V63fb: the START hold is one phase (inside the first byte unit): within 0.6 us up to 1.6 MHz.
    CHECK((tm.minHstart * ph >= 600.0 - 1e-6 || SPI_CLOCKS[ci] > 1600000UL) && tm.minHstart >= 1);
    // STOP setup fits one block up to 40 MHz; at 80 MHz it is capped (25 phases, 0.31 us), the bus-free time never is.
    CHECK((tm.minSstop * ph >= 600.0 - 1e-6 || clk > 40000000UL) && tm.minFree * ph >= 1300.0 - 1e-6);
    if (ci == 0) CHECK(t_hstart == 1 && t_sstop == 1 && t_idle == 1);          // 400 kHz: as before V63em
  }
  phaseTiming(400000UL);

  // V63en: vertical mirror. mirrorPlane moves pixel (x, y) to (x, 63 - y) and undoes itself; a vflip stream sends
  // exactly the mirrored plane; the Beam row toggles C0h/C8h.
  { static uint8_t a[1024], m[1024]; for (int i = 0; i < 1024; ++i) a[i] = (uint8_t)rand();
    memcpy(m, a, 1024); mirrorPlane(m);
    auto px = [](const uint8_t* b, int x, int y) { return (b[(y >> 3) * 128 + x] >> (y & 7)) & 1; };
    bool ok = true;
    for (int y = 0; y < 64; ++y) for (int x = 0; x < 128; ++x) if (px(m, x, 63 - y) != px(a, x, y)) ok = false;
    CHECK(ok);
    for (int i = 0; i < 1024; ++i) if (mirrorByteAt(a, (uint16_t)i) != m[i]) ok = false;
    CHECK(ok);
    mirrorPlane(m); CHECK(!memcmp(m, a, 1024));
    for (int b = 0; b < 256; ++b) { int r = 0; for (int k = 0; k < 8; ++k) r |= ((b >> k) & 1) << (7 - k); if (rev8((uint8_t)b) != r) ok = false; }
    CHECK(ok);
    mirrorPlane(m);                                        // m = the mirrored image again
    sda_high_bit = 0; tablesInit(); phaseTiming(400000UL);
    PlaneStream st; st.nplanes = 1;
    static uint8_t hb1[HEAD_CAP], tb1[TAIL_CAP];
    st.head[0] = hb1; st.headLen[0] = buildHead(hb1, HEAD_CAP, 0x3C, 255, false);
    st.tail = tb1; st.tailLen = buildTail(tb1, TAIL_CAP); st.plane[0][0] = a; st.vflip = true;
    Slave sl; st.begin(false, 1); uint8_t chunk[64]; size_t c;
    while ((c = st.next(chunk, 64, 0)) != 0) sl.feed(chunk, c);
    CHECK(sl.tx.size() == 2 && planeIs(sl.tx, 0, 255, false, m) && sl.violations == 0);
    Settings t = oldDefaults(); CHECK(t.scan_flip == 1); char l6[24], v6[24];
    rowText(R_SCAN, t, true, l6, sizeof l6, v6, sizeof v6); CHECK(strcmp(l6, "Beam") == 0 && strcmp(v6, "Down (C8)") == 0);
    CHECK(rowAdjust(R_SCAN, 1, t, true) == (CH_SETUP | CH_DRAW) && t.scan_flip == 0);
    rowText(R_SCAN, t, true, l6, sizeof l6, v6, sizeof v6); CHECK(strcmp(v6, "Up (C0)") == 0);
    uint8_t sc[10]; CHECK(setupCommands(t, sc) == 10 && sc[6] == 0xC0);   // V63fx: 10 commands (the buffer was 8)
    CHECK(!rowRepeats(R_SCAN) && rowStep(R_VCOMH, 1, t) == R_SCAN && rowStep(R_SCAN, 1, t) == R_OFFSET && rowStep(R_START, 1, t) == R_WORDER && rowStep(R_WORDER, 1, t) == R_RESET);
  }

  // V63ep: the low-mux phase shows each parked COM its own full-mux row. Panel model (datasheet Table 10-2): with C8h,
  // MUX N and start line S, COM k (k < N) shows RAM row (N - 1 - k + S) mod 64; at full mux, RAM row 63 - k.
  // V63eq: the start line is its own transaction, one estimated frame after the low mux (startLineWaitUs).
  { Settings t = oldDefaults();
    for (uint8_t nlow = 2; nlow <= 16; ++nlow) {
      t.mux_low = nlow; t.scan_flip = 1; uint8_t c[2]; CHECK(lowMuxCommands(t, c) == 2 && c[0] == 0xA8 && c[1] == nlow - 1);
      const uint8_t sl = lowStartLine(t); CHECK((sl & 0xC0) == 0x40);
      const int S = sl & 63; bool same = true;
      for (int k = 0; k < nlow; ++k) if (((nlow - 1 - k + S) & 63) != 63 - k) same = false;
      CHECK(same);
    }
    t.mux_low = 16; CHECK(lowStartLine(t) == 0x70);                             // the owner's Mux low 16
    t = oldDefaults(); t.mux_sync = MUX_PARK;                               // ~87 Hz: one frame ~11.5 ms
    t.mux_hold_us = 400; CHECK(startLineWaitUs(t) == 0);                        // too short for the beam to wrap
    t.mux_hold_us = 20000; const uint32_t w = startLineWaitUs(t);
    CHECK(w > 1000000UL / refreshEstimateHz(t) && w < 20000);                   // more than one frame, within the hold
    t.scan_flip = 0; CHECK(startLineWaitUs(t) == 0); t.scan_flip = 1;
    t.mux_sync = MUX_REWRITE; CHECK(startLineWaitUs(t) == 0); t.mux_sync = MUX_PARK;
    t.osc = 4; CHECK(startLineWaitUs(t) == 0 || startLineWaitUs(t) >= 2 * (w - 200) - 2);
    char l7[24], v7[24]; t = oldDefaults(); t.mux_sync = MUX_PARK;
    rowText(R_MUX_HOLD, t, true, l7, sizeof l7, v7, sizeof v7); CHECK(strcmp(v7, "400 us !") == 0);   // flagged: too short
    t.mux_hold_us = 20000; rowText(R_MUX_HOLD, t, true, l7, sizeof l7, v7, sizeof v7); CHECK(strcmp(v7, "20.0 ms") == 0);
    t.scan_flip = 0; t.mux_hold_us = 400; rowText(R_MUX_HOLD, t, true, l7, sizeof l7, v7, sizeof v7); CHECK(strcmp(v7, "400 us") == 0);
    // The stream: pulse, then the start line only after mid_wait, then the head after the hold; and a park keeps a
    // pending start line across blocking sends.
    for (int park = 0; park <= 1; ++park) {
      sda_high_bit = 0; tablesInit(); phaseTiming(400000UL);
      PlaneStream st; st.nplanes = 2;
      static uint8_t hh[2][HEAD_CAP], tt[TAIL_CAP], pp[64], mm[48];
      for (int k = 0; k < 2; ++k) { st.head[k] = hh[k]; st.headLen[k] = buildHead(hh[k], HEAD_CAP, 0x3C, contrast[k], true, 0x40); }
      st.tail = tt; st.tailLen = buildTail(tt, TAIL_CAP); st.plane[0][0] = P[0][0]; st.plane[0][1] = P[0][1];
      const uint8_t lo[2] = {0xA8, 0x01}, sl1[1] = {0x7E};
      st.pre = pp; st.preLen = buildCommands(pp, sizeof pp, 0x3C, lo, 2); st.pre_after = park; st.resetPark();
      st.mid = mm; st.midLen = buildCommands(mm, sizeof mm, 0x3C, sl1, 1); st.mid_wait_cycles = 300; st.pre_hold_cycles = 500;
      Slave sl; uint8_t chunk[64]; uint32_t now = 0; vector<uint32_t> txAt; size_t seen = 0;
      for (int send = 0; send < 2; ++send) {
        st.begin(false, 2);
        while (!st.finished) {
          const size_t c = st.next(chunk, 64, now); sl.feed(chunk, c);
          while (seen < sl.tx.size()) { txAt.push_back(now); ++seen; }
          now += 10;
        }
        now += 100;                                     // "game" time between sends
      }
      const vector<uint8_t> loTx = {0x78, 0x00, 0xA8, 0x01}, slTx = {0x78, 0x00, 0x7E};
      // Pulse: 4 x (low, start line, head, data). Park: 4 x (head, data, low) + a start line before planes 2..4.
      CHECK(sl.tx.size() == (park ? 15u : 16u) && sl.violations == 0);
      bool order = true; uint32_t lastLow = 0;
      for (size_t i = 0; i < sl.tx.size(); ++i) {
        if (sl.tx[i] == loTx) lastLow = txAt[i];
        else if (sl.tx[i] == slTx) { if (txAt[i] - lastLow < 300 || i == 0 || sl.tx[i - 1] != loTx) order = false; }
      }
      CHECK(order);
      int nsl = 0; for (auto& t2 : sl.tx) nsl += t2 == slTx; CHECK(nsl == (park ? 3 : 4));
    }
  }
  { sda_high_bit = 0; tablesInit(); phaseTiming(400000UL);
    static uint8_t hb2[HEAD_CAP]; const uint16_t hl = buildHead(hb2, HEAD_CAP, 0x3C, 77, true, 0x40);
    Slave sl; sl.feed(hb2, hl);
    vector<uint8_t> want = {0x78, 0x00, 0xA8, 0x3F, 0x40, 0x81, 77, 0x20, 0x00, 0x21, 0, 127, 0x22, 0, 7};
    CHECK(hl && sl.tx.size() == 2 && sl.tx[0] == want && sl.violations == 0);
  }

  // V63fl: I2C speed row; V64ai: 16 speeds 100 kHz..3.2 MHz for every transport, 400 kHz default, re-init on change,
  // repeats, each transport's top (I2C 2 MHz, I2S 1.25 MHz, SPI 3.2 MHz = 10 MHz SPI), asked ~ reached when they differ,
  // no SPI clock row.
  { Settings t = settingsDefault(); char la[24], va[24];
    static const char* want[I2C_CLOCK_COUNT] = {"100 kHz", "200 kHz", "300 kHz", "400 kHz", "500 kHz", "600 kHz", "700 kHz", "800 kHz",
                                                "1 MHz", "1.2 MHz", "1.25 MHz", "1.5 MHz", "2 MHz", "2.5 MHz", "3 MHz", "3.2 MHz"};
    CHECK(t.i2c_clock == I2C_CLOCK_DEFAULT && i2cClockHz(t.i2c_clock) == 400000UL);
    CHECK(i2cClockHz(I2C_CLOCK_1250) == 1250000UL && i2cClockHz(I2C_CLOCK_2000) == 2000000UL);
    for (uint8_t i = 0; i < I2C_CLOCK_COUNT; ++i) { t.i2c_clock = i; rowText(R_I2C_CLOCK, t, true, la, sizeof la, va, sizeof va);
      CHECK(strcmp(la, "I2C speed") == 0 && strcmp(va, want[i]) == 0); if (i) CHECK(i2cClockHz(i) > i2cClockHz(i - 1)); }
    t.i2c_clock = 0; CHECK(rowAdjust(R_I2C_CLOCK, -1, t, true) == (CH_RESTART | CH_REINIT) && t.i2c_clock == I2C_CLOCK_2000);   // I2C top
    CHECK(rowAdjust(R_I2C_CLOCK, 1, t, true) == (CH_RESTART | CH_REINIT) && t.i2c_clock == 0);
    CHECK(rowRepeats(R_I2C_CLOCK) && rowStep(R_TRANSPORT, 1, t) == R_I2C_CLOCK && rowStep(R_I2C_CLOCK, 1, t) == R_LINES);
    CHECK(!rowVisible(R_SPI_CLOCK, t));
    t.transport = T_SPI; t.i2c_clock = I2C_CLOCK_DEFAULT; rowText(R_I2C_CLOCK, t, true, la, sizeof la, va, sizeof va);
    CHECK(strcmp(va, "400 kHz") == 0);                   // 1.25 MHz SPI = 401.8 kHz: within 0.5 %
    t.i2c_clock = 0; CHECK(rowAdjust(R_I2C_CLOCK, -1, t, true) == (CH_RESTART | CH_REINIT) && t.i2c_clock == I2C_CLOCK_COUNT - 1);
    CHECK(t.i2c_clock == I2C_CLOCK_3200 && SPI_CLOCKS[t.spi_clock] == 10000000UL);   // the 10 MHz safe ceiling
    rowText(R_I2C_CLOCK, t, true, la, sizeof la, va, sizeof va); CHECK(strcmp(va, "3.2 MHz") == 0);   // 3.214 MHz: within 0.5 %
    t.i2c_clock = I2C_CLOCK_3200 - 1;
    rowText(R_I2C_CLOCK, t, true, la, sizeof la, va, sizeof va); CHECK(strcmp(va, "3M~2.86M") == 0);   // 8.89 MHz SPI
    for (uint32_t hz = 100000; hz <= 40000000; hz += 100000) CHECK(SPI_CLOCKS[spiClockIndexFor(hz)] <= 10000000UL);
    fast_family = FAM_I2S;                               // the I2S pins (the I2S rows below follow the wiring)
    t.transport = T_I2S; t.i2c_clock = I2C_CLOCK_DEFAULT; rowText(R_I2C_CLOCK, t, true, la, sizeof la, va, sizeof va);
    CHECK(strcmp(va, "400k~385k") == 0);                 // 5 MHz / 13
    t.i2c_clock = I2C_CLOCK_1250; rowText(R_I2C_CLOCK, t, true, la, sizeof la, va, sizeof va); CHECK(strcmp(va, "1.25 MHz") == 0);
    CHECK(rowAdjust(R_I2C_CLOCK, 1, t, true) == (CH_RESTART | CH_REINIT) && t.i2c_clock == 0);   // wraps at the I2S top
    // a transport change lowers the speed to what the new transport carries; settingsClamp does the same
    { const uint8_t ff = fast_family; fast_family = FAM_I2S;
      Settings u = settingsDefault(); u.i2c_clock = I2C_CLOCK_2000;
      CHECK(rowAdjust(R_TRANSPORT, 1, u, true) == CH_RESTART && u.transport == T_I2S && u.i2c_clock == I2C_CLOCK_1250);
      CHECK(rowAdjust(R_TRANSPORT, 1, u, true) == CH_RESTART && u.transport == T_I2S_ASYNC && u.i2c_clock == I2C_CLOCK_1250);
      fast_family = FAM_SPI; u = settingsDefault(); u.transport = T_SPI; u.i2c_clock = I2C_CLOCK_3200;
      CHECK(rowAdjust(R_TRANSPORT, 1, u, true) == CH_RESTART && u.transport == T_SPI_ASYNC && u.i2c_clock == I2C_CLOCK_3200);
      CHECK(rowAdjust(R_TRANSPORT, 1, u, true) == CH_RESTART && u.transport == T_I2C && u.i2c_clock == I2C_CLOCK_2000);
      CHECK(u.spi_clock == spiClockIndexFor(2000000UL));
      fast_family = ff; }
    fast_family = FAM_I2S;
    { Settings c = settingsDefault(); c.transport = T_I2S; c.i2c_clock = I2C_CLOCK_COUNT - 1; settingsClamp(c);
      CHECK(c.i2c_clock == I2C_CLOCK_1250 && c.spi_clock == spiClockIndexFor(1250000UL)); }
    CHECK(transportSclHz(T_I2C, 3) == 400000UL && transportSclHz(T_I2S, 3) == 384615UL);
    CHECK(transportSclHz(T_SPI, 3) == 384615UL);         // V64ai: a saved SPI choice runs as I2S on the I2S pins
    fast_family = FAM_SPI;
    CHECK(transportSclHz(T_SPI, 3) == 401785UL && transportSclHz(T_I2S, 3) == 401785UL);
    // V64ai: the saved transport is the choice (force I2C, async), the wiring picks SPI or I2S
    CHECK(transportToBits(T_I2C) == TB_FORCE_I2C && transportToBits(T_SPI) == 0 && transportToBits(T_I2S) == 0);
    CHECK(transportToBits(T_SPI_ASYNC) == TB_ASYNC && transportToBits(T_I2S_ASYNC) == TB_ASYNC);
    CHECK(transportFromBits(TB_FORCE_I2C) == T_I2C && transportFromBits(TB_FORCE_I2C | TB_ASYNC) == T_I2C);
    CHECK(transportFromBits(0) == T_SPI && transportFromBits(TB_ASYNC) == T_SPI_ASYNC);
    fast_family = FAM_I2S; CHECK(transportFromBits(0) == T_I2S && transportFromBits(TB_ASYNC) == T_I2S_ASYNC);
    fast_family = FAM_SPI;
    // V64ai: on the default I2C pins the Transport row shows "I2C only" and keeps the saved fast choice
    { Settings u = settingsDefault(); u.transport = T_SPI_ASYNC; char l4[24], v4[24];
      rowText(R_TRANSPORT, u, false, l4, sizeof l4, v4, sizeof v4); CHECK(strcmp(v4, "I2C only") == 0);
      CHECK(rowAdjust(R_TRANSPORT, 1, u, false) == CH_NONE && u.transport == T_SPI_ASYNC);
      rowText(R_TRANSPORT, u, true, l4, sizeof l4, v4, sizeof v4); CHECK(strcmp(v4, "SPI async") == 0);
      fast_family = FAM_I2S; rowText(R_TRANSPORT, u, true, l4, sizeof l4, v4, sizeof v4); CHECK(strcmp(v4, "I2S async") == 0);
      CHECK(rowAdjust(R_TRANSPORT, 1, u, true) == CH_RESTART && u.transport == T_I2C);   // I2S async -> I2C
      fast_family = FAM_SPI; }
    t.transport = T_I2C;
    // V63fi: changing the bit depth leaves the mask alone, so going back up restores the planes chosen before.
    t.bits = 4; t.show_mask = 0xF8 | 4; rowAdjust(R_BITS, -1, t, true); CHECK(t.bits == 3 && t.show_mask == (0xF8 | 4));
    rowAdjust(R_BITS, -1, t, true); CHECK(t.bits == 2 && t.show_mask == (0xF8 | 4) && showMaskFor(t.show_mask, 2) == 3);
    rowAdjust(R_SHOW, 1, t, true); CHECK(t.show_mask == 0xFD);                // 2 bits: 3 -> 1; bits 2..7 untouched
    rowAdjust(R_BITS, 1, t, true); rowAdjust(R_BITS, 1, t, true); CHECK(t.bits == 4 && showMaskFor(t.show_mask, 4) == 13);   // planes 0, 2, 3
    { Settings b = t; b.i2c_clock = 77; b.show_mask = 0; settingsClamp(b); CHECK(b.i2c_clock == I2C_CLOCK_DEFAULT && showMaskFor(b.show_mask, 4) == 15); }
    static uint8_t a[1024], m[1024]; for (int i = 0; i < 1024; ++i) a[i] = (uint8_t)(rand() | 1);
    memcpy(m, a, 1024); mirrorPlane(m);
    for (uint8_t hp : {(uint8_t)0x03, (uint8_t)0xC0})
      for (int vf = 0; vf <= 1; ++vf) {
        bool ok = true;
        for (uint16_t i = 0; i < 1024; ++i) {
          const uint8_t full = vf ? m[i] : a[i];
          if (planeByte(a, i, vf, true, hp) != full) ok = false;
          const uint16_t src = vf ? (uint16_t)(((7 - (i >> 7)) << 7) | (i & 127)) : i;
          const bool hud = (hp >> (src >> 7)) & 1;
          if (planeByte(a, i, vf, false, hp) != (hud ? full : 0)) ok = false;
        }
        CHECK(ok);
      }
    // V63fx: planes 1..3 holding only the game pages (HUD pages read from plane 0) send exactly what full planes send.
    { static uint8_t F[MAX_PLANES][1024], S[MAX_PLANES][GAME_PLANE_BYTES];
      for (uint8_t hp : {(uint8_t)0x03, (uint8_t)0xC0}) {
        const uint8_t lo = (hp & 1) ? 2 : 0;
        for (int k = 0; k < MAX_PLANES; ++k) for (int i = 0; i < 1024; ++i) F[k][i] = (uint8_t)rand();
        for (int k = 1; k < MAX_PLANES; ++k) for (int pg = 0; pg < 8; ++pg) if ((hp >> pg) & 1) memcpy(F[k] + pg * 128, F[0] + pg * 128, 128);
        for (int k = 1; k < MAX_PLANES; ++k) memcpy(S[k], F[k] + lo * 128, GAME_PLANE_BYTES);
        for (int vf = 0; vf <= 1; ++vf)
          for (uint8_t mask : {(uint8_t)15, (uint8_t)5, (uint8_t)2}) {
            PlaneStream full, cut;
            full.vflip = cut.vflip = vf; full.hud_pages = cut.hud_pages = hp; full.show_mask = cut.show_mask = mask;
            for (int k = 0; k < MAX_PLANES; ++k) { full.plane[0][k] = F[k]; cut.plane[0][k] = k ? S[k] : F[0]; }
            cut.sliced = 0x0E; cut.game_lo = lo;
            bool ok = true;
            for (uint8_t k = 0; k < MAX_PLANES; ++k) {
              full.cur = cut.cur = k;
              for (uint16_t i = 0; i < 1024; ++i) if (full.byteAt(i) != cut.byteAt(i)) ok = false;
            }
            CHECK(ok);
          }
      } }
    sda_high_bit = 0; tablesInit(); phaseTiming(400000UL);
    PlaneStream st; st.nplanes = 2; static uint8_t h3[2][HEAD_CAP], t3[TAIL_CAP];
    for (int k = 0; k < 2; ++k) { st.head[k] = h3[k]; st.headLen[k] = buildHead(h3[k], HEAD_CAP, 0x3C, contrast[k], false); }
    st.tail = t3; st.tailLen = buildTail(t3, TAIL_CAP); st.plane[0][0] = a; st.plane[0][1] = a;
    st.show_mask = 2; st.hud_pages = 0xC0;                 // plane 0 hidden, plane 1 shown
    Slave sl; st.begin(false, 2); uint8_t chunk[64]; size_t c;
    while ((c = st.next(chunk, 64, 0)) != 0) sl.feed(chunk, c);
    static uint8_t hid[1024]; memset(hid, 0, 1024); memcpy(hid + 6 * 128, a + 6 * 128, 256);
    CHECK(sl.tx.size() == 4 && planeIs(sl.tx, 0, contrast[0], false, hid) && planeIs(sl.tx, 2, contrast[1], false, a));
  }

  // V63es Park+write. Timing helpers, then the stream: data head (addressing only), plane, unpark (contrast, full mux,
  // start line 0), at least show_cycles, park (A8 01), then the start line and the next data no sooner than the gap.
  { Settings t = oldDefaults(); t.mux_sync = MUX_PARKW;
    const uint32_t frame = 1000000UL / refreshEstimateHz(t);
    CHECK(parkwGapUs(t) > frame && parkwGapUs(t) >= t.mux_hold_us);              // park lands at the frame's end first
    CHECK(parkwShowUs(t) > frame * (t.mux_low + 2) / 64 && parkwShowUs(t) < frame);   // past row N, inside one frame
    t.plane_t10 = 3000; CHECK(parkwShowUs(t) == 30000);                          // Plane time, if longer, sets it
    t.plane_t10 = 0; t.mux_hold_us = 20000; CHECK(parkwGapUs(t) == 20000);
    CHECK(startLineWaitUs(t) == parkwGapUs(t)); char l9[24], v9[24];
    t.mux_hold_us = 400; rowText(R_MUX_HOLD, t, true, l9, sizeof l9, v9, sizeof v9); CHECK(strcmp(v9, "400 us") == 0);   // never "!"
    for (int vf = 0; vf <= 1; ++vf) {
      sda_high_bit = 0; tablesInit(); phaseTiming(400000UL);
      PlaneStream st; st.nplanes = 2;
      static uint8_t dh[2][HEAD_CAP], ub[2][72], tl[TAIL_CAP], pk[64], ml[48];
      for (int k = 0; k < 2; ++k) {
        st.head[k] = dh[k]; st.headLen[k] = buildDataHead(dh[k], HEAD_CAP, 0x3C);
        const uint8_t u[5] = {0x81, contrast[k], 0xA8, 0x3F, 0x40};
        st.unpark[k] = ub[k]; st.unparkLen[k] = buildCommands(ub[k], 72, 0x3C, u, vf ? 5 : 4); CHECK(st.unparkLen[k]);
      }
      st.tail = tl; st.tailLen = buildTail(tl, TAIL_CAP); st.plane[0][0] = P[0][0]; st.plane[0][1] = P[0][1];
      const uint8_t lo[2] = {0xA8, 0x01}, s7[1] = {0x7E};
      st.pre = pk; st.preLen = buildCommands(pk, sizeof pk, 0x3C, lo, 2); st.pre_after = true; st.resetPark();
      st.mid = ml; st.midLen = vf ? buildCommands(ml, sizeof ml, 0x3C, s7, 1) : 0; st.mid_wait_cycles = 600;
      st.pre_hold_cycles = 600; st.show_cycles = 300; st.hold_cycles = 0;
      st.per_plane_time = vf != 0; st.show_k[0] = 300; st.show_k[1] = 900;   // V63hv: with C8h, plane 1 shows longer
      Slave sl; uint8_t chunk[64]; uint32_t now = 0; vector<uint32_t> at; size_t seen = 0;
      st.begin(false, 4);
      while (!st.finished) {
        const size_t c = st.next(chunk, 64, now); sl.feed(chunk, c);
        while (seen < sl.tx.size()) { at.push_back(now); ++seen; }
        now += 10;
      }
      const vector<uint8_t> addrTx = {0x78, 0x00, 0x20, 0x00, 0x21, 0, 127, 0x22, 0, 7}, parkTx = {0x78, 0x00, 0xA8, 0x01},
                            slTx = {0x78, 0x00, 0x7E};
      // per plane: addressing, data, unpark, park; with C8h a start line before planes 2..4
      CHECK(sl.tx.size() == (vf ? 19u : 16u) && sl.violations == 0);
      size_t i = 0; bool ok = true; uint32_t lastPark = 0, unparkAt = 0;
      for (int pl = 0; pl < 4 && ok; ++pl) {
        if (pl) {
          if (vf) { ok = ok && sl.tx[i] == slTx && at[i] - lastPark >= 600; ++i; }
        }
        ok = ok && sl.tx[i] == addrTx && (pl == 0 || at[i] - lastPark >= 600); ++i;
        ok = ok && sl.tx[i].size() == 2 + 1024 && sl.tx[i][1] == 0x40 && !memcmp(sl.tx[i].data() + 2, P[0][pl & 1], 1024); ++i;
        vector<uint8_t> want = {0x78, 0x00, 0x81, contrast[pl & 1], 0xA8, 0x3F}; if (vf) want.push_back(0x40);
        ok = ok && sl.tx[i] == want; unparkAt = at[i]; ++i;
        ok = ok && sl.tx[i] == parkTx && at[i] - unparkAt >= (vf && (pl & 1) ? 900u : 300u); lastPark = at[i]; ++i;
      }
      CHECK(ok);
    }
  }

  // V63et page by page: head commands, then 8 x (page header with 22 p p, that page's 128 bytes), in RAM order 0..7
  // or 7..0; with Park+write the unpark goes before write slot release_page.
  for (int rev = 0; rev <= 1; ++rev)
    for (int rel = 0; rel <= 8; rel += 4) {
      sda_high_bit = 0; tablesInit(); phaseTiming(1000000UL);
      PlaneStream st; st.nplanes = 1; const bool pw = rel < 8;
      static uint8_t hc[HEAD_CAP], tl[TAIL_CAP], phb[8][PAGE_HDR_CAP], ub[72];
      st.head[0] = hc; st.headLen[0] = pw ? 0 : buildHeadCommands(hc, HEAD_CAP, 0x3C, 99, true, 0);
      st.tail = tl; st.tailLen = buildTail(tl, TAIL_CAP); st.plane[0][0] = P[0][0];
      for (uint8_t pg = 0; pg < 8; ++pg) { st.pageHdr[pg] = phb[pg]; st.pageHdrLen[pg] = buildPageHeader(phb[pg], PAGE_HDR_CAP, 0x3C, pg); CHECK(st.pageHdrLen[pg]); }
      st.paged = true; st.page_rev = rev; st.release_page = (uint8_t)rel;
      if (pw) { const uint8_t u[4] = {0x81, 99, 0xA8, 0x3F}; st.unpark[0] = ub; st.unparkLen[0] = buildCommands(ub, sizeof ub, 0x3C, u, 4); st.show_cycles = 0; }
      Slave sl; st.begin(false, 1); uint8_t chunk[64]; size_t c;
      while ((c = st.next(chunk, 64, 0)) != 0) sl.feed(chunk, c);
      CHECK(sl.violations == 0 && sl.psda == 1 && sl.pscl == 1);
      const vector<uint8_t> unTx = {0x78, 0x00, 0x81, 99, 0xA8, 0x3F};
      size_t i = 0; bool ok = sl.tx.size() == 1u + 16u;
      if (ok && !pw) { ok = sl.tx[0] == vector<uint8_t>({0x78, 0x00, 0xA8, 0x3F, 0x81, 99}); ++i; }
      for (int j = 0; j < 8 && ok; ++j) {
        if (pw && j == rel) { ok = sl.tx[i] == unTx; ++i; }
        const uint8_t pg = rev ? (uint8_t)(7 - j) : (uint8_t)j;
        ok = ok && sl.tx[i] == vector<uint8_t>({0x78, 0x00, 0x20, 0x00, 0x21, 0, 127, 0x22, pg, pg}); ++i;
        ok = ok && sl.tx[i].size() == 130 && sl.tx[i][1] == 0x40 && !memcmp(sl.tx[i].data() + 2, P[0][0] + pg * 128, 128); ++i;
      }
      if (ok && pw && rel == 8) { ok = sl.tx[i] == unTx; ++i; }
      CHECK(ok && i == sl.tx.size());
    }
  // V63fy: hud_skip: the HUD pages go out only with the plane after a request (hud_req, or hud_on_swap once the set
  // swaps); otherwise every plane writes just its 6 game pages. Mirrored (vflip) the HUD sits in RAM pages 6-7.
  for (int vf = 0; vf <= 1; ++vf)
    for (int req = 0; req <= 1; ++req) {
      sda_high_bit = 0; tablesInit(); phaseTiming(1000000UL);
      PlaneStream st; st.nplanes = 2; st.vflip = vf; st.hud_pages = 0x03; st.hud_skip = true; st.hud_req = req;
      static uint8_t hc2[2][HEAD_CAP], tl2[TAIL_CAP], phb2[8][PAGE_HDR_CAP];
      const uint8_t con[2] = {99, 50};
      for (int k = 0; k < 2; ++k) { st.head[k] = hc2[k]; st.headLen[k] = buildHeadCommands(hc2[k], HEAD_CAP, 0x3C, con[k], true, 0); st.plane[0][k] = P[0][k]; }
      st.tail = tl2; st.tailLen = buildTail(tl2, TAIL_CAP);
      for (uint8_t pg = 0; pg < 8; ++pg) { st.pageHdr[pg] = phb2[pg]; st.pageHdrLen[pg] = buildPageHeader(phb2[pg], PAGE_HDR_CAP, 0x3C, pg); }
      st.paged = true;
      Slave sl; st.begin(false, 4); uint8_t chunk[64]; size_t c;   // 4 planes: two full cycles
      while ((c = st.next(chunk, 64, 0)) != 0) sl.feed(chunk, c);
      CHECK(sl.violations == 0);
      // pages written per plane, in order
      vector<vector<uint8_t>> pages; for (const auto& t : sl.tx) {
        if (t.size() == 6 && t[2] == 0xA8) pages.push_back({});
        else if (t.size() == 10 && t[7] == 0x22 && !pages.empty()) pages.back().push_back(t[8]);
      }
      const vector<uint8_t> game = vf ? vector<uint8_t>{0, 1, 2, 3, 4, 5} : vector<uint8_t>{2, 3, 4, 5, 6, 7};
      CHECK(pages.size() == 4);
      if (pages.size() == 4) {
        CHECK(pages[0] == (req ? vector<uint8_t>{0, 1, 2, 3, 4, 5, 6, 7} : game));   // the request is used once
        CHECK(pages[1] == game && pages[2] == game && pages[3] == game);
      }
      CHECK(!st.hud_req && !st.hud_now);
    }
  { // hud_on_swap waits for the swap, then the first plane of the new set writes the HUD pages
    sda_high_bit = 0; tablesInit(); phaseTiming(1000000UL);
    PlaneStream st; st.nplanes = 1; st.hud_pages = 0x03; st.hud_skip = true;
    static uint8_t hc3[HEAD_CAP], tl3[TAIL_CAP], phb3[8][PAGE_HDR_CAP];
    st.head[0] = hc3; st.headLen[0] = buildHeadCommands(hc3, HEAD_CAP, 0x3C, 99, true, 0);
    st.plane[0][0] = P[0][0]; st.plane[1][0] = P[1][0]; st.tail = tl3; st.tailLen = buildTail(tl3, TAIL_CAP);
    for (uint8_t pg = 0; pg < 8; ++pg) { st.pageHdr[pg] = phb3[pg]; st.pageHdrLen[pg] = buildPageHeader(phb3[pg], PAGE_HDR_CAP, 0x3C, pg); }
    st.paged = true; st.hud_on_swap = true;
    Slave sl; st.begin(false, 3); uint8_t chunk[64]; size_t c; int planesSeen = 0; bool swapped = false;
    while ((c = st.next(chunk, 64, 0)) != 0) { sl.feed(chunk, c); if (!swapped && st.planes_done == 1) { st.swap_req = true; swapped = true; } (void)planesSeen; }
    vector<int> perPlane; for (const auto& t : sl.tx) { if (t.size() == 6 && t[2] == 0xA8) perPlane.push_back(0); else if (t.size() == 10 && t[7] == 0x22 && !perPlane.empty()) ++perPlane.back(); }
    CHECK(perPlane.size() == 3);
    if (perPlane.size() == 3) CHECK(perPlane[0] == 6 && perPlane[1] == 6 && perPlane[2] == 8);   // swap after plane 2 -> plane 3 has the HUD
    CHECK(st.set == 1 && !st.hud_on_swap);
  }
  // V63fz: every stream slot holds its transaction at every listed SPI clock (the holds grow with the clock), and the
  // session setup goes out as whole commands in transactions of <= SETUP_CHUNK_CMDS bytes that add up to the full list.
  { static uint8_t big[1024]; bool ok = true; const uint8_t five[5] = {0x81, 255, 0xA8, 0x3F, 0x40}, two[2] = {0xA8, 0x01};
    const uint8_t seven[7] = {0x81, 255, 0xA8, 0x2F, 0xD3, 0x10, 0x40}, three[3] = {0xD3, 0x10, 0x70};   // V63gs: Mux high slots
    Settings st = settingsDefault(); st.scan_flip = 1; uint8_t cm[SESSION_CMDS_MAX]; const unsigned n = sessionCommands(st, cm);
    for (uint8_t ci = 0; ci < SPI_CLOCK_COUNT; ++ci) {
      phaseTiming(spiClockHz(ci));
      const unsigned head = buildHeadCommands(big, sizeof big, 0x3C, 255, true, 0x70);
      unsigned ph = 0; for (uint8_t pg = 0; pg < 8; ++pg) { const unsigned x = buildPageHeader(big, sizeof big, 0x3C, pg); if (x > ph) ph = x; }
      ok = ok && head && head <= SHEAD_CAP && buildTail(big, sizeof big) <= TAIL_CAP && ph <= PAGE_HDR_CAP &&
           buildCommands(big, sizeof big, 0x3C, two, 2) <= PRE_CAP && buildCommands(big, sizeof big, 0x3C, two, 1) <= MID_CAP &&
           buildCommands(big, sizeof big, 0x3C, five, 5) <= UNPARK_CAP &&
           buildCommands(big, sizeof big, 0x3C, seven, 7) <= UNPARK_CAP && buildCommands(big, sizeof big, 0x3C, seven, 7) <= SHEAD_CAP &&
           buildCommands(big, sizeof big, 0x3C, three, 3) <= MID_CAP;
      for (unsigned i = 0; i < n && ok; ) {
        const unsigned m = setupChunkLen(cm, n, i);
        ok = m > 0 && m <= SETUP_CHUNK_CMDS && buildCommands(big, SETUP_CHUNK_CAP, 0x3C, cm + i, m) != 0;
        i += m;
      }
    }
    CHECK(ok);
    // cut only between commands: replay the list command by command and check every cut lands on a boundary
    unsigned cuts = 0, covered = 0; bool bounds = true;
    for (unsigned i = 0; i < n; ) { const unsigned m = setupChunkLen(cm, n, i);
      unsigned j = i; while (j < i + m) j += ssd1306CommandLen(cm[j]); bounds = bounds && j == i + m; i += m; covered += m; ++cuts; }
    CHECK(bounds && covered == n && cuts >= 3 && cuts <= 5);
    // the commands reach the panel unchanged when the transactions are sent one after another
    sda_high_bit = 0; tablesInit(); phaseTiming(10000000UL); Slave sl; vector<uint8_t> got;
    for (unsigned i = 0; i < n; ) { const unsigned m = setupChunkLen(cm, n, i); const uint16_t L = buildCommands(big, SETUP_CHUNK_CAP, 0x3C, cm + i, m); sl.feed(big, L); i += m; }
    for (const auto& tx : sl.tx) if (tx.size() > 2 && tx[0] == 0x78 && tx[1] == 0x00) got.insert(got.end(), tx.begin() + 2, tx.end());
    CHECK(sl.violations == 0 && got == vector<uint8_t>(cm, cm + n));
  }
  phaseTiming(400000UL);
  { Settings t = oldDefaults(); char la[24], va[24];
    // V63ew: named by where the write starts (Beam Down: RAM page 0 at the top). V63fw: pages forward / reversed only;
    // an old "native" (0) reads and steps like forward.
    rowText(R_WORDER, t, true, la, sizeof la, va, sizeof va); CHECK(strcmp(la, "Write order") == 0 && strcmp(va, "Top pages") == 0);
    CHECK(rowAdjust(R_WORDER, 1, t, true) == CH_HEADS && t.write_rev == WM_PAGES_REV);
    rowText(R_WORDER, t, true, la, sizeof la, va, sizeof va); CHECK(strcmp(va, "Bottom pages") == 0);
    rowAdjust(R_WORDER, 1, t, true); CHECK(t.write_rev == WM_PAGES_FWD);
    rowText(R_WORDER, t, true, la, sizeof la, va, sizeof va); CHECK(strcmp(va, "Top pages") == 0);
    rowAdjust(R_WORDER, -1, t, true); CHECK(t.write_rev == WM_PAGES_REV);
    t.scan_flip = 0; rowText(R_WORDER, t, true, la, sizeof la, va, sizeof va); CHECK(strcmp(va, "Top pages") == 0);   // Beam Up: reversed starts at the top
    t.write_rev = WM_PAGES_FWD; rowText(R_WORDER, t, true, la, sizeof la, va, sizeof va); CHECK(strcmp(va, "Bottom pages") == 0);
    t.scan_flip = 1; t.write_rev = WM_PAGES_REV;
    CHECK(!rowVisible(R_RELEASE, t)); t.mux_sync = MUX_PARKW; CHECK(rowVisible(R_RELEASE, t) && rowStep(R_WORDER, 1, t) == R_RELEASE);
    rowText(R_RELEASE, t, true, la, sizeof la, va, sizeof va); CHECK(strcmp(la, "Release at") == 0 && strcmp(va, "end") == 0);
    rowAdjust(R_RELEASE, -1, t, true); rowText(R_RELEASE, t, true, la, sizeof la, va, sizeof va); CHECK(t.release_page == 7 && strcmp(va, "page 7") == 0);
    rowAdjust(R_RELEASE, 1, t, true); rowAdjust(R_RELEASE, 1, t, true); CHECK(t.release_page == 0 && rowRepeats(R_RELEASE));
    { Settings old = oldDefaults(); old.write_rev = WM_OLD_NATIVE; settingsClamp(old); CHECK(old.write_rev == WM_PAGES_FWD); }   // V63fw
    Settings bad = oldDefaults(); bad.write_rev = 7; bad.release_page = 99; settingsClamp(bad); CHECK(bad.write_rev == WM_PAGES_FWD && bad.release_page == settingsDefault().release_page);
    // V63eu: Park takes the release too: "start" (0, as before) .. page 7; the default "end" reads as start there.
    Settings pk = oldDefaults(); pk.mux_sync = MUX_PARK; CHECK(rowVisible(R_RELEASE, pk) && releasePage(pk) == 0);
    rowText(R_RELEASE, pk, true, la, sizeof la, va, sizeof va); CHECK(strcmp(va, "start") == 0);
    rowAdjust(R_RELEASE, -1, pk, true); CHECK(releasePage(pk) == 7);
    rowAdjust(R_RELEASE, 1, pk, true); CHECK(releasePage(pk) == 0); rowAdjust(R_RELEASE, 1, pk, true); CHECK(releasePage(pk) == 1);
    rowText(R_RELEASE, pk, true, la, sizeof la, va, sizeof va); CHECK(strcmp(va, "page 1") == 0);
  }

  // V63ev: every SPI stream piece fits its buffer at every clock (a page header overflowed 96 B at 16 MHz and the
  // half-built page list crashed the stream).
  for (uint8_t ci = 0; ci < SPI_CLOCK_COUNT; ++ci) {
    phaseTiming(SPI_CLOCKS[ci]); sda_high_bit = 0; tablesInit();
    static uint8_t b[512];
    for (uint8_t pg = 0; pg < 8; ++pg) { const uint16_t n = buildPageHeader(b, sizeof b, 0x3C, pg); CHECK(n && n <= PAGE_HDR_CAP); }
    uint16_t n = buildHeadCommands(b, sizeof b, 0x3C, 200, true, 0x40); CHECK(n && n <= HEAD_CAP);
    n = buildDataHead(b, sizeof b, 0x3C); CHECK(n && n <= HEAD_CAP);
    n = buildHead(b, sizeof b, 0x3C, 200, true, 0x40); CHECK(n && n <= HEAD_CAP);
    const uint8_t u[5] = {0x81, 200, 0xA8, 0x3F, 0x40}; n = buildCommands(b, sizeof b, 0x3C, u, 5); CHECK(n && n <= 112);
    const uint8_t sl[1] = {0x7E}; n = buildCommands(b, sizeof b, 0x3C, sl, 1); CHECK(n && n <= 80);
    const uint8_t lo[2] = {0xA8, 0x0F}; n = buildCommands(b, sizeof b, 0x3C, lo, 2); CHECK(n && n <= 96);
    n = buildTail(b, sizeof b); CHECK(n && n <= TAIL_CAP);
    uint8_t cmds[SESSION_CMDS_MAX]; const unsigned nc = sessionCommands(oldDefaults(), cmds);
    n = buildCommands(b, sizeof b, 0x3C, cmds, nc); CHECK(n && n <= 480);
  }
  // A page list with a missing header (length 0) is skipped, not read past.
  { phaseTiming(400000UL); sda_high_bit = 0; tablesInit();
    PlaneStream st; st.nplanes = 1; static uint8_t tl2[TAIL_CAP], ph2[8][PAGE_HDR_CAP];
    st.tail = tl2; st.tailLen = buildTail(tl2, TAIL_CAP); st.plane[0][0] = P[0][0];
    for (uint8_t pg = 0; pg < 8; ++pg) { st.pageHdr[pg] = ph2[pg]; st.pageHdrLen[pg] = pg == 3 ? 0 : buildPageHeader(ph2[pg], PAGE_HDR_CAP, 0x3C, pg); }
    st.pageHdr[3] = nullptr; st.paged = true;
    st.begin(false, 1); uint8_t chunk[64]; size_t c, total = 0; int guard = 0;
    while ((c = st.next(chunk, 64, 0)) != 0 && guard++ < 100000) total += c;
    CHECK(st.finished && guard < 100000 && total > 7000);
  }

  // V63ex: Disp offset and Start line rows, sent with the setup; Mux low unlocked to 1..64; the C8h low-mux start line
  // is relative to the base start line (panel model as for V63ep, with S0 the base: full mux shows RAM 63 - k + S0).
  { Settings t = oldDefaults(); char lb[24], vb[24];
    rowText(R_OFFSET, t, true, lb, sizeof lb, vb, sizeof vb); CHECK(strcmp(lb, "Disp offset") == 0 && strcmp(vb, "0 (D3 00)") == 0);
    CHECK(rowAdjust(R_OFFSET, -1, t, true) == (CH_SETUP | CH_HEADS) && t.disp_offset == 63);
    rowText(R_START, t, true, lb, sizeof lb, vb, sizeof vb); CHECK(strcmp(lb, "Start line") == 0 && strcmp(vb, "0 (40)") == 0);
    rowAdjust(R_START, 1, t, true); CHECK(t.start_line == 1 && baseStartLine(t) == 0x41); rowText(R_START, t, true, lb, sizeof lb, vb, sizeof vb); CHECK(strcmp(vb, "1 (41)") == 0);
    uint8_t sc[12]; CHECK(setupCommands(t, sc) == 10 && sc[7] == 0xD3 && sc[8] == 63 && sc[9] == 0x41);
    CHECK(rowRepeats(R_OFFSET) && rowRepeats(R_START));
    t.mux_low = 2; rowAdjust(R_MUX_LOW, -1, t, true); CHECK(t.mux_low == 1); rowAdjust(R_MUX_LOW, -1, t, true); CHECK(t.mux_low == 64);
    rowText(R_MUX_LOW, t, true, lb, sizeof lb, vb, sizeof vb); CHECK(strcmp(vb, "64 rows A8 3F") == 0);
    t.mux_low = 1; uint8_t lc[2]; lowMuxCommands(t, lc); CHECK(lc[1] == 0x00);
    for (int S0 = 0; S0 < 64; S0 += 7)
      for (uint8_t nlow = 1; nlow <= 64; nlow += 9) {
        t.start_line = (uint8_t)S0; t.mux_low = nlow; const int S = lowStartLine(t) & 63; bool same = true;
        for (int k = 0; k < nlow; ++k) if (((nlow - 1 - k + S) & 63) != ((63 - k + S0) & 63)) same = false;
        CHECK(same);
      }
    Settings bad = oldDefaults(); bad.mux_low = 0; bad.disp_offset = 200; bad.start_line = 99; settingsClamp(bad);
    CHECK(bad.mux_low == settingsDefault().mux_low && bad.disp_offset == (200 & 63) && bad.start_line == (99 & 63));
  }

  // V63gs: Mux high. The row (16..64, A8 N-1), the clamp, the setup, the refresh estimate. V63hv: one per plane.
  { auto setAll = [](Settings& m, int H) { for (unsigned k = 0; k < MAX_PLANES; ++k) m.mux_high[k] = (uint8_t)H; };
    Settings t = settingsDefault(); char lb[24], vb[24];
    CHECK(t.mux_high[0] == 64 && t.mux_high[3] == 64 && !muxHighCut(t) && !muxHighMixed(t));
    CHECK(planeOffset(t, 0) == t.disp_offset && planeStartLine(t, 0) == baseStartLine(t));
    rowText(rowMuxHigh(0), t, true, lb, sizeof lb, vb, sizeof vb); CHECK(strcmp(lb, "P0 Mux high") == 0 && strcmp(vb, "64 rows A8 3F") == 0);
    rowText(rowMuxHigh(3), t, true, lb, sizeof lb, vb, sizeof vb); CHECK(strcmp(lb, "P3 Mux high") == 0);
    // V63hv: the main list shows "Plane k rows" for the planes in use; each opens its page
    CHECK(rowVisible(R_PSUB0, t) && rowVisible(R_PSUB1, t) && !rowVisible(R_PSUB2, t) && !rowVisible(R_PSUB3, t));   // 2 bit
    CHECK(!rowVisible(rowMuxHigh(0), t) && rowVisible(rowMuxHigh(0), t, 0) && rowVisible(rowMuxHigh(1), t, 1) && !rowVisible(rowMuxHigh(2), t, 2));
    CHECK(rowRepeats(rowMuxHigh(0)) && rowRepeats(rowMuxHigh(3)) && !rowRepeats(R_PSUB0) && !rowRepeats(pageRow(1, PG_BACK)));
    t.mux_sync = MUX_OFF; CHECK(rowVisible(R_PSUB0, t)); t.mux_sync = MUX_PARK;   // every mux mode shows planes on it
    CHECK(rowAdjust(rowMuxHigh(1), 1, t, true) == (CH_SETUP | CH_HEADS) && t.mux_high[1] == MUX_HIGH_MIN && t.mux_high[0] == 64);   // 64 -> 16 (wrap)
    rowAdjust(rowMuxHigh(1), -1, t, true); CHECK(t.mux_high[1] == 64);
    for (int i = 0; i < 16; ++i) rowAdjust(rowMuxHigh(1), -1, t, true);
    CHECK(t.mux_high[1] == 48); rowText(rowMuxHigh(1), t, true, lb, sizeof lb, vb, sizeof vb); CHECK(strcmp(vb, "48 rows A8 2F") == 0);
    CHECK(muxHighCut(t) && muxHighMixed(t) && muxHighMax(t) == 64 && muxHighMin(t) == 48);
    t.bits = 1; CHECK(!muxHighCut(t) && !muxHighMixed(t)); t.bits = 2;              // only planes in use count
    t.mux_low = 60; rowAdjust(R_MUX_LOW, 1, t, true); CHECK(t.mux_low == 61);       // V63hv: Mux low no longer capped
    rowAdjust(R_MUX_LOW, -1, t, true); t.mux_low = 64; rowAdjust(R_MUX_LOW, 1, t, true); CHECK(t.mux_low == 1);
    Settings bad = settingsDefault(); bad.mux_high[0] = 0; bad.mux_high[2] = 15; bad.mux_high[3] = 70; bad.mux_high[1] = 20; bad.mux_low = 30;
    settingsClamp(bad); CHECK(bad.mux_high[0] == 64 && bad.mux_high[1] == 20 && bad.mux_high[2] == 64 && bad.mux_high[3] == 64 && bad.mux_low == 30);
    // setup: offset and start line for plane 0, then A8 (N-1) after the clean list's 64 rows
    Settings u = settingsDefault(); setAll(u, 48); uint8_t sc[12];
    CHECK(setupCommands(u, sc) == 12 && sc[7] == 0xD3 && sc[8] == 0 && sc[9] == 0x40 && sc[10] == 0xA8 && sc[11] == 0x2F);
    CHECK(SESSION_CMDS_MAX >= SSD1306_CLEAN_LEN + 12);
    const unsigned h64 = refreshEstimateHz(settingsDefault()), h48 = refreshEstimateHz(u);
    CHECK(h48 > h64 && h48 * 3 >= h64 * 4 - 3 && h48 * 3 <= h64 * 4 + 3);          // 4/3 of the 64-row rate
    CHECK(refreshEstimateHz(u, 48) == h48 && refreshEstimateHz(u, 64) == h64);
    rowText(R_DIVIDER, u, true, lb, sizeof lb, vb, sizeof vb); printf("  Mux high 48: divider row %s (64 rows: ~%uHz)\n", vb, h64);
    // owner's setup (Park, C0h, offset 16, start 48) at 48 rows: the planes skip the 16 parked (HUD) rows
    uint8_t pc[5], lr[3];
    CHECK(planeMuxCommands(u, 1, pc) == 5 && pc[0] == 0xA8 && pc[1] == 0x2F && pc[2] == 0xD3 && pc[3] == 0x00 && pc[4] == 0x40);
    CHECK(lowRestoreCommands(u, lr) == 3 && lr[0] == 0xD3 && lr[1] == 16 && lr[2] == 0x70);
    CHECK(lowRestoreNeeded(u) && !lowRestoreNeeded(settingsDefault()));
    // Beam Up: the park's mapping goes with the park (A8 0F D3 10 70), so there is no delayed transaction and no
    // minimum Mux hold.
    uint8_t lm[5];
    CHECK(lowMapWithPark(u) && lowMuxCommands(u, lm) == 5 && lm[0] == 0xA8 && lm[1] == 0x0F && lm[2] == 0xD3 && lm[3] == 16 && lm[4] == 0x70);
    u.mux_hold_us = 400; CHECK(startLineWaitUs(u) == 0);
    rowText(R_MUX_HOLD, u, true, lb, sizeof lb, vb, sizeof vb); CHECK(strcmp(vb, "400 us") == 0);
    u.mux_hold_us = 20000; CHECK(startLineWaitUs(u) == 0);
    // Beam Down: the mapping still waits a frame (V63eq), now with D3 D in front.
    Settings d = u; d.scan_flip = 1; CHECK(!lowMapWithPark(d) && lowMuxCommands(d, lm) == 2 && startLineWaitUs(d) > 0);
    CHECK(lowRestoreCommands(d, lr) == 3 && lr[0] == 0xD3 && lr[1] == 16 && lr[2] == lowStartLine(d));
    d.mux_hold_us = 400; rowText(R_MUX_HOLD, d, true, lb, sizeof lb, vb, sizeof vb); CHECK(strcmp(vb, "400 us !") == 0);
    Settings u64 = u; setAll(u64, 64); CHECK(!lowMapWithPark(u64) && lowMuxCommands(u64, lm) == 2);
    Settings w = u; w.mux_sync = MUX_REWRITE; CHECK(planeMuxCommands(w, 0, pc) == 2 && pc[1] == 0x2F && !lowRestoreNeeded(w));
    w.mux_sync = MUX_OFF; CHECK(planeMuxCommands(w, 0, pc) == 0);
    Settings f64 = oldDefaults(); f64.mux_sync = MUX_PARK;                          // C8h at 64 rows: as before V63gs
    CHECK(planeMuxCommands(f64, 0, pc) == 3 && pc[0] == 0xA8 && pc[1] == 0x3F && pc[2] == baseStartLine(f64));
    CHECK(lowRestoreCommands(f64, lr) == 1 && lr[0] == lowStartLine(f64));
    // Park+write waits until the beam is past the parked rows of the tallest plane's frame
    Settings pw = u; pw.mux_sync = MUX_PARKW; pw.plane_t10 = 0; Settings pw64 = pw; setAll(pw64, 64);
    CHECK(parkwShowUs(pw) > 300 && parkwShowUs(pw) <= parkwShowUs(pw64));
    // V63hv: the owner's mix, plane 0 on all 64 rows (game + HUD), planes 1..3 on the 48 game rows. Each plane sends
    // its own mux, offset and start line, also with Mux sync Off; the timing waits use the tallest (64-row) frame.
    Settings x = settingsDefault(); x.bits = 4; setAll(x, 48); x.mux_high[0] = 64;
    CHECK(muxHighMixed(x) && muxHighCut(x) && muxHighMax(x) == 64 && muxHighMin(x) == 48);
    CHECK(planeMuxCommands(x, 0, pc) == 5 && pc[1] == 0x3F && pc[2] == 0xD3 && pc[3] == 16 && pc[4] == 0x70);
    for (unsigned k = 1; k < 4; ++k)
      CHECK(planeMuxCommands(x, k, pc) == 5 && pc[1] == 0x2F && pc[2] == 0xD3 && pc[3] == 0 && pc[4] == 0x40);
    CHECK(setupCommands(x, sc) == 10 && sc[8] == 16 && sc[9] == 0x70);              // plane 0's mapping, 64 rows
    CHECK(lowMapWithPark(x) && lowMuxCommands(x, lm) == 5 && lm[2] == 0xD3 && lm[3] == 16 && lm[4] == 0x70);
    CHECK(refreshEstimateHz(x) == h64);
    Settings xo = x; xo.mux_sync = MUX_OFF;
    CHECK(planeMuxCommands(xo, 0, pc) == 5 && pc[1] == 0x3F && planeMuxCommands(xo, 2, pc) == 5 && pc[1] == 0x2F);
    rowText(R_DIVIDER, x, true, lb, sizeof lb, vb, sizeof vb);
    { char want[24]; snprintf(want, sizeof want, "1/%u ~%u-%uHz", (unsigned)x.divider, h64, h48); CHECK(strcmp(vb, want) == 0); }
    printf("  Mux high 64/48/48/48: divider row %s\n", vb);
    Settings xp = x; xp.mux_sync = MUX_PARKW; xp.plane_t10 = 0;
    CHECK(parkwShowUs(xp) == parkwShowUs(pw64) || parkwShowUs(xp) + 1 >= parkwShowUs(pw64));
    // The row model (datasheet: D3 D moves COM D to COM 0; ROW r = RAM r + S): C0h COM c <- ROW (c + D), C8h COM c
    // <- ROW N-1-((c + D) & 63), lit while (c + D) & 63 < N. For every scan, offset, start line, Mux high and Mux low:
    // planes and park show each COM's full-scan RAM row; the planes light exactly the full scan's last N rows; with
    // Mux low = 64 - N the two light every row once. V63hv: checked on plane 1 next to a 64-row plane 0, which must
    // light every row with its full-scan RAM row.
    auto ramAt = [](int flip, int N, int D, int S, int c, bool& lit) {
      const int j = (c + D) & 63; lit = j < N; const int row = flip ? N - 1 - j : j; return (row + S) & 63; };
    bool allOk = true; int cases = 0;
    for (int flip = 0; flip <= 1; ++flip)
      for (int D = 0; D < 64; D += 5) for (int S0 = 0; S0 < 64; S0 += 7)
        for (int H = MUX_HIGH_MIN; H <= 64; H += 4) for (int L = 1; L <= 64; L += 5) {
          Settings m = settingsDefault(); m.scan_flip = (uint8_t)flip; m.disp_offset = (uint8_t)D; m.start_line = (uint8_t)S0;
          m.bits = 2; m.mux_high[0] = 64; m.mux_high[1] = (uint8_t)H; m.mux_low = (uint8_t)L; ++cases;
          const int Dp = planeOffset(m, 1), Sp = planeStartLine(m, 1) & 63, Sl = lowStartLine(m) & 63;
          const int D0 = planeOffset(m, 0), S0p = planeStartLine(m, 0) & 63;
          int litPlane = 0, lit0 = 0; bool cover = true;
          for (int c = 0; c < 64; ++c) {
            bool b; const int base = ramAt(flip, 64, D, S0, c, b);
            bool lp, ll, l0; const int rp = ramAt(flip, H, Dp, Sp, c, lp), rl = ramAt(flip, L, D, Sl, c, ll);
            const int r0 = ramAt(flip, 64, D0, S0p, c, l0);
            if (lp && rp != base) allOk = false;
            if (ll && rl != base) allOk = false;
            if (l0) { ++lit0; if (r0 != base) allOk = false; }
            if (lp) { ++litPlane; if (((c + D) & 63) < 64 - H) allOk = false; }   // lit = past the first 64 - H rows
            if (L == 64 - H && lp == ll) cover = false;
          }
          if (litPlane != H || lit0 != 64) allOk = false;
          if (L == 64 - H && !cover) allOk = false;
        }
    CHECK(allOk); printf("  Mux high row model: %d cases\n", cases);

    // V63hv: plane pages. "Plane k rows" opens plane k's page (Mux high, Offset, Start, Back); Left/Right stay on the
    // page; Back returns to "Plane k rows". The summary shows the plane's rows, offset and start line.
    Settings g = x; char lg[24], vg[24];
    rowText(R_PSUB0, g, true, lg, sizeof lg, vg, sizeof vg); CHECK(strcmp(lg, "Plane 0 rows") == 0 && strcmp(vg, "64 D3 10 70") == 0);
    rowText(R_PSUB2, g, true, lg, sizeof lg, vg, sizeof vg); CHECK(strcmp(lg, "Plane 2 rows") == 0 && strcmp(vg, "48 D3 00 40") == 0);
    CHECK(rowOpenTarget(R_PSUB2) == rowMuxHigh(2) && rowOpenTarget(pageRow(2, PG_BACK)) == R_PSUB2 && rowOpenTarget(R_MUX) == R_COUNT &&
          rowOpenTarget(pageRow(2, PG_OFFSET)) == R_COUNT && rowAdjust(R_PSUB2, 1, g, true) == CH_NONE && rowAdjust(pageRow(2, PG_BACK), 1, g, true) == CH_NONE);
    CHECK(rowStep(rowMuxHigh(2), 1, g) == pageRow(2, PG_OFFSET) && rowStep(pageRow(2, PG_OFFSET), 1, g) == pageRow(2, PG_START) &&
          rowStep(pageRow(2, PG_START), 1, g) == pageRow(2, PG_TIME) && rowStep(pageRow(2, PG_TIME), 1, g) == pageRow(2, PG_BACK) &&
          rowStep(pageRow(2, PG_BACK), 1, g) == rowMuxHigh(2) &&
          rowStep(rowMuxHigh(2), -1, g) == pageRow(2, PG_BACK));
    rowText(pageRow(2, PG_OFFSET), g, true, lg, sizeof lg, vg, sizeof vg); CHECK(strcmp(lg, "P2 Offset") == 0 && strcmp(vg, "+0 (D3 00)") == 0);
    rowText(pageRow(2, PG_START), g, true, lg, sizeof lg, vg, sizeof vg); CHECK(strcmp(lg, "P2 Start") == 0 && strcmp(vg, "+0 (40)") == 0);
    rowText(pageRow(2, PG_BACK), g, true, lg, sizeof lg, vg, sizeof vg); CHECK(strcmp(lg, "P2 Back") == 0);
    // Nudges: plane 2 one row up the offset, start line -1; only plane 2 changes, and wrap mod 64 (shown -32..+31).
    CHECK(!planeMapPerPlane(settingsDefault()) && planeMapPerPlane(g));
    CHECK(rowAdjust(pageRow(2, PG_OFFSET), 1, g, true) == (CH_SETUP | CH_HEADS) && g.offset_adj[2] == 1 && planeOffset(g, 2) == 1 && planeOffset(g, 1) == 0);
    CHECK(rowAdjust(pageRow(2, PG_START), -1, g, true) == (CH_SETUP | CH_HEADS) && g.start_adj[2] == 63 && planeStartLine(g, 2) == 0x7F && planeStartLine(g, 3) == 0x40);
    rowText(pageRow(2, PG_OFFSET), g, true, lg, sizeof lg, vg, sizeof vg); CHECK(strcmp(vg, "+1 (D3 01)") == 0);
    rowText(pageRow(2, PG_START), g, true, lg, sizeof lg, vg, sizeof vg); CHECK(strcmp(vg, "-1 (7F)") == 0);
    rowText(R_PSUB2, g, true, lg, sizeof lg, vg, sizeof vg); CHECK(strcmp(vg, "48 D3 01 7F") == 0);
    CHECK(planeMuxCommands(g, 2, pc) == 5 && pc[3] == 1 && pc[4] == 0x7F && planeMuxCommands(g, 1, pc) == 5 && pc[3] == 0 && pc[4] == 0x40);
    CHECK(rowRepeats(pageRow(2, PG_OFFSET)) && rowRepeats(pageRow(2, PG_START)));
    { Settings a = settingsDefault(); for (int i = 0; i < 33; ++i) rowAdjust(pageRow(0, PG_OFFSET), -1, a, true);
      CHECK(a.offset_adj[0] == 31 && adjSigned(a.offset_adj[0]) == 31 && adjSigned(32) == -32 && adjSigned(63) == -1); }
    // A nudge alone (all at 64 rows, Mux sync Off) makes the planes differ: each sends A8 3F D3 x start; the setup
    // carries plane 0's nudged mapping. Equal nudges on every plane need no per-plane commands.
    Settings n = settingsDefault(); n.mux_sync = MUX_OFF; n.bits = 2; n.offset_adj[1] = 2;
    CHECK(!muxHighCut(n) && offsetAdjUsed(n) && !startAdjUsed(n) && planeOffsetMoved(n) && planeMapPerPlane(n));
    CHECK(planeMuxCommands(n, 1, pc) == 5 && pc[0] == 0xA8 && pc[1] == 0x3F && pc[2] == 0xD3 && pc[3] == ((n.disp_offset + 2) & 63) && pc[4] == baseStartLine(n));
    CHECK(planeMuxCommands(n, 0, pc) == 5 && pc[3] == n.disp_offset);
    n.offset_adj[0] = 2; CHECK(!planeMapPerPlane(n) && planeMuxCommands(n, 0, pc) == 0 && setupCommands(n, sc) == 10 && sc[8] == ((n.disp_offset + 2) & 63));
    n.bits = 1; n.offset_adj[0] = 0; CHECK(!offsetAdjUsed(n) && !planeMapPerPlane(n));   // only planes in use count
    // Park (C0h) with only a start nudge: the park sends the base mapping back, the plane its own.
    Settings q = settingsDefault(); q.start_adj[0] = 1;
    CHECK(!muxHighCut(q) && planeMapMoved(q) && !planeOffsetMoved(q) && lowMapWithPark(q) && lowMuxCommands(q, lm) == 5 && lm[4] == baseStartLine(q));
    CHECK(planeMuxCommands(q, 0, pc) == 3 && pc[2] == (uint8_t)(0x40 | ((q.start_line + 1) & 63)));
    Settings qd = q; qd.scan_flip = 1; CHECK(lowRestoreCommands(qd, lr) == 1 && lr[0] == lowStartLine(qd));   // C8h: no D3 (offset unmoved)
    Settings bad2 = settingsDefault(); bad2.offset_adj[1] = 200; bad2.start_adj[3] = 99; settingsClamp(bad2);
    CHECK(bad2.offset_adj[1] == (200 & 63) && bad2.start_adj[3] == (99 & 63));
    // V63hv: the page's Time row. "same" follows Plane time; from "same" a step starts at Plane time; below free and
    // above 500 ms it goes back to "same". Only the plane's own time changes, and Plane time shows "*" while one does.
    { Settings t = settingsDefault(); t.bits = 2; char lt[24], vt[24];
      CHECK(t.plane_t10k[0] == PT_SAME && t.plane_t10k[3] == PT_SAME && !planeTimeOwn(t) && planeUsOf(t, 1) == 10000 && rowRepeats(pageRow(1, PG_TIME)));
      rowText(pageRow(1, PG_TIME), t, true, lt, sizeof lt, vt, sizeof vt); CHECK(strcmp(lt, "P1 Time") == 0 && strcmp(vt, "same 10.00 ms") == 0);
      CHECK(rowAdjust(pageRow(1, PG_TIME), 1, t, true) == CH_HEADS && t.plane_t10k[1] == 1025 && t.plane_t10k[0] == PT_SAME && planeUsOf(t, 1) == 10250 && planeUsOf(t, 0) == 10000);
      rowText(pageRow(1, PG_TIME), t, true, lt, sizeof lt, vt, sizeof vt); CHECK(strcmp(vt, "10.25 ms") == 0);
      rowText(R_PLANE_TIME, t, true, lt, sizeof lt, vt, sizeof vt); CHECK(planeTimeOwn(t) && strcmp(vt, "10.00 ms *") == 0);
      t.plane_t10 = 400; CHECK(planeUsOf(t, 0) == 4000 && planeUsOf(t, 1) == 10250);   // Plane time moves only "same" planes
      t.plane_t10k[1] = 25; rowAdjust(pageRow(1, PG_TIME), -1, t, true); CHECK(t.plane_t10k[1] == 0 && planeUsOf(t, 1) == 0);
      rowText(pageRow(1, PG_TIME), t, true, lt, sizeof lt, vt, sizeof vt); CHECK(strcmp(vt, "free") == 0);
      rowAdjust(pageRow(1, PG_TIME), -1, t, true); CHECK(t.plane_t10k[1] == PT_SAME && !planeTimeOwn(t));
      rowAdjust(pageRow(1, PG_TIME), -1, t, true); CHECK(t.plane_t10k[1] == 375);   // from "same": Plane time - 0.25 ms
      t.plane_t10k[1] = PLANE_T10_MAX; rowAdjust(pageRow(1, PG_TIME), 1, t, true); CHECK(t.plane_t10k[1] == PT_SAME);
      t.plane_t10k[3] = 700; CHECK(!planeTimeOwn(t));                                // plane 3 is beyond the bit depth
      // Park+write shows each plane at least its own time.
      Settings w = t; w.mux_sync = MUX_PARKW; w.plane_t10 = 0; w.plane_t10k[1] = 3000;
      CHECK(parkwShowUs(w, 1) == 30000 && parkwShowUs(w, 0) == parkwShowUs(w) && parkwShowUs(w, 0) < 30000);
      Settings bad3 = settingsDefault(); bad3.plane_t10k[2] = 60000; bad3.plane_t10k[1] = 50000; settingsClamp(bad3);
      CHECK(bad3.plane_t10k[2] == PT_SAME && bad3.plane_t10k[1] == 50000); }
  }

  // V63fb: the stream is whole 7-byte blocks and every block boundary is safe for the ESP8266's FIFO gap (captures
  // V63ez/V63fa: on the trailing SCK fall both lines go low, then SCL floats high, then the next chunk drives it):
  // either "SDA 0 SCL low | SDA 0 SCL high" (inside an ACK) or "idle | idle". Checked for every builder at several
  // clocks and both line orders, and end to end: streams decoded with that gap after every chunk (both edge orders,
  // with and without the float) give exactly the same transactions (stray empty START/STOPs ignored).
  for (int order = 0; order <= 1; ++order)
    for (uint8_t ci = 0; ci < SPI_CLOCK_COUNT; ci += 4) {
      sda_high_bit = (uint8_t)order; tablesInit(); phaseTiming(SPI_CLOCKS[ci]);
      auto pairAt = [](const uint8_t* b, size_t phase, int& sda, int& scl) {
        const uint8_t v = (b[phase / 4] >> (6 - 2 * (phase % 4))) & 3;
        sda = sda_high_bit ? (v >> 1) : (v & 1); scl = sda_high_bit ? (v & 1) : (v >> 1);
      };
      auto safe = [&](const uint8_t* b, size_t n) {        // every block boundary inside b, and b's end
        if (n % BLOCK) return false;
        for (size_t e = BLOCK; e <= n; e += BLOCK) {
          int ls, lc, ns = 1, nc = 1; pairAt(b, e * 4 - 1, ls, lc);
          if (e < n) pairAt(b, e * 4, ns, nc); else if (!ls) { ns = 0; nc = 1; }   // the end: a data unit or a START follows
          const bool ack = !ls && !lc && !ns && nc, idle = ls && lc && ns && nc;
          if (!ack && !idle) return false;
        }
        return true;
      };
      static uint8_t b[512]; uint16_t n;
      n = buildHead(b, sizeof b, 0x3C, 77, true, 0x40); CHECK(n && safe(b, n));
      n = buildHeadCommands(b, sizeof b, 0x3C, 77, true, 0x40); CHECK(n && safe(b, n));
      n = buildDataHead(b, sizeof b, 0x3C); CHECK(n && safe(b, n));
      n = buildPageHeader(b, sizeof b, 0x3C, 5); CHECK(n && safe(b, n));
      n = buildTail(b, sizeof b); CHECK(n && safe(b, n));
      const uint8_t lo[2] = {0xA8, 0x01}; n = buildCommands(b, sizeof b, 0x3C, lo, 2); CHECK(n && safe(b, n));
      bool same = true; uint8_t e[7], u[7];
      for (int v = 0; v < 256; ++v) { expandByte((uint8_t)v, e); PhaseWriter w; w.reset(u, 7); w.byte((uint8_t)v); if (memcmp(e, u, 7)) same = false; }
      CHECK(same);                                          // tables == the writer's byte unit
      for (int mode = 0; mode < 3; ++mode) {                // plain, pulse with start line, paged park + release
        PlaneStream st; st.nplanes = 2;
        static uint8_t hh[2][HEAD_CAP], tl[TAIL_CAP], pk[96], ml[80], ub[2][112], phb[8][PAGE_HDR_CAP];
        for (int k = 0; k < 2; ++k) {
          if (mode == 2) { st.headLen[k] = 0; const uint8_t uc[5] = {0x81, contrast[k], 0xA8, 0x3F, 0x40};
                           st.unpark[k] = ub[k]; st.unparkLen[k] = buildCommands(ub[k], 112, 0x3C, uc, 5); }
          else { st.head[k] = hh[k]; st.headLen[k] = buildHead(hh[k], HEAD_CAP, 0x3C, contrast[k], mode == 1, mode == 1 ? 0x40 : 0); }
        }
        st.tail = tl; st.tailLen = buildTail(tl, TAIL_CAP); st.plane[0][0] = P[0][0]; st.plane[0][1] = P[0][1];
        if (mode >= 1) { st.pre = pk; st.preLen = buildCommands(pk, sizeof pk, 0x3C, lo, 2); const uint8_t s7[1] = {0x7E};
                         st.mid = ml; st.midLen = buildCommands(ml, sizeof ml, 0x3C, s7, 1); st.pre_after = mode == 2; }
        if (mode == 2) { st.paged = true; st.release_page = 3;
                         for (uint8_t pg = 0; pg < 8; ++pg) { st.pageHdr[pg] = phb[pg]; st.pageHdrLen[pg] = buildPageHeader(phb[pg], PAGE_HDR_CAP, 0x3C, pg); } }
        Slave plain, g[4]; st.begin(false, 2); uint8_t chunk[64]; size_t c; bool whole = true; int idleEnds = 0;
        while ((c = st.next(chunk, 64, 0)) != 0) {
          if (c % BLOCK || !safe(chunk, c)) whole = false;
          plain.feed(chunk, c); if (plain.psda && plain.pscl) ++idleEnds;
          for (int m = 0; m < 4; ++m) {                    // the gap: both lines to 0 (SDA first or SCL first), then the float
            Slave& q = g[m]; q.feed(chunk, c);
            if (m & 1) { q.phase(0, q.pscl); q.phase(0, 0); } else { q.phase(q.psda, 0); q.phase(0, 0); }
            if (m & 2) q.phase(0, 1);
          }
        }
        auto real = [](const Slave& q) { vector<vector<uint8_t>> r; for (auto& t : q.tx) if (!t.empty()) r.push_back(t); return r; };
        CHECK(whole && plain.tx.size() >= 4 && plain.violations == 0);
        // Without the float (a gap shorter than ~3 us) an idle boundary rises both lines at once into the next START
        // unit: harmless on an idle bus (a STOP or nothing), so only those are allowed.
        for (int m = 0; m < 4; ++m) CHECK(real(g[m]) == real(plain) && g[m].violations <= ((m & 2) ? 0 : idleEnds));
      }
    }
  sda_high_bit = 0; tablesInit(); phaseTiming(400000UL);

  // V63ek Park: each plane is head + data + tail, then the A8 01 park transaction; the next head waits
  // pre_hold_cycles from the park (time between blocking sends counts), the first plane of a session does not wait.
  for (int order = 1; order >= 0; --order) {
    sda_high_bit = (uint8_t)order; tablesInit();
    PlaneStream st; st.nplanes = 2;
    for (int k = 0; k < 2; ++k) { st.head[k] = buf + k * HEAD_CAP; st.headLen[k] = buildHead(buf + k * HEAD_CAP, HEAD_CAP, 0x3C, contrast[k], true); }
    st.tail = buf + MAX_PLANES * HEAD_CAP; st.tailLen = buildTail(buf + MAX_PLANES * HEAD_CAP, TAIL_CAP);
    st.plane[0][0] = P[0][0]; st.plane[0][1] = P[0][1];
    static uint8_t pre3[48]; const uint8_t pulse[2] = {0xA8, 0x01};
    st.pre = pre3; st.preLen = buildCommands(pre3, sizeof pre3, 0x3C, pulse, 2); st.pre_after = true; st.resetPark();
    st.pre_hold_cycles = 500;
    const vector<uint8_t> parkTx = {0x78, 0x00, 0xA8, 0x01};
    Slave sl; uint8_t chunk[64]; uint32_t now = 0; vector<uint32_t> waits; uint32_t blockedSince = 0; bool blocked = false;
    for (int send = 0; send < 2; ++send) {               // two blocking sends of 2 planes, 300 ticks of "game" between
      st.begin(false, 2);
      bool firstChunk = true;
      while (!st.finished) {
        const size_t c = st.next(chunk, 64, now);
        sl.feed(chunk, c);
        if (send == 0 && firstChunk) CHECK(c > 0);         // nothing parked yet: no wait before the first plane
        firstChunk = false;
        if (!c && !blocked) { blocked = true; blockedSince = now; }
        if (c && blocked) { waits.push_back(now - blockedSince); blocked = false; }
        now += 10;
      }
      if (blocked) blocked = false;
      now += 300;
    }
    CHECK(sl.tx.size() == 12);                             // 4 planes x (plane, park)
    for (int k = 0; k < 4 && sl.tx.size() == 12; ++k) { CHECK(planeIs(sl.tx, 3 * k, contrast[k & 1], true, P[0][k & 1])); CHECK(sl.tx[3 * k + 2] == parkTx); }
    CHECK(st.parked && waits.size() == 3);                 // between planes 1-2, 3-4 (full), and 2-3 (rest after the game time)
    if (waits.size() == 3) {                               // the park hold, measured from the park's chunk (10-tick clock)
      CHECK(waits[0] >= 480 && waits[2] >= 480);             // planes 1-2 and 3-4: the whole hold
      CHECK(waits[1] >= 150 && waits[1] < 300);              // plane 2-3: only what the 300-tick gap left
    }
    CHECK(sl.violations == 0 && sl.psda == 1 && sl.pscl == 1);
  }
  // V63ef ChunkPrefetch, driven the way spiPump drives it: a chunk takes D ticks on the wire, the next one is built
  // when the previous is loaded (timestamped with its start). Same transactions, and the pulse hold still holds on
  // the wire, and every other chunk follows the previous one with no dead time.
  for (int order = 1; order >= 0; --order) {
    sda_high_bit = (uint8_t)order; tablesInit();
    PlaneStream st; st.nplanes = 2;
    for (int k = 0; k < 2; ++k) { st.head[k] = buf + k * HEAD_CAP; st.headLen[k] = buildHead(buf + k * HEAD_CAP, HEAD_CAP, 0x3C, contrast[k], true); }
    st.tail = buf + MAX_PLANES * HEAD_CAP; st.tailLen = buildTail(buf + MAX_PLANES * HEAD_CAP, TAIL_CAP);
    st.plane[0][0] = P[0][0]; st.plane[0][1] = P[0][1];
    static uint8_t pre2[48]; const uint8_t pulse[2] = {0xA8, 0x01};
    st.pre = pre2; st.preLen = buildCommands(pre2, sizeof pre2, 0x3C, pulse, 2);
    st.pre_hold_cycles = 500;
    const uint32_t D = 128;                                // ticks per chunk on the wire
    Slave sl; st.begin(false, 2); ChunkPrefetch pf; uint32_t now = 0, busyUntil = 0, lastLoad = 0;
    size_t loads = 0, holds = 0, stalls = 0;
    for (int guard = 0; guard < 2000000 && (pf.n || !st.finished); ++guard, now += 4) {
      if (now < busyUntil) continue;                       // SPI busy
      pf.fill(st, now);
      if (!pf.n) continue;
      if (loads) { const uint32_t g = now - lastLoad; if (g >= 500) ++holds; else if (g > D) ++stalls; }
      lastLoad = now;
      sl.feed(pf.buf, pf.n); ++loads; busyUntil = now + D;
      pf.n = 0; pf.fill(st, busyUntil);
    }
    CHECK(st.finished && !pf.n && loads > 200 && sl.tx.size() == 6);
    for (int k = 0; k < 2 && sl.tx.size() == 6; ++k) CHECK(planeIs(sl.tx, 3 * k + 1, contrast[k], true, P[0][k]));
    CHECK(holds == 2 && stalls == 0);                       // one wire gap >= the hold per plane, otherwise back to back
    CHECK(sl.violations == 0 && sl.psda == 1 && sl.pscl == 1);
  }
  // Setup command transaction decodes exactly.
  { sda_high_bit = 0; tablesInit();
    Settings s = oldDefaults(); s.osc = 0xF; s.divider = 2; s.precharge1 = 2; s.precharge2 = 3; s.vcomh = 1;
    uint8_t cmds[12]; const unsigned nc = setupCommands(s, cmds);
    uint8_t out[128]; const uint16_t len = buildCommands(out, sizeof out, 0x3C, cmds, nc);
    Slave sl; sl.feed(out, len);
    CHECK(sl.tx.size() == 1);
    const vector<uint8_t> want = {0x78, 0x00, 0xD5, 0xF1, 0xD9, 0x32, 0xDB, 0x20, 0xC8, 0xD3, 0x00, 0x40};
    CHECK(sl.tx.size() == 1 && sl.tx[0] == want);
  }
  // Levels: 0 and 255 solid at every depth, the mean rises with the tone, every level reachable.
  for (unsigned bits = 1; bits <= 4; ++bits) {
    const unsigned top = (1U << bits) - 1U;
    double prev = -1; vector<bool> seen(top + 1, false);
    for (unsigned t = 0; t < 256; ++t) {
      double sum = 0;
      for (int y = 0; y < 4; ++y) for (int x = 0; x < 4; ++x) { const unsigned lv = levelOf(t, bits, x, y); CHECK(lv <= top); seen[lv] = true; sum += lv; }
      CHECK(sum / 16 >= prev - 1e-9); prev = sum / 16;
    }
    for (int y = 0; y < 4; ++y) for (int x = 0; x < 4; ++x) { CHECK(levelOf(0, bits, x, y) == 0); CHECK(levelOf(255, bits, x, y) == top); }
    for (bool b : seen) CHECK(b);
  }
  // Demos on N planes: bands step 0..top, motion strip pair (black then white) moves 1 px per frame, plane bars.
  { static uint8_t fb[MAX_PLANES][1024]; OledMenuCanvas cv[MAX_PLANES];
    for (unsigned bits = 1; bits <= 4; ++bits) {
      Planes p; p.n = (uint8_t)bits; for (int k = 0; k < (int)bits; ++k) { cv[k].bind(fb[k]); p.c[k] = &cv[k]; }
      auto lv = [&](int x, int y) { unsigned v = 0; for (int k = 0; k < p.n; ++k) v = (v << 1) | (p.c[k]->pixel(x, y) ? 1U : 0U); return v; };
      p.clear(); drawDemoBody(p, D_BANDS, 0);
      const unsigned bands = 1U << bits;
      for (unsigned b = 0; b < bands; ++b) CHECK(lv((int)(b * 128 / bands + 64 / bands), 40) == b);
      CHECK(lv(0, 40) == p.top() && lv(64, HUD_ROWS) == p.top());
      for (int f = 0; f < 3; ++f) {
        p.clear(); drawDemoBody(p, D_MOTION_RIGHT, (uint32_t)f);
        CHECK(lv(f, 40) == 0 && lv(f + 1, 40) == p.top());       // pair at x = frame (and every 32 px)
        CHECK(lv(32 + f, 30) == 0 && lv(33 + f, 30) == p.top());
        p.clear(); drawDemoBody(p, D_MOTION_LEFT, (uint32_t)f);
        CHECK(lv((128 - f) % 128, 40) == 0);
      }
      p.clear(); drawDemoBody(p, D_PLANE_BARS, 0);
      for (unsigned k = 0; k < bits; ++k) CHECK(lv((int)((2 * k + 1) * 64 / (bits + 1)), 60) == (1U << (bits - 1 - k)));
      CHECK(lv(127, 60) == p.top());
      // V63gp Checker: per inner level L a checkerboard of L-1 / L+1 around a solid L box; 1 bit: a plain checkerboard.
      p.clear(); drawDemoBody(p, D_CHECKER, 0);
      if (bits == 1) { CHECK(lv(0, 40) == 0 && lv(1, 40) == 1 && lv(1, 41) == 0); }
      else {
        const unsigned cols = p.top() - 1U;
        for (unsigned c = 0; c < cols; ++c) {
          const int x0 = (int)(c * 128U / cols), x1 = (int)((c + 1U) * 128U / cols), mid = (x0 + x1) / 2;
          CHECK(lv(mid, 40) == c + 1U);                                   // the box
          for (int x = x0 + 1; x <= x0 + 2; ++x)                          // checkerboard of c / c+2 around it
            CHECK(lv(x, HUD_ROWS + 1) == (((x ^ (HUD_ROWS + 1)) & 1) ? c + 2U : c));
        }
      }
    }
  }
  // HUD rows: plane rows follow the bit depth; up/down wrap past Reset defaults; adjustments stay in range.
  { Settings s = oldDefaults(); s.bits = 1;
    uint8_t r = R_RESET; r = rowStep(r, 1, s); CHECK(r == R_DEMO);
    r = R_PLANE0; r = rowStep(r, 1, s); CHECK(r == R_SHOW);                 // planes 1..3 hidden at 1 bit (V63er: then Show plane)
    s.bits = 3; r = R_PLANE0; r = rowStep(r, 1, s); CHECK(r == R_PLANE1); r = rowStep(r, 1, s); CHECK(r == R_PLANE2); r = rowStep(r, 1, s); CHECK(r == R_SHOW);
    CHECK(rowStep(R_SHOW, 1, s) == R_TRANSPORT);
    for (int i = 0; i < 300; ++i) rowAdjust(R_PLANE0, 1, s, true); CHECK(s.contrast[0] == 255);   // V63ej: 1 per press
    CHECK(contrastStep(0) == 1 && contrastStep(7) == 1 && contrastStep(8) == 4 && contrastStep(19) == 4 && contrastStep(20) == 16);
    s.contrast[1] = 10; rowAdjust(R_PLANE1, -1, s, true, 30); CHECK(s.contrast[1] == 0); rowAdjust(R_PLANE1, 1, s, true, 9); CHECK(s.contrast[1] == 4);
    for (int i = 0; i < 300; ++i) rowAdjust(R_PLANE1, -1, s, true); CHECK(s.contrast[1] == 0);
    s = oldDefaults(); rowAdjust(R_TRANSPORT, 1, s, false); CHECK(s.transport == T_I2C);
    rowAdjust(R_TRANSPORT, 1, s, true); CHECK(s.transport == T_SPI); rowAdjust(R_TRANSPORT, -1, s, true); rowAdjust(R_TRANSPORT, -1, s, true); CHECK(s.transport == T_SPI_ASYNC);
    s.bits = 4; rowAdjust(R_BITS, 1, s, true); CHECK(s.bits == 1);
    s.precharge1 = 15; rowAdjust(R_PRE1, 1, s, true); CHECK(s.precharge1 == 1);
    s.divider = 16; rowAdjust(R_DIVIDER, 1, s, true); CHECK(s.divider == 1);
    s.plane_t10 = 0; rowAdjust(R_PLANE_TIME, -1, s, true); CHECK(s.plane_t10 == PLANE_T10_MAX && planeUs(s) == 500000UL);
    rowAdjust(R_PLANE_TIME, 1, s, true); CHECK(s.plane_t10 == 0);
    { // V63ei steps: 0.25 ms to 20 ms, 1 ms to 100 ms, 5 ms to 500 ms; up then down returns to the same marks
      uint16_t t = 0; int ups = 0; uint16_t prev = 0;
      do { prev = t; t = planeTimeStep(t, 1); ++ups; CHECK(t == 0 || t > prev); } while (t && ups < 1000);
      CHECK(t == 0 && ups == 80 + 80 + 80 + 1);
      CHECK(planeTimeStep(2000, 1) == 2100 && planeTimeStep(2100, -1) == 2000 && planeTimeStep(2000, -1) == 1975);
      CHECK(planeTimeStep(10000, 1) == 10500 && planeTimeStep(10000, -1) == 9900 && planeTimeStep(1150, 1) == 1175 && planeTimeStep(1163, -1) == 1150);
      char l4[24], v4[24]; Settings u = oldDefaults();
      u.plane_t10 = 1150; rowText(R_PLANE_TIME, u, true, l4, sizeof l4, v4, sizeof v4); CHECK(strcmp(v4, "11.50 ms") == 0);
      u.plane_t10 = 25000; rowText(R_PLANE_TIME, u, true, l4, sizeof l4, v4, sizeof v4); CHECK(strcmp(v4, "250.0 ms") == 0);
      u.plane_t10 = 0; rowText(R_PLANE_TIME, u, true, l4, sizeof l4, v4, sizeof v4); CHECK(strcmp(v4, "free") == 0); }
    s.demo = D_PLANE_BARS; s.bits = 3; rowAdjust(R_RESET, 1, s, true); CHECK(s.bits == 2 && s.demo == D_PLANE_BARS);
    // V63ed mux rows: default Pulse, 2 rows, 400 us; low/hold rows only in Pulse; low 2..16; hold 0..2000.
    s = oldDefaults(); CHECK(s.mux_sync == MUX_PULSE && s.mux_low == 2 && s.mux_hold_us == 400);   // V63fk: from the old defaults
    CHECK(rowStep(R_MUX, 1, s) == R_PSUB0 && rowStep(R_PSUB0, 1, s) == R_PSUB1 && rowStep(R_PSUB1, 1, s) == R_MUX_LOW &&
          rowStep(R_MUX_LOW, 1, s) == R_MUX_HOLD);   // V63gs: Mux high first; V63hv: one plane page row per plane (2 bit)
    CHECK(rowStep(R_RESET, 1, s) == R_DEMO && rowStep(R_DEMO, -1, s) == R_RESET);   // V63hv: the page rows are not on the main list
    rowAdjust(R_MUX, -1, s, true); CHECK(s.mux_sync == MUX_REWRITE && rowStep(R_MUX, 1, s) == R_PSUB0 && rowStep(R_PSUB1, 1, s) == R_PRE1);
    rowAdjust(R_MUX, 1, s, true); CHECK(s.mux_sync == MUX_PULSE);
    { char l5[24], v5[24]; rowAdjust(R_MUX, 1, s, true); CHECK(s.mux_sync == MUX_PARK && rowStep(R_PSUB1, 1, s) == R_MUX_LOW);   // V63ek
      rowText(R_MUX, s, true, l5, sizeof l5, v5, sizeof v5); CHECK(strcmp(v5, "Park") == 0);
      rowAdjust(R_MUX, 1, s, true); CHECK(s.mux_sync == MUX_PARKW && rowStep(R_PSUB1, 1, s) == R_MUX_LOW);   // V63es
      rowText(R_MUX, s, true, l5, sizeof l5, v5, sizeof v5); CHECK(strcmp(v5, "Park+write") == 0);
      rowAdjust(R_MUX, 1, s, true); CHECK(s.mux_sync == MUX_OFF); rowAdjust(R_MUX, -1, s, true); rowAdjust(R_MUX, -1, s, true); rowAdjust(R_MUX, -1, s, true); CHECK(s.mux_sync == MUX_PULSE);
      CHECK(muxHoldStep(2000, 1) == 2500 && muxHoldStep(2500, -1) == 2000 && muxHoldStep(2000, -1) == 1950 && muxHoldStep(0, -1) == MUX_HOLD_MAX && muxHoldStep(MUX_HOLD_MAX, 1) == 0);
      Settings h = s; h.scan_flip = 0; h.mux_hold_us = 11500; rowText(R_MUX_HOLD, h, true, l5, sizeof l5, v5, sizeof v5); CHECK(strcmp(v5, "11.5 ms") == 0);
      h.mux_hold_us = 400; rowText(R_MUX_HOLD, h, true, l5, sizeof l5, v5, sizeof v5); CHECK(strcmp(v5, "400 us") == 0); }
    rowAdjust(R_MUX_LOW, -1, s, true); CHECK(s.mux_low == 1); rowAdjust(R_MUX_LOW, 1, s, true); CHECK(s.mux_low == 2);   // V63ex: 1..64
    for (int i = 0; i < 40; ++i) rowAdjust(R_MUX_HOLD, 1, s, true); CHECK(s.mux_hold_us <= MUX_HOLD_MAX);
    { char l2[24], v2[24]; s.mux_low = 2; rowText(R_MUX_LOW, s, true, l2, sizeof l2, v2, sizeof v2); CHECK(strcmp(v2, "2 rows A8 01") == 0);
      rowText(R_MUX, s, false, l2, sizeof l2, v2, sizeof v2); CHECK(strcmp(v2, "Pulse") == 0); }
    char l[24], v[24];
    s = oldDefaults(); rowText(R_DIVIDER, s, true, l, sizeof l, v, sizeof v); CHECK(strcmp(l, "Divider") == 0 && strcmp(v, "1/1 ~87Hz") == 0);
    rowText(R_SPI_CLOCK, s, true, l, sizeof l, v, sizeof v); CHECK(strcmp(v, "n/a") == 0);
    { // V63ff: every 80 MHz / n clock, ascending, default 400 kHz; the old list's indexes map to the same frequency
      static const char* want[SPI_CLOCK_COUNT] = {"400 kHz", "500 kHz", "800 kHz", "1 MHz", "1.25 MHz", "1.6 MHz", "2 MHz", "2.5 MHz",
        "3.2 MHz", "4 MHz", "4.21 MHz", "4.44 MHz", "4.71 MHz", "5 MHz", "5.33 MHz", "5.71 MHz", "6.15 MHz", "6.67 MHz", "7.27 MHz",
        "8 MHz", "8.89 MHz", "10 MHz", "11.43 MHz", "13.33 MHz", "16 MHz", "20 MHz", "26.67 MHz", "40 MHz", "80 MHz"};
      Settings t = oldDefaults(); CHECK(t.spi_clock == 21 && SPI_CLOCKS[t.spi_clock] == 10000000UL); t.transport = T_SPI;   // V63fg default
      for (uint8_t i = 0; i < SPI_CLOCK_COUNT; ++i) {
        t.spi_clock = i; char l3[24], v3[24]; rowText(R_SPI_CLOCK, t, true, l3, sizeof l3, v3, sizeof v3);
        CHECK(strcmp(v3, want[i]) == 0 && SPI_CLOCKS[i] == 80000000UL / SPI_DIVS[i]);
        if (i) CHECK(SPI_CLOCKS[i] > SPI_CLOCKS[i - 1]);
      }
      static const uint32_t old[8] = {400000UL, 800000UL, 1000000UL, 1250000UL, 2000000UL, 4000000UL, 8000000UL, 16000000UL};
      for (int i = 0; i < 8; ++i) CHECK(SPI_CLOCKS[OLD_CLOCK[i]] == old[i]);
      CHECK(spiI2cRate(400000UL) / 1000 == 128 && spiI2cRate(1250000UL) / 1000 == 401);
      t.spi_clock = 0; CHECK(rowAdjust(R_SPI_CLOCK, -1, t, true) == (CH_RESTART | CH_REINIT) && t.spi_clock == SPI_CLOCK_COUNT - 1);
      CHECK(rowAdjust(R_SPI_CLOCK, 1, t, true) == (CH_RESTART | CH_REINIT) && t.spi_clock == 0 && rowRepeats(R_SPI_CLOCK));
      t.transport = T_I2C; CHECK(rowAdjust(R_SPI_CLOCK, 1, t, true) == CH_NONE);
      t.spi_clock = 200; settingsClamp(t); CHECK(t.spi_clock == spiClockIndexFor(i2cClockHz(t.i2c_clock))); }   // V64ai: derived
    rowText(R_DEMO, s, true, l, sizeof l, v, sizeof v); CHECK(strcmp(v, "0 Shade bands") == 0);
    Settings bad; memset(&bad, 0xFF, sizeof bad); settingsClamp(bad);
    CHECK(bad.bits >= 1 && bad.bits <= 4 && bad.transport < T_COUNT && bad.demo < D_COUNT && bad.divider >= 1 && bad.divider <= 16 && bad.plane_t10 <= PLANE_T10_MAX);
    CHECK(bad.mux_sync <= MUX_PARKW && bad.mux_low >= 1 && bad.mux_low <= 64 && bad.mux_hold_us <= MUX_HOLD_MAX);
  }
  printf("[OLED2] one plane = %zu stream bytes: %.1f ms at the 400 kHz default, %.1f ms at 2 MHz, %.1f ms at 8 MHz\n", onePlane, onePlane * 4 / 400.0, onePlane * 4 / 2000.0, onePlane * 4 / 8000.0);
  printf("oled2_stream_test: %s (%d failed)\n", fails ? "FAIL" : "ok", fails);
  return fails ? 1 : 0;
}
