// V63gm: USB low-speed host protocol layer (firmware/minespclone/src/usb/usb_ls.h): CRCs against published values,
// NRZI + bit stuffing round trips through a simulated wire (device clock off by up to 1.5 %, sampling jitter),
// HID boot report mapping, and the whole enumeration / polling state machine against a simulated keyboard+mouse.
// Run from tests/ui/run.sh, or:
//   g++ -std=gnu++17 -O0 -I. tests/ui/usb_ls_test.cpp -o /tmp/usbls && /tmp/usbls
#include "../../firmware/minespclone/src/usb/usb_ls.h"
#include <cstdio>
#include <cstdlib>
#include <vector>
using namespace usbls;

static int fails = 0;
#define CHECK(c) do { if (!(c)) { ++fails; printf("FAIL line %d: %s\n", __LINE__, #c); } } while (0)

// ---- the wire: line levels at one per bit time -> runs, as the driver would capture them.
// per_q8: the host's bit time in cycles << 8. skew: the device's clock error (0.015 = 1.5 % slow).
// jitter: +- cycles added to each edge the capture loop sees.
static std::vector<uint16_t> wire(const TxStream& s, uint32_t per_q8, double skew, int jitter, unsigned seed) {
  srand(seed);
  std::vector<uint16_t> runs;
  const double per = per_q8 / 256.0 * (1.0 + skew);
  // skip the idle J bits before the packet; the capture starts at the first K
  size_t i = 0; while (i < s.n && s.lvl[i] == LINE_J) ++i;
  double t = 0, lastEdge = 0;
  uint8_t cur = s.lvl[i];
  for (; i < s.n; ++i) {
    if (s.lvl[i] != cur) {
      const double e = t + (jitter ? (rand() % (2 * jitter + 1)) - jitter : 0);
      const uint8_t dp = cur == LINE_K, dm = cur == LINE_J;
      runs.push_back(packRun(dp, dm, (uint32_t)(e - lastEdge + 0.5)));
      lastEdge = e; cur = s.lvl[i];
      if (cur == LINE_SE0) { runs.push_back(packRun(0, 0, (uint32_t)(2 * per))); break; }
    }
    t += per;
  }
  return runs;
}

#include "usb_fake_device.h"

// Runs the host against the device for ms milliseconds (one transaction per ms, like the driver).
static void run(Host& h, FakeDevice& d, uint32_t& now, uint32_t ms, bool* resetSeen = nullptr) {
  for (uint32_t end = now + ms; now < end; ++now) {
    Xfer x; const uint8_t a = h.step(now, x);
    if (a == ACT_RESET_ON) { d.addr = 0; d.configured = 0; d.ep_toggle[1] = d.ep_toggle[2] = 0; if (resetSeen) *resetSeen = true; }
    if (a == ACT_XFER) {
      // every transaction also goes through the bit level once: build, wire, decode must agree
      TxStream s; buildXfer(x, s); CHECK(!s.overflow && s.n <= TX_MAX);
      h.onResult(d.handle(x), now);
    }
  }
}

int main() {
  // 1. CRCs. CRC-16/USB check value for "123456789" is 0xB4C8; the CRC-5/USB register, run over the same nine
  //    bytes, gives the catalog check 0x19. The classic GET_DESCRIPTOR(device, 64) setup packet ends DD 94, and
  //    SETUP to address 0 / endpoint 0 is 2D 00 10.
  { const uint8_t s9[] = {'1', '2', '3', '4', '5', '6', '7', '8', '9'};
    CHECK(crc16(s9, 9) == 0xB4C8);
    uint8_t c = 0x1F;
    for (uint8_t byte : s9) for (int i = 0; i < 8; ++i) { const uint8_t fb = (uint8_t)((c ^ (byte >> i)) & 1); c >>= 1; if (fb) c ^= 0x14; }
    CHECK((uint8_t)(~c & 0x1F) == 0x19);
    const uint8_t get[] = {0x80, 0x06, 0x00, 0x01, 0x00, 0x00, 0x40, 0x00};
    CHECK(crc16(get, 8) == 0x94DD);
    CHECK(crc5(0) == 0x02); }
  { TxStream s; s.n = 0; s.overflow = false; txToken(s, PID_SETUP, 0, 0);
    const auto runs = wire(s, 13653, 0, 0, 1);
    uint8_t b[8], nb = 0; CHECK(decodeRaw(runs.data(), (uint8_t)runs.size(), 13653, b, 8, nb) == RX_OK);
    CHECK(nb == 4 && b[0] == 0x80 && b[1] == 0x2D && b[2] == 0x00 && b[3] == 0x10);
    CHECK(s.lvl[0] == LINE_K && s.lvl[1] == LINE_J && s.lvl[7] == LINE_K && s.lvl[s.n - 1] == LINE_J && s.lvl[s.n - 2] == LINE_SE0); }

  // 2. Every PID is self-checking; the handshake/data split in classify().
  for (uint8_t p : {PID_OUT, PID_IN, PID_SETUP, PID_DATA0, PID_DATA1, PID_ACK, PID_NAK, PID_STALL}) CHECK(pidValid(p));
  CHECK(!pidValid(0x00) && !pidValid(0xD3));

  // 3. Round trips through the wire: 2000 random DATA packets (lengths 0..8, many 0xFF to force stuffing) at
  //    80 and 160 MHz, device clock -1.5 % .. +1.5 %, +-10 cycles of edge jitter.
  { int bad = 0, total = 0;
    for (uint32_t per : {13653u, 27307u})
      for (double skew : {-0.015, -0.007, 0.0, 0.007, 0.015})
        for (int k = 0; k < 200; ++k) {
          uint8_t d[8]; const uint8_t n = (uint8_t)(k % 9);
          for (int i = 0; i < 8; ++i) d[i] = (k & 1) ? 0xFF : (uint8_t)rand();
          TxStream s; s.n = 0; s.overflow = false; txData(s, (k & 2) ? PID_DATA1 : PID_DATA0, d, n);
          if (s.overflow) { ++bad; continue; }
          const auto runs = wire(s, per, skew, 10, (unsigned)(k * 7 + per));
          RxPacket p; decode(runs.data(), (uint8_t)runs.size(), per, p); ++total;
          if (p.status != RX_OK || p.len != n || memcmp(p.data, d, n) != 0 || p.pid != ((k & 2) ? PID_DATA1 : PID_DATA0)) ++bad;
        }
    CHECK(bad == 0 && total == 2000);
    printf("[USB-LS] %d DATA packets through the wire, %d bad\n", total, bad); }
  // the worst case fits the buffers: SETUP + 8 x 0xFF
  { Xfer x{}; x.kind = XK_SETUP; x.pid = PID_DATA0; x.len = 8; memset(x.data, 0xFF, 8);
    TxStream s; buildXfer(x, s); CHECK(!s.overflow);
    TxStream d; d.n = 0; d.overflow = false; uint8_t ff[8]; memset(ff, 0xFF, 8); txData(d, PID_DATA1, ff, 8);
    CHECK(wire(d, 27307, 0, 0, 3).size() <= RUNS_MAX); }
  // corruption is caught: one flipped bit level -> CRC, stuff or glitch error, never a wrong "OK"
  { int caught = 0, wrong = 0;
    for (int k = 0; k < 300; ++k) {
      uint8_t d[8]; for (int i = 0; i < 8; ++i) d[i] = (uint8_t)(rand());
      TxStream s; s.n = 0; s.overflow = false; txData(s, PID_DATA0, d, 8);
      const int at = 9 + rand() % (s.n - 13);            // inside the packet, after SYNC, before the EOP
      if (s.lvl[at] == LINE_SE0) continue;
      s.lvl[at] = s.lvl[at] == LINE_J ? LINE_K : LINE_J;
      const auto runs = wire(s, 13653, 0, 0, 5);
      RxPacket p; decode(runs.data(), (uint8_t)runs.size(), 13653, p);
      if (p.status != RX_OK) ++caught; else if (memcmp(p.data, d, 8) != 0) ++wrong;
    }
    CHECK(wrong == 0 && caught > 250); }
  // a capture that ends without an EOP, or a glitch run, is refused
  { const uint16_t r1[] = {packRun(1, 0, 53), packRun(0, 1, 53)}; RxPacket p; decode(r1, 2, 13653, p); CHECK(p.status == RX_NOEOP);
    const uint16_t r2[] = {packRun(1, 0, 10), packRun(0, 0, 106)}; decode(r2, 2, 13653, p); CHECK(p.status == RX_GLITCH); }

  // 4. HID boot reports -> key bits / presses / mouse.
  { HidState h{};
    const uint8_t r1[8] = {0x02, 0, 0x1A, 0x2C, 0, 0, 0, 0};        // Shift + W + Space
    hidKeyboard(h, r1, 8); CHECK(h.keys == (KEYBIT_W | KEYBIT_JUMP | KEYBIT_SPRINT) && h.presses == 0);
    const uint8_t r2[8] = {0, 0, 0x1A, 0x08, 0, 0, 0, 0};           // W still down, E pressed
    hidKeyboard(h, r2, 8); CHECK(h.keys == KEYBIT_W && h.presses == PRESS_MINE);
    h.presses = 0; hidKeyboard(h, r2, 8); CHECK(h.presses == 0);    // held, not pressed again
    const uint8_t roll[8] = {0, 0, 1, 1, 1, 1, 1, 1}; hidKeyboard(h, roll, 8); CHECK(h.keys == KEYBIT_W);   // ignored
    const uint8_t r3[8] = {0, 0, 0x29, 0x1F, 0x52, 0, 0, 0}; hidKeyboard(h, r3, 8);
    CHECK(h.keys == KEYBIT_UP && h.presses == (PRESS_MENU | PRESS_BLOCK2));
    h.presses = 0; const uint8_t r4[8] = {0, 0, 0x21, 0x22, 0, 0, 0, 0}; hidKeyboard(h, r4, 8);   // V63hk: 4 glass, 5 cactus
    CHECK(h.presses == (PRESS_BLOCK4 | PRESS_BLOCK5));
    const uint8_t m1[4] = {1, 5, (uint8_t)-3, 0}; hidMouse(h, m1, 4);
    const uint8_t m2[4] = {3, (uint8_t)-2, 1, 0}; hidMouse(h, m2, 4);
    CHECK(h.mouse_dx == 3 && h.mouse_dy == -2 && (h.presses & (PRESS_MINE | PRESS_PLACE)) == (PRESS_MINE | PRESS_PLACE)); }

  // 5. The state machine against the simulated keyboard+mouse: reset, enumerate, configure, poll.
  { Host h; FakeDevice d; uint32_t now = 1000; bool reset = false;
    h.start(now); run(h, d, now, 400, &reset);
    CHECK(reset && h.st == ST_RUN && h.event == EV_READY && h.vid == 0x046D && h.pid == 0xC534);
    CHECK(h.n_ep == 2 && h.kindMask() == 3 && d.addr == DEV_ADDR && d.configured == 1 && d.proto_requests == 2);
    d.kbd_q.push_back({0, 0, 0x1A, 0, 0, 0, 0, 0}); run(h, d, now, 30); CHECK(h.hid.keys == KEYBIT_W);
    d.kbd_q.push_back({0, 0, 0x1A, 0x14, 0, 0, 0, 0}); run(h, d, now, 30); CHECK((h.hid.presses & PRESS_PLACE) && h.hid.keys == KEYBIT_W);
    d.mouse_q.push_back({0, 10, 4, 0}); d.mouse_q.push_back({1, 10, 4, 0}); run(h, d, now, 60);
    CHECK(h.hid.mouse_dx == 20 && h.hid.mouse_dy == 8 && (h.hid.presses & PRESS_MINE));
    // a lost ACK: the device sends the same report again with the same toggle; it must count once
    h.hid.mouse_dx = 0; d.lose_ack_once = true; d.mouse_q.push_back({0, 7, 0, 0}); run(h, d, now, 60);
    CHECK(h.hid.mouse_dx == 7);
    d.kbd_q.push_back({0, 0, 0, 0, 0, 0, 0, 0}); run(h, d, now, 30); CHECK(h.hid.keys == 0);
    // unplugged: the host notices, backs off, and finds it again when it comes back
    d.present = false; run(h, d, now, 300); CHECK(h.st == ST_BACKOFF && h.event == EV_LOST && h.hid.keys == 0);
    d.present = true; d.addr = 0; d.configured = 0; run(h, d, now, 2500); CHECK(h.st == ST_RUN); }
  // keyboard only, it STALLs SET_PROTOCOL (some do), and the bus NAKs / drops packets now and then
  { Host h; FakeDevice d; d.mouse = false; d.stall_proto_kbd = true; d.nak_every = 3; d.drop_every = 7; uint32_t now = 50;
    h.start(now); run(h, d, now, 2000);
    CHECK(h.st == ST_RUN && h.n_ep == 1 && h.kindMask() == 1); }
  // nothing answers: it keeps trying, slowly
  { Host h; FakeDevice d; d.present = false; uint32_t now = 0; int resets = 0;
    h.start(now);
    for (; now < 10000; ++now) { Xfer x; const uint8_t a = h.step(now, x); if (a == ACT_RESET_ON) ++resets; if (a == ACT_XFER) h.onResult(d.handle(x), now); }
    CHECK(h.st != ST_RUN && h.event == EV_FAILED && resets >= 4 && resets <= 8); }

  printf("[USB-LS] %s (%d failed)\n", fails ? "FAIL" : "ok", fails);
  return fails ? 1 : 0;
}
