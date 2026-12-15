#pragma once
// V63gm: USB 1.1 low-speed (1.5 Mbit/s) host, protocol layer. Platform independent: no Arduino, no registers.
// tests/ui/usb_ls_test.cpp runs all of it on the host. usb_host.h is the ESP8266 driver that moves the bits.
//
// Written for Minespclone from the USB 1.1 and HID 1.11 specifications. The idea of a bit-banged low-speed
// host on the ESP8266 came from sdima1357/esp8266_usb_soft_host (AGPL-3.0); none of its code is used here.
//
// What it does: one device (no hubs), control transfers on endpoint 0 for enumeration, then interrupt IN
// polling of up to two HID boot-protocol endpoints (keyboard, mouse; a combo device has both).
//
// The split with the driver: the FSM (Host) asks for one transaction at a time (Xfer). The driver turns it into
// line levels (buildXfer), sends them from its interrupt, captures the reply as runs (line, CPU cycles), ACKs a
// data packet at once (there is no time to decode first), and hands the runs back. classify() decodes them in
// the main loop, and Host::onResult() moves on.
#include <stdint.h>
#include <string.h>

namespace usbls {

// ---------------------------------------------------------------------------------------------------------------
// Line states. Low speed: J = D- high, K = D+ high, SE0 = both low (end of packet, bus reset).
enum : uint8_t { LINE_SE0 = 0, LINE_J = 1, LINE_K = 2, LINE_SE1 = 3 };

// PID bytes as sent (4-bit PID in the low nibble, its complement in the high nibble).
enum : uint8_t { PID_OUT = 0xE1, PID_IN = 0x69, PID_SETUP = 0x2D, PID_DATA0 = 0xC3, PID_DATA1 = 0x4B,
                 PID_ACK = 0xD2, PID_NAK = 0x5A, PID_STALL = 0x1E };

// Token CRC: x^5 + x^2 + 1 over the 11 bits (address, endpoint), LSB first, preset to ones, sent inverted.
static inline uint8_t crc5(uint16_t v11) {
  uint8_t c = 0x1F;
  for (int i = 0; i < 11; ++i) {
    const uint8_t fb = (uint8_t)((c ^ (v11 >> i)) & 1);
    c >>= 1;
    if (fb) c ^= 0x14;                               // 0x05 bit-reversed in 5 bits
  }
  return (uint8_t)(~c & 0x1F);
}
// Data CRC: x^16 + x^15 + x^2 + 1, LSB first, preset to ones, sent inverted, low byte first.
static inline uint16_t crc16(const uint8_t* p, uint8_t n) {
  uint16_t c = 0xFFFF;
  for (uint8_t i = 0; i < n; ++i) {
    c ^= p[i];
    for (int k = 0; k < 8; ++k) c = (c & 1) ? (uint16_t)((c >> 1) ^ 0xA001) : (uint16_t)(c >> 1);
  }
  return (uint16_t)~c;
}
static inline bool pidValid(uint8_t pid) { return ((pid ^ (pid >> 4)) & 0x0F) == 0x0F; }

// ---------------------------------------------------------------------------------------------------------------
// Transmit: line levels, one byte per bit time, NRZI-coded and bit-stuffed, each packet closed by an EOP.
static const uint8_t TX_MAX = 168;                    // SETUP token + gap + 8-byte DATA0, worst-case stuffing
struct TxStream { uint8_t n; bool overflow; uint8_t lvl[TX_MAX]; };

struct TxWriter {
  TxStream& s; uint8_t cur; uint8_t ones;
  explicit TxWriter(TxStream& out) : s(out), cur(LINE_J), ones(0) {}
  void put(uint8_t line) { if (s.n < TX_MAX) s.lvl[s.n++] = line; else s.overflow = true; }
  void sendBit(uint8_t b) {                           // NRZI: 0 = change, 1 = stay; six 1s get a stuffed 0
    if (!b) cur = cur == LINE_J ? LINE_K : LINE_J;
    put(cur);
    if (b) { if (++ones == 6) { cur = cur == LINE_J ? LINE_K : LINE_J; put(cur); ones = 0; } }
    else ones = 0;
  }
  void sendByte(uint8_t v) { for (int i = 0; i < 8; ++i) sendBit((uint8_t)((v >> i) & 1)); }
  void begin() { cur = LINE_J; ones = 0; sendByte(0x80); }   // SYNC: KJKJKJKK
  void end() { put(LINE_SE0); put(LINE_SE0); put(LINE_J); cur = LINE_J; ones = 0; }
  void idle(uint8_t bits) { for (uint8_t i = 0; i < bits; ++i) put(LINE_J); }
};

static inline void txToken(TxStream& s, uint8_t pid, uint8_t addr, uint8_t ep) {
  TxWriter w(s);
  const uint16_t v = (uint16_t)((addr & 0x7F) | ((ep & 0x0F) << 7));
  const uint16_t t = (uint16_t)(v | (crc5(v) << 11));
  w.begin(); w.sendByte(pid); w.sendByte((uint8_t)t); w.sendByte((uint8_t)(t >> 8)); w.end();
}
static inline void txData(TxStream& s, uint8_t pid, const uint8_t* d, uint8_t len) {
  TxWriter w(s);
  const uint16_t c = crc16(d, len);
  w.begin(); w.sendByte(pid);
  for (uint8_t i = 0; i < len; ++i) w.sendByte(d[i]);
  w.sendByte((uint8_t)c); w.sendByte((uint8_t)(c >> 8)); w.end();
}
static inline void txHandshake(TxStream& s, uint8_t pid) { TxWriter w(s); w.begin(); w.sendByte(pid); w.end(); }
static inline void txIdle(TxStream& s, uint8_t bits) { TxWriter w(s); w.idle(bits); }

// ---------------------------------------------------------------------------------------------------------------
// Receive: the driver records runs, one uint16 each: bit 15 = D+, bit 14 = D-, bits 0..13 = CPU cycles the line
// held that state (saturating). The first run is the first K of SYNC; the last is the SE0 of the EOP.
static const uint8_t RUNS_MAX = 120;                  // 8-byte DATA packet, worst-case stuffing, plus EOP
static inline uint16_t packRun(uint8_t dp, uint8_t dm, uint32_t cycles) {
  return (uint16_t)((dp ? 0x8000u : 0u) | (dm ? 0x4000u : 0u) | (cycles > 0x3FFF ? 0x3FFFu : cycles));
}
static inline uint8_t runLine(uint16_t r) { return (uint8_t)(((r >> 15) & 1) ? (((r >> 14) & 1) ? LINE_SE1 : LINE_K)
                                                                            : (((r >> 14) & 1) ? LINE_J : LINE_SE0)); }

enum : uint8_t { RX_OK = 0, RX_EMPTY, RX_GLITCH, RX_STUFF, RX_NOEOP, RX_SYNC, RX_PID, RX_CRC, RX_LONG, RX_SHORT };
struct RxPacket { uint8_t status, pid, len; uint8_t data[8]; };

// Runs -> bytes (SYNC first), undoing NRZI and bit stuffing. per_q8 = CPU cycles per bit time << 8 (80 MHz:
// 13653, 160 MHz: 27307). Each run is rounded to whole bit times on its own, so the device's clock (low speed
// allows 1.5 % off) cannot add up: a run is at most 7 bits long, thanks to stuffing.
static inline uint8_t decodeRaw(const uint16_t* runs, uint8_t n, uint32_t per_q8, uint8_t* bytes, uint8_t cap, uint8_t& nb) {
  nb = 0;
  if (!n) return RX_EMPTY;
  uint8_t acc = 0, nbits = 0, ones = 0, prev = LINE_J;
  for (uint8_t i = 0; i < n; ++i) {
    const uint8_t line = runLine(runs[i]);
    if (line == LINE_SE0) return RX_OK;               // EOP (a few leftover bits before it are dribble: ignored)
    if (line == LINE_SE1 || line == prev) return RX_GLITCH;
    const uint32_t cyc = (uint32_t)(runs[i] & 0x3FFF);
    const uint32_t bits = (cyc * 256u + per_q8 / 2u) / per_q8;
    if (bits == 0) return RX_GLITCH;
    if (bits > 7) return RX_STUFF;                    // more than six 1s in a row
    for (uint32_t k = 0; k < bits; ++k) {
      const uint8_t b = k == 0 ? 0 : 1;              // the change is a 0, each bit time after it a 1
      if (ones == 6) { if (b) return RX_STUFF; ones = 0; continue; }   // drop the stuffed 0
      ones = b ? (uint8_t)(ones + 1) : 0;
      acc = (uint8_t)(acc | (b << nbits));
      if (++nbits == 8) { if (nb >= cap) return RX_LONG; bytes[nb++] = acc; acc = 0; nbits = 0; }
    }
    prev = line;
  }
  return RX_NOEOP;
}
static inline void decode(const uint16_t* runs, uint8_t n, uint32_t per_q8, RxPacket& out) {
  out.status = RX_EMPTY; out.pid = 0; out.len = 0;
  uint8_t bytes[12]; uint8_t nb = 0;
  const uint8_t st = decodeRaw(runs, n, per_q8, bytes, sizeof bytes, nb);
  if (st != RX_OK) { out.status = st; return; }
  if (nb < 2 || bytes[0] != 0x80) { out.status = RX_SYNC; return; }
  if (!pidValid(bytes[1])) { out.status = RX_PID; return; }
  out.pid = bytes[1];
  if (nb == 2) { out.status = RX_OK; return; }       // handshake
  if (nb < 4) { out.status = RX_SHORT; return; }
  const uint8_t len = (uint8_t)(nb - 4);
  if (len > 8) { out.status = RX_LONG; return; }
  if (crc16(bytes + 2, len) != (uint16_t)(bytes[nb - 2] | (bytes[nb - 1] << 8))) { out.status = RX_CRC; return; }
  memcpy(out.data, bytes + 2, len); out.len = len; out.status = RX_OK;
}

// ---------------------------------------------------------------------------------------------------------------
// One transaction, as the FSM asks for it and gets its outcome.
enum : uint8_t { XK_SETUP = 0, XK_IN, XK_OUT };
struct Xfer { uint8_t kind, addr, ep, pid, len; uint8_t data[8]; };
enum : uint8_t { XS_ACK = 0, XS_NAK, XS_STALL, XS_DATA, XS_TIMEOUT, XS_ERROR };
struct XResult { uint8_t status, pid, len, rx; uint8_t data[8]; };

// The whole host-to-device part of a transaction: token, and for SETUP / OUT the data packet two bit times later.
static inline void buildXfer(const Xfer& x, TxStream& s) {
  s.n = 0; s.overflow = false;
  const uint8_t tok = x.kind == XK_SETUP ? PID_SETUP : x.kind == XK_IN ? PID_IN : PID_OUT;
  txToken(s, tok, x.addr, x.ep);
  if (x.kind != XK_IN) { txIdle(s, 2); txData(s, x.pid, x.data, x.len); }
}
// cap_timeout: the driver saw no reply. A data packet that decodes badly was ACKed anyway (the driver cannot
// wait); for an interrupt IN that loses one report, and the next report (keyboards repeat theirs) puts it right.
static inline void classify(const Xfer& x, bool cap_timeout, const uint16_t* runs, uint8_t n, uint32_t per_q8,
                            XResult& r) {
  r.status = XS_ERROR; r.pid = 0; r.len = 0; r.rx = RX_EMPTY;
  if (cap_timeout) { r.status = XS_TIMEOUT; return; }
  RxPacket p; decode(runs, n, per_q8, p); r.rx = p.status;
  if (p.status != RX_OK) return;
  r.pid = p.pid;
  if (p.pid == PID_NAK) r.status = XS_NAK;
  else if (p.pid == PID_STALL) r.status = XS_STALL;
  else if (p.pid == PID_ACK) r.status = x.kind == XK_IN ? XS_ERROR : XS_ACK;
  else if (p.pid == PID_DATA0 || p.pid == PID_DATA1) {
    if (x.kind != XK_IN) return;
    r.status = XS_DATA; r.len = p.len; memcpy(r.data, p.data, p.len);
  }
}

// ---------------------------------------------------------------------------------------------------------------
// HID boot reports -> Minespclone input. Key bits are the web controller's (server.h KEY_BITS), so menus and
// gameplay read a USB keyboard exactly like the browser one.
enum : uint16_t { KEYBIT_W = 1, KEYBIT_S = 2, KEYBIT_A = 4, KEYBIT_D = 8, KEYBIT_JUMP = 16, KEYBIT_SPRINT = 32,
                  KEYBIT_LEFT = 64, KEYBIT_RIGHT = 128, KEYBIT_UP = 256, KEYBIT_DOWN = 512 };
enum : uint8_t { PRESS_MINE = 1, PRESS_PLACE = 2, PRESS_MENU = 4, PRESS_BLOCK1 = 8, PRESS_BLOCK2 = 16, PRESS_BLOCK3 = 32,
                 PRESS_BLOCK4 = 64, PRESS_BLOCK5 = 128 };   // V63hk: 4 glass, 5 cactus
struct HidState {
  uint16_t keys;                                      // held keys, KEYBIT_*
  uint8_t presses;                                    // PRESS_* since the input side last took them
  uint8_t prev_keys[6], prev_buttons;
  int32_t mouse_dx, mouse_dy;                         // counts since last taken (+x right, +y down)
};
static inline uint16_t hidKeyBit(uint8_t usage) {
  switch (usage) {
    case 0x1A: return KEYBIT_W;      case 0x16: return KEYBIT_S;     case 0x04: return KEYBIT_A;  case 0x07: return KEYBIT_D;
    case 0x2C: case 0x28: return KEYBIT_JUMP;                         // Space, Enter (menus: select)
    case 0x50: return KEYBIT_LEFT;   case 0x4F: return KEYBIT_RIGHT;
    case 0x52: return KEYBIT_UP;     case 0x51: return KEYBIT_DOWN;
    default: return 0;
  }
}
static inline uint8_t hidPressBit(uint8_t usage) {
  switch (usage) {
    case 0x08: return PRESS_MINE;    case 0x14: return PRESS_PLACE;  // E, Q
    case 0x10: case 0x29: return PRESS_MENU;                          // M, Esc
    case 0x1E: return PRESS_BLOCK1;  case 0x1F: return PRESS_BLOCK2; case 0x20: return PRESS_BLOCK3;
    case 0x21: return PRESS_BLOCK4;  case 0x22: return PRESS_BLOCK5;                                  // V63hk: 4, 5
    default: return 0;
  }
}
// Boot keyboard: [modifiers, reserved, six key usages]. All 0x01 = too many keys down (phantom state): ignored.
static inline void hidKeyboard(HidState& h, const uint8_t* r, uint8_t len) {
  if (len < 3) return;
  const uint8_t nk = (uint8_t)(len - 2 > 6 ? 6 : len - 2);
  if (r[2] == 0x01) return;
  uint16_t keys = (r[0] & 0x22) ? KEYBIT_SPRINT : 0;  // either Shift
  uint8_t now[6] = {0, 0, 0, 0, 0, 0};
  for (uint8_t i = 0; i < nk; ++i) {
    const uint8_t u = r[2 + i]; now[i] = u;
    if (u < 4) continue;
    keys |= hidKeyBit(u);
    bool was = false;
    for (uint8_t k = 0; k < 6; ++k) was |= h.prev_keys[k] == u;
    if (!was) h.presses |= hidPressBit(u);
  }
  memcpy(h.prev_keys, now, 6);
  h.keys = keys;
}
// Boot mouse: [buttons, dx, dy, ...]. Left = mine, right = place (as the web controller's pointer lock).
static inline void hidMouse(HidState& h, const uint8_t* r, uint8_t len) {
  if (len < 3) return;
  const uint8_t down = (uint8_t)(r[0] & ~h.prev_buttons);
  if (down & 1) h.presses |= PRESS_MINE;
  if (down & 2) h.presses |= PRESS_PLACE;
  h.prev_buttons = r[0];
  h.mouse_dx += (int8_t)r[1]; h.mouse_dy += (int8_t)r[2];
}

// ---------------------------------------------------------------------------------------------------------------
// The host state machine: reset, enumerate, configure, poll.
enum : uint8_t { ACT_NONE = 0, ACT_XFER, ACT_RESET_ON, ACT_RESET_OFF };
enum : uint8_t { ST_OFF = 0, ST_RESET, ST_RESET_HOLD, ST_SETTLE, ST_DEV_DESC, ST_SET_ADDR, ST_ADDR_WAIT, ST_CFG9, ST_CFG, ST_SET_CFG,
                 ST_SET_PROTO, ST_RUN, ST_BACKOFF };
enum : uint8_t { EV_NONE = 0, EV_READY, EV_LOST, EV_FAILED, EV_NO_HID };
enum : uint8_t { PROTO_OTHER = 0, PROTO_KEYBOARD = 1, PROTO_MOUSE = 2 };

static const uint8_t DEV_ADDR = 1;
static const uint32_t RESET_MS = 20, SETTLE_MS = 40, ADDR_WAIT_MS = 10, BACKOFF_MS = 1500, NO_HID_BACKOFF_MS = 10000;
static const uint8_t MAX_EPS = 2, CFG_BUF = 96;

struct Ep { uint8_t num, iface, sub, proto, interval, toggle; uint32_t due; };

struct Host {
  uint8_t st = ST_OFF, event = EV_NONE;
  uint32_t t0 = 0, backoff = BACKOFF_MS;              // when the current stage started; ST_BACKOFF length
  // the control transfer in progress
  uint8_t setup[8]; uint16_t want = 0, got = 0; uint8_t phase = 0, toggle = 0, addr = 0;
  uint16_t naks = 0; uint8_t fails = 0;
  uint8_t buf[CFG_BUF];
  // the device
  uint16_t vid = 0, pid = 0; uint8_t cfg_value = 0, cfg_len = 0, n_ep = 0, proto_i = 0, poll_i = 0, run_errors = 0;
  Ep ep[MAX_EPS];
  HidState hid;
  uint8_t last_fail_st = 0, last_fail_status = 0;
  Xfer cur;

  enum : uint8_t { CP_SETUP = 0, CP_DATA, CP_STATUS, CP_DONE, CP_FAILED };

  void start(uint32_t now) { st = ST_RESET; t0 = now; event = EV_NONE; memset(&hid, 0, sizeof hid); }
  void stop() { st = ST_OFF; n_ep = 0; memset(&hid, 0, sizeof hid); }
  bool running() const { return st == ST_RUN; }

  void ctrlBegin(uint8_t type, uint8_t req, uint16_t value, uint16_t index, uint16_t length, uint8_t address) {
    setup[0] = type; setup[1] = req; setup[2] = (uint8_t)value; setup[3] = (uint8_t)(value >> 8);
    setup[4] = (uint8_t)index; setup[5] = (uint8_t)(index >> 8); setup[6] = (uint8_t)length; setup[7] = (uint8_t)(length >> 8);
    want = length > CFG_BUF ? CFG_BUF : length; got = 0; phase = CP_SETUP; toggle = 0; addr = address; naks = 0; fails = 0;
  }
  void getDescriptor(uint8_t type, uint16_t length, uint8_t address) { ctrlBegin(0x80, 6, (uint16_t)(type << 8), 0, length, address); }

  void ctrlXfer(Xfer& x) {
    memset(&x, 0, sizeof x); x.addr = addr; x.ep = 0;
    if (phase == CP_SETUP) { x.kind = XK_SETUP; x.pid = PID_DATA0; x.len = 8; memcpy(x.data, setup, 8); }
    else if (phase == CP_DATA) x.kind = XK_IN;
    else if ((setup[0] & 0x80) && want) { x.kind = XK_OUT; x.pid = PID_DATA1; x.len = 0; }   // status after IN data
    else x.kind = XK_IN;                               // status of a no-data request: zero-length DATA1 in
  }
  // Moves the control transfer on. Returns CP_DONE / CP_FAILED when it ends, else the phase it is in.
  uint8_t ctrlResult(const XResult& r) {
    if (r.status == XS_NAK) { if (++naks > 400) phase = CP_FAILED; return phase; }
    if (r.status == XS_STALL) { phase = CP_FAILED; return phase; }
    if (r.status == XS_TIMEOUT || r.status == XS_ERROR) { if (++fails > 4) phase = CP_FAILED; return phase; }
    fails = 0; naks = 0;
    if (phase == CP_SETUP) { if (r.status == XS_ACK) { phase = want ? CP_DATA : CP_STATUS; toggle = 1; } return phase; }
    if (phase == CP_DATA) {
      if (r.status != XS_DATA) return phase;
      if ((r.pid == PID_DATA1) != (toggle == 1)) return phase;   // a repeat of a packet we already have
      const uint8_t take = (uint8_t)(r.len > want - got ? want - got : r.len);
      memcpy(buf + got, r.data, take); got = (uint16_t)(got + take); toggle ^= 1;
      if (r.len < 8 || got >= want) phase = CP_STATUS;
      return phase;
    }
    if (phase == CP_STATUS) {
      const bool ok = (setup[0] & 0x80) && want ? r.status == XS_ACK : (r.status == XS_DATA && r.len == 0);
      if (ok) phase = CP_DONE;
      return phase;
    }
    return phase;
  }

  void fail(uint32_t now, uint8_t status) {
    last_fail_st = st; last_fail_status = status; event = st == ST_RUN ? EV_LOST : EV_FAILED;
    st = ST_BACKOFF; t0 = now; backoff = BACKOFF_MS; n_ep = 0; memset(&hid, 0, sizeof hid);
  }
  // Finds up to two HID interrupt-IN endpoints in the configuration descriptor (buf, cfg_len bytes).
  void parseConfig() {
    n_ep = 0; cfg_value = cfg_len >= 6 ? buf[5] : 1;
    uint8_t cls = 0, sub = 0, proto = 0, iface = 0;
    for (uint16_t i = 0; i + 2 <= cfg_len;) {
      const uint8_t l = buf[i], type = buf[i + 1];
      if (l < 2 || i + l > cfg_len) break;
      if (type == 4 && l >= 9) { iface = buf[i + 2]; cls = buf[i + 5]; sub = buf[i + 6]; proto = buf[i + 7]; }
      else if (type == 5 && l >= 7 && cls == 3 && (buf[i + 2] & 0x80) && (buf[i + 3] & 3) == 3 && n_ep < MAX_EPS) {
        Ep& e = ep[n_ep++];
        e.num = (uint8_t)(buf[i + 2] & 0x0F); e.iface = iface; e.sub = sub;
        e.proto = sub == 1 && (proto == 1 || proto == 2) ? proto : (uint8_t)PROTO_OTHER;
        e.interval = buf[i + 6] < 10 ? 10 : buf[i + 6]; e.toggle = 0; e.due = 0;
      }
      i = (uint16_t)(i + l);
    }
  }
  bool nextProtoIface() {                              // the next boot-subclass interface to put in boot protocol
    while (proto_i < n_ep && ep[proto_i].sub != 1) ++proto_i;
    return proto_i < n_ep;
  }

  // Called by the driver whenever it is idle. Fills x for ACT_XFER.
  uint8_t step(uint32_t now, Xfer& x) {
    switch (st) {
      case ST_OFF: return ACT_NONE;
      case ST_RESET: st = ST_RESET_HOLD; t0 = now; return ACT_RESET_ON;          // SE0 on the bus...
      case ST_RESET_HOLD:
        if (now - t0 < RESET_MS) return ACT_NONE;
        st = ST_SETTLE; t0 = now; return ACT_RESET_OFF;                         // ...for 20 ms, then keep-alives
      case ST_SETTLE:
        if (now - t0 < SETTLE_MS) return ACT_NONE;
        st = ST_DEV_DESC; getDescriptor(1, 18, 0); break;
      case ST_ADDR_WAIT:
        if (now - t0 < ADDR_WAIT_MS) return ACT_NONE;
        st = ST_CFG9; getDescriptor(2, 9, DEV_ADDR); break;
      case ST_RUN: {
        for (uint8_t k = 0; k < n_ep; ++k) {
          const uint8_t i = (uint8_t)((poll_i + k) % n_ep);
          if ((int32_t)(now - ep[i].due) < 0) continue;
          poll_i = (uint8_t)((i + 1) % n_ep);
          memset(&x, 0, sizeof x); x.kind = XK_IN; x.addr = DEV_ADDR; x.ep = ep[i].num; x.pid = (uint8_t)i;   // pid: which ep
          cur = x; return ACT_XFER;
        }
        return ACT_NONE;
      }
      case ST_BACKOFF:
        if (now - t0 < backoff) return ACT_NONE;
        st = ST_RESET; t0 = now; return ACT_NONE;
      default: break;
    }
    ctrlXfer(x); cur = x; return ACT_XFER;
  }

  void onResult(const XResult& r, uint32_t now) {
    if (st == ST_RUN) {
      Ep& e = ep[cur.pid < n_ep ? cur.pid : 0];
      e.due = now + e.interval;
      if (r.status == XS_NAK) { run_errors = 0; return; }
      if (r.status == XS_DATA) {
        run_errors = 0;
        if ((r.pid == PID_DATA1) != (e.toggle == 1)) return;   // repeat (our ACK was lost): already have it
        e.toggle ^= 1;
        if (e.proto == PROTO_KEYBOARD) hidKeyboard(hid, r.data, r.len);
        else if (e.proto == PROTO_MOUSE) hidMouse(hid, r.data, r.len);
        return;
      }
      if (r.status == XS_STALL) { e.due = now + 1000; return; }
      if (++run_errors >= 8) fail(now, r.status);     // unplugged, or it stopped answering
      return;
    }
    const uint8_t ph = ctrlResult(r);
    if (ph == CP_FAILED) {
      if (st == ST_SET_PROTO) { ++proto_i; advanceProto(now); return; }   // optional request: refused is fine
      fail(now, r.status); return;
    }
    if (ph != CP_DONE) return;
    switch (st) {
      case ST_DEV_DESC:
        if (got >= 12) { vid = (uint16_t)(buf[8] | (buf[9] << 8)); pid = (uint16_t)(buf[10] | (buf[11] << 8)); }
        st = ST_SET_ADDR; ctrlBegin(0x00, 5, DEV_ADDR, 0, 0, 0); break;
      case ST_SET_ADDR: st = ST_ADDR_WAIT; t0 = now; break;
      case ST_CFG9: {
        const uint16_t total = got >= 4 ? (uint16_t)(buf[2] | (buf[3] << 8)) : 9;
        st = ST_CFG; getDescriptor(2, total < 9 ? 9 : total, DEV_ADDR); break;
      }
      case ST_CFG:
        cfg_len = (uint8_t)got; parseConfig();
        st = ST_SET_CFG; ctrlBegin(0x00, 9, cfg_value, 0, 0, DEV_ADDR); break;
      case ST_SET_CFG: proto_i = 0; advanceProto(now); break;
      case ST_SET_PROTO: ++proto_i; advanceProto(now); break;
      default: break;
    }
  }
  void advanceProto(uint32_t now) {
    if (nextProtoIface()) { st = ST_SET_PROTO; ctrlBegin(0x21, 0x0B, 0, ep[proto_i].iface, 0, DEV_ADDR); return; }
    uint8_t used = 0;
    for (uint8_t i = 0; i < n_ep; ++i) { used |= ep[i].proto != PROTO_OTHER; ep[i].due = now; ep[i].toggle = 0; }
    if (!used) { event = EV_NO_HID; st = ST_BACKOFF; t0 = now; backoff = NO_HID_BACKOFF_MS; n_ep = 0; return; }
    st = ST_RUN; poll_i = 0; run_errors = 0; event = EV_READY;
  }
  // What is plugged in: bit 0 = boot keyboard, bit 1 = boot mouse.
  uint8_t kindMask() const {
    uint8_t m = 0;
    for (uint8_t i = 0; i < n_ep; ++i) m |= ep[i].proto == PROTO_KEYBOARD ? 1 : ep[i].proto == PROTO_MOUSE ? 2 : 0;
    return m;
  }
};

}  // namespace usbls
