#pragma once
// V63gm: a simulated low-speed USB device for the host tests (usb_ls_test.cpp, usb_menu_test.cpp): answers each
// transaction the way a boot keyboard (+ mouse) would, with optional NAKs, drops, a lost ACK and STALLs.
#include "../../firmware/minespclone/src/usb/usb_ls.h"
#include <vector>
using namespace usbls;

// ---- a simulated low-speed composite device: boot keyboard on EP1, boot mouse on EP2 (or keyboard only).
struct FakeDevice {
  bool present = true, mouse = true, stall_proto_kbd = false;
  uint8_t addr = 0, pending_addr = 0, configured = 0;
  uint8_t setup[8]; std::vector<uint8_t> resp; size_t resp_pos = 0; uint8_t ctrl_toggle = 1; bool in_status = false;
  uint8_t ep_toggle[3] = {0, 0, 0};
  std::vector<std::vector<uint8_t>> kbd_q, mouse_q;
  bool lose_ack_once = false;                          // next interrupt IN: the host's ACK "gets lost" -> repeat
  std::vector<uint8_t> last_sent[3]; bool repeat_pending[3] = {false, false, false};
  int proto_requests = 0, nak_every = 0, nak_count = 0, drop_every = 0, drop_count = 0;

  std::vector<uint8_t> devDesc() const { return {18, 1, 0x10, 0x01, 0, 0, 0, 8, 0x6D, 0x04, 0x34, 0xC5, 0x00, 0x01, 1, 2, 0, 1}; }
  std::vector<uint8_t> cfgDesc() const {
    std::vector<uint8_t> d = {9, 2, 0, 0, (uint8_t)(mouse ? 2 : 1), 1, 0, 0xA0, 50,
                              9, 4, 0, 0, 1, 3, 1, 1, 0,  9, 0x21, 0x11, 0x01, 0, 1, 0x22, 63, 0,  7, 5, 0x81, 3, 8, 0, 10};
    if (mouse) { const uint8_t m[] = {9, 4, 1, 0, 1, 3, 1, 2, 0,  9, 0x21, 0x11, 0x01, 0, 1, 0x22, 52, 0,  7, 5, 0x82, 3, 4, 0, 10};
                 d.insert(d.end(), m, m + sizeof m); }
    d[2] = (uint8_t)d.size(); d[3] = 0;
    return d;
  }
  XResult r(uint8_t st, uint8_t pid = 0) { XResult x{}; x.status = st; x.pid = pid; return x; }
  XResult data(uint8_t pid, const uint8_t* p, uint8_t n) { XResult x = r(XS_DATA, pid); x.len = n; if (n) memcpy(x.data, p, n); return x; }

  XResult handle(const Xfer& x) {
    if (!present) return r(XS_TIMEOUT);
    if (drop_every && ++drop_count % drop_every == 0) return r(XS_TIMEOUT);   // a corrupted or missed packet
    if (x.addr != addr) return r(XS_TIMEOUT);
    if (x.ep == 0) return control(x);
    if (!configured || x.kind != XK_IN || (x.ep == 2 && !mouse) || x.ep > 2) return r(XS_STALL);
    auto& q = x.ep == 1 ? kbd_q : mouse_q;
    if (repeat_pending[x.ep]) {                        // host never saw our DATA ACKed: send the same again
      repeat_pending[x.ep] = false;
      return data(ep_toggle[x.ep] ? PID_DATA1 : PID_DATA0, last_sent[x.ep].data(), (uint8_t)last_sent[x.ep].size());
    }
    if (q.empty()) return r(XS_NAK);
    last_sent[x.ep] = q.front(); q.erase(q.begin());
    const uint8_t pid = ep_toggle[x.ep] ? PID_DATA1 : PID_DATA0;
    if (lose_ack_once) { lose_ack_once = false; repeat_pending[x.ep] = true; }
    else ep_toggle[x.ep] ^= 1;
    if (repeat_pending[x.ep]) return data(pid, last_sent[x.ep].data(), (uint8_t)last_sent[x.ep].size());
    return data(pid, last_sent[x.ep].data(), (uint8_t)last_sent[x.ep].size());
  }
  XResult control(const Xfer& x) {
    if (x.kind == XK_SETUP) {
      memcpy(setup, x.data, 8); resp.clear(); resp_pos = 0; ctrl_toggle = 1; in_status = false;
      const uint16_t wValue = (uint16_t)(setup[2] | setup[3] << 8), wLength = (uint16_t)(setup[6] | setup[7] << 8);
      if (setup[0] == 0x80 && setup[1] == 6) {
        if ((wValue >> 8) == 1) resp = devDesc(); else if ((wValue >> 8) == 2) resp = cfgDesc(); else return r(XS_STALL);
        if (resp.size() > wLength) resp.resize(wLength);
      }
      return r(XS_ACK);
    }
    if (nak_every && ++nak_count % nak_every == 0) return r(XS_NAK);
    const bool dirIn = setup[0] & 0x80;
    if (dirIn && x.kind == XK_IN) {                    // data stage
      const size_t n = resp.size() - resp_pos < 8 ? resp.size() - resp_pos : 8;
      XResult d = data(ctrl_toggle ? PID_DATA1 : PID_DATA0, resp.data() + resp_pos, (uint8_t)n);
      resp_pos += n; ctrl_toggle ^= 1;
      return d;
    }
    if (dirIn && x.kind == XK_OUT) return r(XS_ACK);   // status stage
    if (!dirIn && x.kind == XK_IN) {                   // status stage of a no-data request: do it now
      if (setup[1] == 5) addr = setup[2];
      if (setup[1] == 9) configured = setup[2];
      if (setup[0] == 0x21 && setup[1] == 0x0B) { ++proto_requests; if (stall_proto_kbd && setup[4] == 0) return r(XS_STALL); }
      return data(PID_DATA1, nullptr, 0);
    }
    return r(XS_STALL);
  }
};

