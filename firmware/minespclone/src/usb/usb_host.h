#pragma once
// USB keyboard / mouse on the ESP8266 without a USB chip: a bit-banged low-speed host (usb_ls.h is the
// protocol; this file moves the bits). Others > Experimental > USB keyboard turns it on (saved, off by default).
//
// Wiring (ESP8266, chosen so nothing else moves and the board still boots with a device plugged in):
//   USB D+  (green) -> GPIO15 / D8   the board's 10k pull-down on D8 doubles as the host's D+ pull-down
//   USB D-  (white) -> GPIO0  / D3   the device's 1.5k pull-up holds D3 high at boot, as booting needs
//   USB VBUS (red)  -> 5 V (VIN / VU),  GND (black) -> GND
// Low-speed devices only (most plain keyboards and mice; not full-speed gaming gear). No hub.
//
// Timing: Timer0 (CCOMPARE0) interrupts every 1 ms. Each tick sends the low-speed keep-alive (an EOP, so the
// device does not suspend), then, if the main loop posted one, runs a transaction: token (+ data), the reply
// captured as runs of CPU cycles, and an ACK straight away when the reply was data. A tick with a transaction
// keeps interrupts off for about 100..200 us. Everything the interrupt touches is in IRAM or DRAM (it can run
// while flash is busy). The main loop (service) decodes the reply and runs the state machine.
// Timer0 is the one hardware timer left (Timer1 drives the grey OLED); some reports say it can upset Wi-Fi, so
// this is opt-in. The interrupt code is about 0.6 KB of IRAM; the font code was moved out of IRAM to make room.
#include "usb_ls.h"
#include <new>

#if defined(ESP8266) && !defined(MINESPCLONE_HOST_MOCK)
#define MINESPCLONE_USB_HW 1
#else
#define MINESPCLONE_USB_HW 0
#endif

namespace usbhost {

static const uint8_t PIN_DP = 15, PIN_DM = 0;
enum : uint8_t { JOB_IDLE = 0, JOB_POSTED, JOB_DONE };
enum : uint8_t { CAP_OK = 0, CAP_TIMEOUT, CAP_OVERFLOW };

struct Mem {                                           // heap, only while the host is on
  usbls::Host host;
  usbls::TxStream tx, ack;
  uint16_t runs[usbls::RUNS_MAX];
  usbls::Xfer xfer;
};
// Everything the module keeps between calls. The interrupt reads job, cap_*, bus_reset, per_q8, cyc_ms, isr_next,
// keepalive and mem; the main loop (service) owns the rest. The request flags stay volatile.
struct State {
  Mem* mem = nullptr;
  bool active = false;
  volatile uint8_t job = JOB_IDLE, cap_status = CAP_OK, cap_runs = 0;
  volatile bool bus_reset = false, job_ack_data = false;
  uint32_t per_q8 = 13653, cyc_ms = 80000;             // bit time (cycles << 8), Timer0 period
  uint8_t last_event = usbls::EV_NONE;
  bool fail_logged = false;
  uint16_t held_keys = 0;                              // mirror of host.hid.keys for cheap reads
#if MINESPCLONE_HOST_MOCK
  // Host tests: a simulated device answers each transaction at once (tests/ui/usb_menu_test.cpp).
  bool (*mock_xfer)(const usbls::Xfer& x, usbls::XResult& r) = nullptr;
  void (*mock_reset)() = nullptr;                      // a bus reset reached the simulated device
#endif
#if MINESPCLONE_USB_HW
  uint32_t isr_next = 0;
  uint8_t keepalive[3] = {usbls::LINE_SE0, usbls::LINE_SE0, usbls::LINE_J};   // DRAM: read in the interrupt
#endif
};
static State g_usb;

#if MINESPCLONE_USB_HW
static const uint32_t MASK = (1u << PIN_DP) | (1u << PIN_DM);

static inline __attribute__((always_inline)) uint32_t ccount() { uint32_t c; __asm__ __volatile__("rsr %0,ccount" : "=a"(c)); return c; }

// Drives the levels out, one per bit time, then lets go of the lines (the device's pull-up makes them J).
static void IRAM_ATTR sendLevels(const uint8_t* lv, uint8_t n) {
  const uint32_t base = GPO & ~MASK;
  const uint32_t out[4] = {base, base | (1u << PIN_DM), base | (1u << PIN_DP), base | MASK};   // SE0, J, K, SE1
  GPO = out[usbls::LINE_J]; GPES = MASK;
  const uint32_t t0 = ccount(); uint32_t acc = 0;
  for (uint8_t i = 0; i < n; ++i) {
    GPO = out[lv[i] & 3];
    acc += g_usb.per_q8;
    const uint32_t until = t0 + (acc >> 8);
    while ((int32_t)(ccount() - until) < 0) {}
  }
  GPEC = MASK;
}
// Records the reply as runs (line state, cycles held) until the EOP ends. No reply within ~18 bit times: timeout.
static uint8_t IRAM_ATTR capture(uint16_t* runs, uint8_t& n) {
  n = 0;
  const uint32_t per = g_usb.per_q8 >> 8, start = ccount();
  uint32_t last = GPI & MASK;
  const uint32_t idle = last;
  while ((last = GPI & MASK) == idle) if (ccount() - start > per * 18) return CAP_TIMEOUT;
  const uint32_t first = ccount();
  uint32_t tl = first;
  for (;;) {
    const uint32_t in = GPI & MASK, now = ccount();
    if (in != last) {
      const uint32_t c = now - tl;
      runs[n++] = (uint16_t)(((last >> PIN_DP) & 1 ? 0x8000u : 0u) | ((last >> PIN_DM) & 1 ? 0x4000u : 0u) | (c > 0x3FFF ? 0x3FFFu : c));
      if (last == 0) break;                          // the SE0 of the EOP just ended
      if (n >= usbls::RUNS_MAX) return CAP_OVERFLOW;
      tl = now; last = in;
    } else if (now - tl > per * 9) return CAP_OVERFLOW;   // stuck: no change in 9 bit times
  }
  if (g_usb.job_ack_data && (tl - first) > per * 24) sendLevels(g_usb.mem->ack.lvl, g_usb.mem->ack.n);   // data (not handshake): ACK
  return CAP_OK;
}
static void IRAM_ATTR tick() {
  if (g_usb.bus_reset) { GPOC = MASK; GPES = MASK; }        // SE0 held for the whole reset
  else {
    sendLevels(g_usb.keepalive, 3);
    if (g_usb.job == JOB_POSTED && g_usb.mem) {
      uint8_t n = 0;
      sendLevels(g_usb.mem->tx.lvl, g_usb.mem->tx.n);
      g_usb.cap_status = capture(g_usb.mem->runs, n);
      g_usb.cap_runs = n; g_usb.job = JOB_DONE;
    }
  }
  g_usb.isr_next += g_usb.cyc_ms;                                  // next tick; if this one ran long, from now
  if ((int32_t)(g_usb.isr_next - ccount()) < (int32_t)(g_usb.cyc_ms / 8)) g_usb.isr_next = ccount() + g_usb.cyc_ms;
  timer0_write(g_usb.isr_next);
}
#endif

static inline void logEvent(uint8_t ev) {
  if (!g_usb.mem) return;
  usbls::Host& h = g_usb.mem->host;
  if (ev == usbls::EV_READY) {
    const uint8_t k = h.kindMask();
    if (k == 3) platformLog("[USB] %04x:%04x ready: keyboard + mouse\n", (unsigned)h.vid, (unsigned)h.pid);
    else if (k == 1) platformLog("[USB] %04x:%04x ready: keyboard\n", (unsigned)h.vid, (unsigned)h.pid);
    else platformLog("[USB] %04x:%04x ready: mouse\n", (unsigned)h.vid, (unsigned)h.pid);
    g_usb.fail_logged = false;
  } else if (ev == usbls::EV_LOST) {
    platformLog("[USB] device stopped answering (unplugged?); looking again\n");
  } else if (ev == usbls::EV_NO_HID) {
    platformLog("[USB] %04x:%04x is not a boot keyboard or mouse; trying again in 10 s\n", (unsigned)h.vid, (unsigned)h.pid);
  } else if (ev == usbls::EV_FAILED && !g_usb.fail_logged) {
    g_usb.fail_logged = true;                                // once until something works: it retries every 1.5 s
    platformLog("[USB] no device on D+ GPIO15 / D- GPIO0 (stage %u, status %u); retrying quietly\n",
                (unsigned)h.last_fail_st, (unsigned)h.last_fail_status);
  }
}

static void end() {
  if (!g_usb.active) return;
#if MINESPCLONE_USB_HW
  timer0_detachInterrupt();
  GPEC = MASK;
#endif
  g_usb.active = false; g_usb.job = JOB_IDLE; g_usb.bus_reset = false; g_usb.held_keys = 0;
  if (g_usb.mem) { g_usb.mem->~Mem(); free(g_usb.mem); g_usb.mem = nullptr; }
  platformLog("[USB] host off\n");
}
static bool begin() {
  if (g_usb.active) return true;
#if !MINESPCLONE_USB_HW && !MINESPCLONE_HOST_MOCK
  platformLog("[USB] host needs an ESP8266\n");
  return false;
#endif
  void* p = malloc(sizeof(Mem));
  if (!p) { platformLog("[USB] no heap for the host (%u B)\n", (unsigned)sizeof(Mem)); return false; }
  g_usb.mem = new (p) Mem();
  const uint32_t mhz = ESP.getCpuFreqMHz();
  g_usb.per_q8 = (mhz * 512u + 1u) / 3u;                     // mhz * 1e6 / 1.5e6 bit/s, << 8
  g_usb.cyc_ms = mhz * 1000u;
  g_usb.mem->ack.n = 0; g_usb.mem->ack.overflow = false;
  usbls::txIdle(g_usb.mem->ack, 2); usbls::txHandshake(g_usb.mem->ack, usbls::PID_ACK);
  g_usb.job = JOB_IDLE; g_usb.bus_reset = false; g_usb.last_event = usbls::EV_NONE; g_usb.fail_logged = false; g_usb.held_keys = 0;
  g_usb.mem->host.start(millis());
  g_usb.active = true;
#if MINESPCLONE_USB_HW
  pinMode(PIN_DP, INPUT); pinMode(PIN_DM, INPUT);
  noInterrupts();
  timer0_isr_init();
  timer0_attachInterrupt(tick);
  g_usb.isr_next = ccount() + g_usb.cyc_ms;
  timer0_write(g_usb.isr_next);
  interrupts();
#endif
  platformLog("[USB] host on: D+ GPIO15 (D8), D- GPIO0 (D3), %u MHz, %u B heap\n", (unsigned)mhz, (unsigned)sizeof(Mem));
  return true;
}

// Main loop: decode a finished transaction, move the state machine, post the next one.
static void service() {
  if (!g_usb.active || !g_usb.mem) return;
  usbls::Host& h = g_usb.mem->host;
  for (int k = 0; k < 8; ++k) {                        // while enumerating, several per loop (each waits a tick)
    if (g_usb.job == JOB_POSTED) {
#if MINESPCLONE_HOST_MOCK
      usbls::XResult r{}; r.status = usbls::XS_TIMEOUT;
      if (!g_usb.mock_xfer || !g_usb.mock_xfer(g_usb.mem->xfer, r)) r.status = usbls::XS_TIMEOUT;
      g_usb.job = JOB_IDLE; h.onResult(r, millis());
#else
      if (h.running()) return;                          // gameplay: never wait, take it next loop
      const uint32_t t = millis();
      while (g_usb.job == JOB_POSTED && millis() - t < 3) yield();
      if (g_usb.job == JOB_POSTED) return;
#endif
    }
    if (g_usb.job == JOB_DONE) {
      __asm__ __volatile__("" ::: "memory");          // the interrupt's runs, after its JOB_DONE
      usbls::XResult r;
      if (g_usb.cap_status == CAP_OVERFLOW) { r = usbls::XResult{}; r.status = usbls::XS_ERROR; }
      else usbls::classify(g_usb.mem->xfer, g_usb.cap_status == CAP_TIMEOUT, g_usb.mem->runs, g_usb.cap_runs, g_usb.per_q8, r);
      g_usb.job = JOB_IDLE;
      h.onResult(r, millis());
    }
    if (h.event != usbls::EV_NONE) { const uint8_t ev = h.event; h.event = usbls::EV_NONE; logEvent(ev); g_usb.last_event = ev; menu_dirty = true; }
    g_usb.held_keys = h.hid.keys;
    usbls::Xfer x;
    const uint8_t a = h.step(millis(), x);
    if (a == usbls::ACT_RESET_ON) {
#if MINESPCLONE_HOST_MOCK
      if (g_usb.mock_reset) g_usb.mock_reset();
#endif
      g_usb.bus_reset = true; continue;
    }
    if (a == usbls::ACT_RESET_OFF) {
#if MINESPCLONE_USB_HW
      GPEC = MASK;
#endif
      g_usb.bus_reset = false; continue;
    }
    if (a != usbls::ACT_XFER) return;
    g_usb.mem->xfer = x;
    usbls::buildXfer(x, g_usb.mem->tx);
    g_usb.job_ack_data = x.kind == usbls::XK_IN;
    __asm__ __volatile__("" ::: "memory");            // the stream is complete before the interrupt may see it
    g_usb.job = JOB_POSTED;
  }
}

// Input, read by the menus and gameplay.
static uint16_t keys() { return g_usb.active ? g_usb.held_keys : 0; }
static uint8_t takePresses() { if (!g_usb.mem) return 0; const uint8_t p = g_usb.mem->host.hid.presses; g_usb.mem->host.hid.presses = 0; return p; }
static void takeMouse(int32_t& dx, int32_t& dy) {
  dx = dy = 0; if (!g_usb.mem) return;
  dx = g_usb.mem->host.hid.mouse_dx; dy = g_usb.mem->host.hid.mouse_dy; g_usb.mem->host.hid.mouse_dx = g_usb.mem->host.hid.mouse_dy = 0;
}
// 0 off, 1 looking, 2 keyboard, 3 mouse, 4 both
static uint8_t state() {
  if (!g_usb.active || !g_usb.mem) return 0;
  if (!g_usb.mem->host.running()) return 1;
  const uint8_t k = g_usb.mem->host.kindMask();
  return k == 3 ? 4 : k == 2 ? 3 : 2;
}

}  // namespace usbhost
