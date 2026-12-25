#pragma once
// Refactor v2 Phase 4: transport dispatch, panel commands, streams, session start/stop, present, settings file of device_oled_2bit_impl.h (code moved unchanged, same order). Included only from there.
namespace oled2 {
// Dispatch on the running transport.
static bool fastOpen() { return transportI2s(cur.transport) ? i2sOpen() : spiOpen(); }
static void fastClose() { if (transportI2s(cur.transport)) i2sClose(); else spiClose(); }
static void fastSendAll() { if (transportI2s(cur.transport)) i2sSendAll(); else spiSendAll(); }
static void fastSendRaw(const uint8_t* b, size_t n) { if (transportI2s(cur.transport)) i2sSendRaw(b, n); else spiSendRaw(b, n); }
static void fastAsyncStart() { if (transportI2s(cur.transport)) i2sAsyncStart(); else spiAsyncStart(); }
static void fastAsyncStop() { if (transportI2s(cur.transport)) i2sAsyncStop(); else spiAsyncStop(); }
static bool fastAsyncRunning() { return transportI2s(cur.transport) ? (bool)i2s_async_running : (bool)spi_async_running; }

// ---------------------------------------------------------------- panel commands --------------------------------------
static void i2cCommands(const uint8_t* c, unsigned n) {
#if MINESPCLONE_SSD1306_MENU
  oled.startWrite();
  for (unsigned i = 0; i < n; ++i) oled.writeCommand(c[i]);
  oled.endWrite();
#else
  (void)c; (void)n;
#endif
}
// Buffer pages holding the 16 HUD rows (the canvas may be stored rotated 180 degrees: then pages 6-7).
static uint8_t hudPages() {
#if MINESPCLONE_SSD1306_MENU
  return oled_menu_canvas.flip180 ? 0xC0 : 0x03;
#else
  return 0x03;
#endif
}
static bool i2c_parked = false;                         // I2C Park state (time of the last park)
static uint32_t i2c_park_us = 0;
// Build the SPI heads (per-plane contrast), tail and setup stream from `cur`.
static bool buildStreams() {
  const uint8_t addr = g_display.oled_addr;
  phaseTiming(transportI2s(cur.transport) ? 1000000UL : spiClockHz(cur.spi_clock));   // I2S frames do their own timing: START/STOP/idle to the datasheet minimums
  stream.vflip = cur.scan_flip != 0;                     // Mirrored planes for the C8h scan
  stream.show_mask = showMaskFor(cur.show_mask, cur.bits); stream.hud_pages = hudPages();
  // Page by page for a reversed write order or an early Park+write release.
  // Park also takes a late release (contrast + full mux after page r of the write, no show wait).
  const uint8_t rp = releasePage(cur);
  const bool relStyle = cur.mux_sync == MUX_PARKW || (cur.mux_sync == MUX_PARK && rp > 0);
  stream.paged = true; stream.page_rev = cur.write_rev == WM_PAGES_REV;   // Always page by page
  stream.release_page = relStyle ? rp : 8;
  for (uint8_t p = 0; p < 8; ++p) {
      uint8_t* pb = stream_buf + STREAM_FIXED + p * PAGE_HDR_CAP;
      stream.pageHdr[p] = pb; stream.pageHdrLen[p] = buildPageHeader(pb, PAGE_HDR_CAP, addr, p);
      if (!stream.pageHdrLen[p]) return false;
    }
  for (int k = 0; k < cur.bits; ++k) {
    stream.head[k] = stream_buf + k * SHEAD_CAP;
    if (relStyle) {                                      // Contrast + mux in the unpark; pages address themselves
      stream.headLen[k] = 0;
      // Base start line; 81 c, then A8 (Mux high - 1) [D3 offset] [start line] (planeMuxCommands)
      uint8_t u[7] = {0x81, cur.contrast[k]}; const unsigned nu = 2 + planeMuxCommands(cur, k, u + 2);   // Plane k's
      uint8_t* ub = stream_buf + MAX_PLANES * SHEAD_CAP + TAIL_CAP + PRE_CAP + MID_CAP + k * UNPARK_CAP;
      stream.unpark[k] = ub;
      stream.unparkLen[k] = buildCommands(ub, UNPARK_CAP, addr, u, nu);
      if (!stream.unparkLen[k]) return false;
    } else {                                             // Commands only, the pages follow
      // [A8 (Mux high - 1) [D3 offset] [start line]] then 81 c, as buildHeadCommands did with A8 3F
      uint8_t hc[7]; unsigned nh = planeMuxCommands(cur, k, hc); hc[nh++] = 0x81; hc[nh++] = cur.contrast[k];
      stream.headLen[k] = buildCommands(stream_buf + k * SHEAD_CAP, SHEAD_CAP, addr, hc, nh);
      stream.unparkLen[k] = 0;
    }
    if (!stream.headLen[k] && !relStyle) return false;
  }
  stream.tail = stream_buf + MAX_PLANES * SHEAD_CAP;
  stream.tailLen = buildTail(stream_buf + MAX_PLANES * SHEAD_CAP, TAIL_CAP);
  // Mux pulse before each plane: A8 (rows - 1) now, the head's A8 (Mux high - 1) after the hold.
  uint8_t* pre = stream_buf + MAX_PLANES * SHEAD_CAP + TAIL_CAP;
  uint8_t pulse[5]; const unsigned np = lowMuxCommands(cur, pulse);   // + D3 D, start line (C0h, Mux high)
  stream.pre = pre;
  stream.preLen = muxLowUsed(cur) ? buildCommands(pre, PRE_CAP, addr, pulse, np) : 0;
  // With the C8h beam, the start line follows one frame later (after the beam has wrapped into the parked rows).
  const uint32_t slw = stream.preLen ? startLineWaitUs(cur) : 0;
  uint8_t sl[3]; const unsigned nsl = lowRestoreCommands(cur, sl);   // [D3 offset] + start line
  stream.mid = pre + PRE_CAP;
  stream.midLen = slw ? buildCommands(pre + PRE_CAP, MID_CAP, addr, sl, nsl) : 0;
  stream.mid_wait_cycles = slw * cyclesPerUs();
  stream.pre_after = cur.mux_sync == MUX_PARK || cur.mux_sync == MUX_PARKW;   // Park after each plane
  stream.resetPark();
  stream.pre_hold_cycles = (cur.mux_sync == MUX_PARKW ? parkwGapUs(cur) : (uint32_t)cur.mux_hold_us) * cyclesPerUs();
  stream.show_cycles = cur.mux_sync == MUX_PARKW ? parkwShowUs(cur) * cyclesPerUs() : 0;
  stream.nplanes = cur.bits;
  stream.hold_cycles = cur.mux_sync == MUX_PARKW ? 0 : planeUs(cur) * cyclesPerUs();   // PW shows via show_cycles; 500 ms * 160 = 80 M cycles fits
  stream.per_plane_time = planeTimeOwn(cur);            // Each plane its own time (only when one differs)
  for (unsigned k = 0; k < MAX_PLANES; ++k) {
    stream.show_k[k] = cur.mux_sync == MUX_PARKW ? parkwShowUs(cur, k) * cyclesPerUs() : 0;
    stream.hold_k[k] = cur.mux_sync == MUX_PARKW ? 0 : planeUsOf(cur, k) * cyclesPerUs();
  }
  return stream.tailLen != 0;
}
static void sendSetup() {
  uint8_t cmds[SESSION_CMDS_MAX]; const unsigned n = sessionCommands(cur, cmds);   // Clean state + setup
  if (cur.transport == T_I2C) { i2cCommands(cmds, n); return; }
  uint8_t tx[SETUP_CHUNK_CAP];                          // Built here, a few transactions instead of one 480 B slot
  for (unsigned i = 0; i < n; ) {
    const unsigned m = setupChunkLen(cmds, n, i);
    const uint16_t len = buildCommands(tx, sizeof tx, g_display.oled_addr, cmds + i, m);
    if (!len) { platformLog("[OLED2] ERROR | setup transaction too long\n"); return; }
    fastSendRaw(tx, len);
    i += m;
  }
}

// ---------------------------------------------------------------- sessions --------------------------------------------
// First buffer page of the game area (the HUD pages are 0-1, or 6-7 when the canvas is stored rotated).
static uint8_t gamePageLo() { return (hudPages() & 1) ? 2 : 0; }
// Plane k of a set: plane 0 is a full page buffer (it carries the HUD), planes 1.. only the game pages.
static uint16_t planeAllocBytes(int k) { return k == 0 ? PLANE_BYTES : GAME_PLANE_BYTES; }
// The HUD pages are written only when they changed (FNV-1a over plane 0's HUD pages, compared with the last
// HUD sent); otherwise the panel RAM keeps them and each plane writes just its 6 game pages.
#ifdef OLED2_TEST_HUD_HOOK
static bool test_hud_every_plane = false;              // host tests of plane order/timing: HUD pages with every plane
#define OLED2_HUD_EVERY_PLANE test_hud_every_plane
#else
#define OLED2_HUD_EVERY_PLANE false
#endif
static uint32_t hud_sent_sum = 0;
static bool hud_sent_valid = false;                    // false: the next present writes the HUD pages
static bool hudChanged(const uint8_t* plane0) {
  const uint8_t hp = hudPages();
  uint32_t h = 2166136261UL;
  for (uint8_t pg = 0; pg < 8; ++pg)
    if ((hp >> pg) & 1) for (unsigned i = 0; i < 128; ++i) h = (h ^ plane0[pg * 128U + i]) * 16777619UL;
  if (hud_sent_valid && h == hud_sent_sum) return false;
  hud_sent_sum = h; hud_sent_valid = true;
  return true;
}
// Memory view > Display: what a grey session holds on the heap right now.
static uint32_t heapPlaneBytes() {
  uint32_t n = 0;
  for (int s = 0; s < 2; ++s) for (int k = 0; k < MAX_PLANES; ++k)
    if (bufs[s][k] && !(s == 0 && k == 0)) n += planeAllocBytes(k);   // set 0 plane 0 is the menu canvas
  return n;
}
static uint32_t heapStreamBytes() { return stream_buf ? (uint32_t)(STREAM_FIXED + 8 * PAGE_HDR_CAP) : 0U; }
static uint32_t heapDmaBytes() {
#if OLED2_SPI_ESP32
  return spi_dma[0] ? 2U * ESP_CHUNK : 0U;
#else
  return i2sRingBytes();                                // The I2S DMA ring (0 when closed)
#endif
}
static bool sessionRunning() { return active; }
static uint8_t sessionBits() { return cur.bits; }
static uint8_t sessionTransport() { return cur.transport; }
static void freeBuffers() {
  for (int s = 0; s < 2; ++s)
    for (int k = 0; k < MAX_PLANES; ++k) {
      if (bufs[s][k] && !(s == 0 && k == 0)) free(bufs[s][k]);
      bufs[s][k] = nullptr; canv[s][k].pixels = nullptr;
    }
  free(stream_buf); stream_buf = nullptr;
}

// The SPI transports never read an ACK (they drive the ACK slot low themselves), so each SPI session first
// checks once, with a real bit-banged I2C probe on the same pins, that the panel answers its address. Before that,
// a bus recovery frees a panel stuck mid-byte. On failure the pins go back to the library (re-init) and grey mode
// is refused.
static bool panelAcks() {
#if MINESPCLONE_SSD1306_MENU
  const bool freed = displayI2cRecover(g_display.oled_sda, g_display.oled_scl);
  const bool ack = freed && displayI2cProbe(g_display.oled_sda, g_display.oled_scl, g_display.oled_addr);
  if (ack) return true;
  platformLog("[OLED2] ERROR | panel did not answer 0x%02X on SDA %d / SCL %d; SPI grey mode refused\n",
              (unsigned)g_display.oled_addr, (int)g_display.oled_sda, (int)g_display.oled_scl);
  if (!freed) platformLog("[OLED2] (the bus stayed held low after 9 recovery clocks)\n");
  oledMenuReattach();
  return false;
#else
  return true;
#endif
}
static bool sessionStart(const Settings& want) {
#if MINESPCLONE_SSD1306_MENU
  if (!displayOledOnly() || !oled_ready || !oled_menu_canvas.pixels) {
    platformLog("[OLED2] grey modes need the OLED-only display with a direct page buffer\n");
    return false;
  }
  cur = want; settingsClamp(cur);
  if (cur.transport != T_I2C && !spiAvailable()) {
    platformLog("[OLED2] SPI/I2S transport needs the OLED on D7/D6 (SPI header) or GPIO3/GPIO2 (I2S); using I2C\n");
    cur.transport = T_I2C;
  }
  cur.transport = transportForBoard(cur.transport);     // SPI <-> I2S for this wiring
  settingsClamp(cur);                                   // The speed down to this transport's top, SPI clock to match
  if (cur.transport != T_I2C && !panelAcks()) return false;   // The one real handshake before dual SPI
  if (cur.transport == T_I2C || transportI2s(cur.transport)) {   // The lab's I2C speed for this session (I2S SCL)
    if (cur.transport == T_I2C) oled.setI2cHz(i2cClockHz(cur.i2c_clock));
    if (cur.transport == T_I2C) platformLog("[OLED2] I2C clock %lu kHz\n", (unsigned long)(i2cClockHz(cur.i2c_clock) / 1000UL));
  }
  nsets = (transportAsync(cur.transport) && cur.double_buf) ? 2 : 1;
  bufs[0][0] = oled_menu_canvas.pixels;
  bool ok = true;
  for (int s = 0; s < nsets && ok; ++s)
    for (int k = 0; k < cur.bits && ok; ++k) {
      if (s == 0 && k == 0) continue;
      bufs[s][k] = (uint8_t*)calloc(planeAllocBytes(k), 1);   // 768 B for planes 1..
      ok = bufs[s][k] != nullptr;
    }
  if (ok && cur.transport != T_I2C) {
    stream_buf = (uint8_t*)malloc(STREAM_FIXED + 8 * PAGE_HDR_CAP);   // + page headers (8 x 119 B; the stream buffer is 1,925 B)
    ok = stream_buf != nullptr;
  }
  if (!ok) {
    freeBuffers();
    platformLog("[OLED2] not enough heap for %u planes x %u (free %u B)\n", (unsigned)cur.bits, (unsigned)nsets, (unsigned)ESP.getFreeHeap());
    return false;
  }
  for (int s = 0; s < nsets; ++s)
    for (int k = 0; k < cur.bits; ++k) {
      if (k == 0) canv[s][k].bindDirect(bufs[s][k], oled_menu_canvas.flip180);
      else canv[s][k].bindPages(bufs[s][k], oled_menu_canvas.flip180, gamePageLo(), (uint8_t)(gamePageLo() + GAME_PAGES - 1));
      if (!(s == 0 && k == 0)) canv[s][k].clear();
    }
  if (cur.transport != T_I2C) {
    sda_high_bit = sdaHighBitFor(cur);
    tablesInit();
    for (int s = 0; s < 2; ++s) for (int k = 0; k < MAX_PLANES; ++k) stream.plane[s][k] = bufs[s < nsets ? s : 0][k];
    stream.sliced = (uint8_t)(((1U << cur.bits) - 1U) & ~1U); stream.game_lo = gamePageLo();   // Planes 1.. are game pages only
    stream.hud_skip = true; stream.hud_req = false; stream.hud_on_swap = false;
    stream.set = 0; stream.swap_req = false; stream.planes_done = 0; stream.cycles_done = 0;
    if (!buildStreams() || !fastOpen()) { freeBuffers(); platformLog("[OLED2] %s transport could not start\n", transportName(cur.transport)); return false; }
  }
  hud_sent_valid = false;                               // The first present writes the HUD pages
  active = true;
  shot_valid = 0;                                       // new planes: the screenshot demo renders again
  game_clear = 3;
  sendSetup();
  i2c_parked = false;
  planes_sent = 0; frames_drawn = 0; stat_ms = millis(); stat_planes = 0; stat_frames = 0; plane_rate = frame_rate = 0.0f;
  platformLog("[OLED2] %u-bit on: %s, contrast %u/%u/%u/%u, D5 %02X D9 %02X DB %02X, plane time %lu us, free %u B\n",
              (unsigned)cur.bits, transportName(cur.transport), (unsigned)cur.contrast[0], (unsigned)cur.contrast[1],
              (unsigned)cur.contrast[2], (unsigned)cur.contrast[3], (unsigned)((cur.osc << 4) | (cur.divider - 1)),
              (unsigned)((cur.precharge2 << 4) | cur.precharge1), (unsigned)VCOMH_CODES[cur.vcomh & 3],
              (unsigned long)planeUs(cur), (unsigned)ESP.getFreeHeap());
  if (transportSpi(cur.transport))
    platformLog("[OLED2] SPI phase clock %lu kHz (I2C ~%lu kHz), lines %s, %s buffering\n",
                (unsigned long)(spiClockHz(cur.spi_clock) / 1000UL), (unsigned long)(spiI2cRate(spiClockHz(cur.spi_clock)) / 1000UL),
                cur.sda_swap ? FT("swapped") : FT("normal"), nsets == 2 ? FT("double") : FT("single"));
  platformLog("[OLED2] beam %s\n", cur.scan_flip ? FT("top-down (C8h, planes mirrored)") : FT("library scan (C0h)"));
  if (planeMapMoved(cur))                               // Per plane, with the nudges
    for (unsigned k = 0; k < cur.bits; ++k)
      platformLog("[OLED2] plane %u: mux high %u rows (A8 %02X), offset %u (%+d), start line %02X (%+d); refresh ~%u Hz\n", k,
                  (unsigned)muxHighOf(cur, k), (unsigned)muxHighCmd(cur, k), (unsigned)planeOffset(cur, k), (int)adjSigned(cur.offset_adj[k]),
                  (unsigned)planeStartLine(cur, k), (int)adjSigned(cur.start_adj[k]), refreshEstimateHz(cur, muxHighOf(cur, k)));
  if (planeTimeOwn(cur))
    for (unsigned k = 0; k < cur.bits; ++k)
      platformLog("[OLED2] plane %u: plane time %lu us%s\n", k, (unsigned long)planeUsOf(cur, k),
                  cur.plane_t10k[k] == PT_SAME ? FT(" (same)") : FT(""));
  if (lowMapWithPark(cur))
    platformLog("[OLED2] park mapping D3 %02X %02X sent with each low mux\n", (unsigned)cur.disp_offset, (unsigned)baseStartLine(cur));
  if (cur.scan_flip && muxLowUsed(cur)) {
    if (startLineWaitUs(cur))
      platformLog("[OLED2] start line %02X (offset %u) sent %lu us after each low mux\n", (unsigned)lowStartLine(cur),
                  (unsigned)cur.disp_offset, (unsigned long)startLineWaitUs(cur));
    else
      platformLog("[OLED2] Mux hold %u us is shorter than the frame wait (%lu us): no start line, parked rows show the top rows\n",
                  (unsigned)cur.mux_hold_us, (unsigned long)startLineDelayUs(cur));
  }
  if (cur.mux_sync == MUX_PARKW)
    platformLog("[OLED2] park+write: plane written parked, then 81 c + A8 %02X, shown %lu us, A8 %02X, next write %lu us later\n",
                (unsigned)muxHighCmd(cur, 0), (unsigned long)parkwShowUs(cur), (unsigned)(cur.mux_low - 1), (unsigned long)parkwGapUs(cur));
  else if (cur.mux_sync == MUX_PARK) platformLog("[OLED2] mux park after each plane: A8 %02X (%u rows); next plane >= %u us later with A8 %02X\n",
                                            (unsigned)(cur.mux_low - 1), (unsigned)cur.mux_low, (unsigned)cur.mux_hold_us, (unsigned)muxHighCmd(cur, 0));
  else if (cur.mux_sync == MUX_PULSE) platformLog("[OLED2] mux pulse before each plane: A8 %02X (%u rows), hold %u us, then A8 %02X\n",
                                             (unsigned)(cur.mux_low - 1), (unsigned)cur.mux_low, (unsigned)cur.mux_hold_us, (unsigned)muxHighCmd(cur, 0));
  else if (cur.mux_sync == MUX_REWRITE) platformLog("[OLED2] mux sync rewrite (A8 %02X before each plane)\n", (unsigned)muxHighCmd(cur, 0));
  else platformLog("[OLED2] mux sync off\n");
  return true;
#else
  (void)want;
  return false;
#endif
}
static uint32_t planesTotal() { return transportAsync(cur.transport) ? stream.planes_done : planes_sent; }
// reinitPanel: run the LovyanGFX panel init again (contrast, timing, addressing and, after SPI, the I2C pins), as
// needed before anything 1-bit is drawn. The demo skips it when it only restarts with other planes on I2C/SPI.
static void sessionStop(bool reinitPanel = true) {
  if (!active) return;
  const uint32_t planes = planesTotal();
#if MINESPCLONE_SSD1306_MENU
  if (!reinitPanel && cur.transport == T_I2C) {         // Full mux and the library's scan for 1-bit
    const uint8_t back[6] = {0xA8, 0x3F, 0x40, 0xC0, 0xD3, 0x00}; i2cCommands(back, 6);   // + start line, offset 0
  }
#endif
  if (cur.transport != T_I2C) fastClose();
  oled.setI2cHz(MINESPCLONE_SSD1306_I2C_HZ);            // Menus at the normal 400 kHz again
  active = false;
  freeBuffers();
#if MINESPCLONE_SSD1306_MENU
  if (reinitPanel) oledMenuReattach();
#endif
  if (reinitPanel) platformLog("[OLED2] grey mode off after %lu planes; panel re-initialised for 1-bit\n", (unsigned long)planes);
  else platformLog("[OLED2] grey mode restarting after %lu planes\n", (unsigned long)planes);
}
static bool sessionBegin(const Settings& s, bool forDemo) {
  if (active) return true;
  if (!sessionStart(s)) return false;
  demo = forDemo;
  return true;
}
static void sessionEnd() {
  if (!active) return;
  sessionStop();
  demo = false;
  menu_dirty = true;
}

// Wait until `period` us have passed since t0 (blocking transports' plane time).
// Plane times reach 500 ms, so long waits yield (Wi-Fi, watchdog); the last 2 ms spin for accuracy.
static void holdUntil(uint32_t t0, uint32_t period) {
#ifdef MINESPCLONE_HOST_MOCK
  (void)t0; (void)period; return;                       // the host mock clock does not run by itself
#endif
  uint32_t el;
  while (period && (el = (uint32_t)(micros() - t0)) < period) { if (period - el > 2000U) yield(); }
}

// Send / refresh the planes (called where the 1-bit path would flush the canvas).
static void present() {
  if (!active) return;
#if MINESPCLONE_SSD1306_MENU
  switch (cur.transport) {
    case T_I2C: {
      uint8_t* fb = bufs[0][0];
      const bool sendHud = hudChanged(fb);              // HUD pages only when they changed (with plane 0)
      for (int k = 0; k < cur.bits; ++k) {
        const uint32_t t0 = micros();
        if (k) { uint8_t* g = fb + gamePageLo() * 128U;   // Swap the game pages only; the HUD pages stay plane 0's
                 for (unsigned i = 0; i < GAME_PLANE_BYTES; ++i) { const uint8_t t = g[i]; g[i] = bufs[0][k][i]; bufs[0][k][i] = t; } }
        uint8_t low[5]; const unsigned nl = lowMuxCommands(cur, low);   // Up to 5 (C0h, Mux high)
        const uint32_t slw = startLineWaitUs(cur);      // C8h start line, one frame after the low mux
        uint8_t sl[3]; const unsigned nsl = lowRestoreCommands(cur, sl);   // [D3 offset] + start line
        const bool pw = cur.mux_sync == MUX_PARKW;      // Park+write
        const uint8_t rp = releasePage(cur);            // Park with a late release too
        const bool relStyle = pw || (cur.mux_sync == MUX_PARK && rp > 0);
        if (pw && i2c_parked) {                         // the beam must have finished its frame before the write
          holdUntil(i2c_park_us, parkwGapUs(cur));
          if (cur.scan_flip) i2cCommands(sl, nsl);    // + D3 D with Mux high (C0h: sent with the park)
        } else if (cur.mux_sync == MUX_PULSE) {         // Mux pulse, then restore with the contrast
          const uint32_t tp = micros();
          i2cCommands(low, nl);
          if (slw) { holdUntil(tp, slw); i2cCommands(sl, nsl); }
          holdUntil(tp, cur.mux_hold_us);
        } else if (cur.mux_sync == MUX_PARK && i2c_parked) {
          // Parked since the last plane; game time counts too. The start line once the frame is over
          // (with game time in between it often goes out just before the unpark).
          if (slw) { holdUntil(i2c_park_us, slw); i2cCommands(sl, nsl); }
          holdUntil(i2c_park_us, cur.mux_hold_us);
        }
        if (relStyle) {}                                // Contrast and full mux come with the release
        else {                                          // Full mux and start line again; Mux high + offset
          // (Mux sync Off: only the contrast, unless the planes' Mux high differ)
          uint8_t c[7]; unsigned nc = planeMuxCommands(cur, k, c); c[nc++] = 0x81; c[nc++] = cur.contrast[k]; i2cCommands(c, nc);
        }
        // A hidden plane goes out black except its HUD pages (the bytes are kept aside and put back).
        const bool hide = !((showMaskFor(cur.show_mask, cur.bits) >> k) & 1);   // Within the bit depth
        if (cur.scan_flip) mirrorPlane(fb);            // C8h scan: send the plane mirrored ...
        // A hidden plane goes out black except its HUD pages, page by page through one 128 B stack page, so
        // the canvas keeps its pixels and no 1 KB heap scratch is needed. HUD pages swap ends when mirrored.
        const uint8_t hp0 = hudPages();
        const uint8_t hp = cur.scan_flip ? (uint8_t)(((hp0 & 0x03) << 6) | ((hp0 & 0xC0) >> 6) | (hp0 & 0x3C)) : hp0;
        // Always page by page (LovyanGFX display() of one 8-row band per page); the unpark goes before
        // write slot release_page.
        bool unparked = false; uint32_t tu = 0;
        uint8_t u[7] = {0x81, cur.contrast[k]}; const unsigned nu = 2 + planeMuxCommands(cur, k, u + 2);
        for (uint8_t j = 0; j < 8; ++j) {
            if (relStyle && j == rp) { i2cCommands(u, nu); tu = micros(); unparked = true; }
            const uint8_t pg = cur.write_rev == WM_PAGES_REV ? (uint8_t)(7 - j) : j;
            if (((hp >> pg) & 1) && !(sendHud && k == 0) && !OLED2_HUD_EVERY_PLANE) continue;   // The panel RAM keeps the HUD
            if (hide && !((hp >> pg) & 1)) {
              uint8_t keep[128]; uint8_t* page = fb + pg * 128;
              memcpy(keep, page, 128); memset(page, 0, 128);
              oled.display(0, pg * 8, 128, 8);
              memcpy(page, keep, 128);
            } else oled.display(0, pg * 8, 128, 8);
          }
        if (cur.scan_flip) mirrorPlane(fb);            // ... and restore the drawing buffer
        if (pw) {                                       // Unpark with this plane's contrast, show, park again
          if (!unparked) { i2cCommands(u, nu); tu = micros(); }
          holdUntil(tu, parkwShowUs(cur, k));            // Plane k's own time
        }
        if (cur.mux_sync == MUX_PARK || pw) { i2cCommands(low, nl); i2c_park_us = micros(); i2c_parked = true; }
        if (k) { uint8_t* g = fb + gamePageLo() * 128U;   // Swap the game pages only; the HUD pages stay plane 0's
                 for (unsigned i = 0; i < GAME_PLANE_BYTES; ++i) { const uint8_t t = g[i]; g[i] = bufs[0][k][i]; bufs[0][k][i] = t; } }
        if (!pw) holdUntil(t0, planeUsOf(cur, k));      // Park+write uses Plane time as its show time, per plane
        ++planes_sent;
      }
      break;
    }
    case T_SPI: case T_I2S: stream.hud_req = hudChanged(bufs[0][0]); fastSendAll(); planes_sent += cur.bits; break;
    default:
      if (nsets == 2) {                                 // show the set just drawn at the end of this cycle
        if (hudChanged(bufs[stream.set ^ 1][0])) stream.hud_on_swap = true;   // Its HUD goes out after the swap
        stream.swap_req = true;
      } else if (hudChanged(bufs[0][0])) stream.hud_req = true;
      if (!fastAsyncRunning()) fastAsyncStart();
      break;
  }
#endif
}

// Planes and frames per second, logged every 2 s while a session runs.
static void updateRate(uint32_t now) {
  if ((uint32_t)(now - stat_ms) < 2000U) return;
  const uint32_t total = planesTotal();
  plane_rate = (float)(total - stat_planes) * 1000.0f / (float)(now - stat_ms);
  frame_rate = (float)(frames_drawn - stat_frames) * 1000.0f / (float)(now - stat_ms);
  stat_planes = total; stat_frames = frames_drawn; stat_ms = now;
  platformLog("[OLED2] %s %u-bit: %.1f planes/s (%.1f full cycles/s), %.1f frames drawn/s, free %u B\n",
              transportName(cur.transport), (unsigned)cur.bits, plane_rate, plane_rate / cur.bits, frame_rate,
              (unsigned)ESP.getFreeHeap());
}

// Heap a grey gameplay session will take on its first frame, asked by resetPoolAndGrid before it sizes the
// pool (world_pool_display_reserve_hook). 0 when no grey gameplay will start: not the OLED-only display, grey gameplay
// off, server mode, or a grey session already running (the lab's game demo: its buffers are already allocated).
// A world start is a fresh try, so an earlier "ON (failed)" is cleared here.
static void settingsLoad();
static uint32_t gameplayHeapReserve() {
#if MINESPCLONE_SSD1306_MENU
  if (active || !displayOledOnly() || cfg.play_mode == 1) return 0;
  settingsLoad();
  if (!gameplay) return 0;
  gameplay_failed = false;
  Settings s = saved; settingsClamp(s);
  const bool spi = s.transport != T_I2C && spiAvailable();
  const uint32_t sets = (spi && transportAsync(s.transport) && s.double_buf) ? 2U : 1U;
  const uint32_t ALLOC_OVERHEAD = 16U;                  // per-block allocator header and alignment
  // Plane 0 of set 0 is the menu canvas; plane 0 of set 1 is a full buffer; planes 1.. are game pages only.
  uint32_t bytes = sets * (s.bits - 1U) * (GAME_PLANE_BYTES + ALLOC_OVERHEAD) + (sets - 1U) * (PLANE_BYTES + ALLOC_OVERHEAD);
  if (spi) bytes += STREAM_FIXED + 8U * PAGE_HDR_CAP + ALLOC_OVERHEAD;
#if OLED2_SPI_ESP32
  if (spi && !spi_dma[0]) bytes += 2U * (ESP_CHUNK + ALLOC_OVERHEAD);
#endif
  if (OLED2_I2S_8266 && transportI2s(transportForBoard(s.transport))) bytes += 8U * ALLOC_OVERHEAD + 6U * 256U + 6U * 12U + 136U;   // I2S ring
  return bytes;
#else
  return 0;
#endif
}
static const bool gameplay_reserve_hooked = (world_pool_display_reserve_hook = gameplayHeapReserve, true);

// ---------------------------------------------------------------- settings file ---------------------------------------
// /oled2.cfg: 'O' '2', version (6: 24 B, write order + release page; 5: scan_flip; 4: scan_flip was padding; 3: plane time was in us), gameplay flag, sizeof(Settings), Settings. Anything else is ignored
// (defaults), so a version 1 file is dropped once. A version 2 file keeps everything except the SPI
// speed: its index meant the old clock list, and those speeds were never usable (wrong line order), so it starts at
// the new 400 kHz default.
static void settingsLoad() {
  if (settings_loaded) return;
  settings_loaded = true;
  if (!fs_ready) return;
  File f = LittleFS.open(CFG_PATH, "r");
  if (!f) return;
  uint8_t h[5]; Settings s = settingsDefault();         // Fields a shorter (older) file lacks keep defaults
  const bool hdr = f.read(h, 5) == 5 && h[0] == 'O' && h[1] == '2' &&
                   ((h[2] >= 2 && h[2] <= 5 && h[4] == SETTINGS_V5_SIZE) || (h[2] == 6 && h[4] == SETTINGS_V6_SIZE) ||
                    ((h[2] == 7 || h[2] == 8) && h[4] == SETTINGS_V8_SIZE) ||   // No Show plane yet (all shown)
                    ((h[2] == 9 || h[2] == 10) && h[4] == SETTINGS_V10_SIZE) ||   // No Mux high yet (64)
                    (h[2] == 11 && h[4] == SETTINGS_V11_SIZE) ||   // One Mux high for all planes
                    (h[2] == 12 && h[4] == SETTINGS_V12_SIZE) ||   // No per-plane nudges yet (0)
                    (h[2] == 13 && h[4] == SETTINGS_V13_SIZE) ||   // No per-plane time yet (same)
                    ((h[2] == 14 || h[2] == 15) && h[4] == sizeof(Settings)));   // 15, the I2C speed sets every transport   // Versions: 7 (offset, start line), 8 (clock list), 9 (Show plane), 10 (I2C clock), 11 (Mux high), 12-14 (per-plane rows, nudges, time)
  if (hdr && f.read((uint8_t*)&s, h[4]) == (int)h[4]) {
    if (h[2] == 2) s.spi_clock = SPI_CLOCK_DEFAULT;     // New clock list
    else if (h[2] <= 7) s.spi_clock = OLD_CLOCK[s.spi_clock & 7];   // The 8-entry list -> the same frequency
    if (h[2] == 9) s.i2c_clock = I2C_CLOCK_DEFAULT;     // Was the spare byte (0)
    spiAvailable();                                     // Sets fast_family from the wiring
    if (h[2] >= 15) s.transport = transportFromBits(s.transport);   // Force I2C / async bits -> this board's transport
    if (h[2] >= 10 && h[2] <= 14 && s.i2c_clock >= 10) ++s.i2c_clock;   // 1.25 MHz went in at index 10
    if (h[2] <= 14 && transportSpi(s.transport) && s.spi_clock < SPI_CLOCK_COUNT) {   // An SPI user keeps their speed
      const uint32_t scl = spiI2cRate(spiClockHz(s.spi_clock)); uint8_t best = 0; uint32_t bestErr = 0xFFFFFFFFUL;
      for (uint8_t i = 0; i < I2C_CLOCK_COUNT; ++i) { const uint32_t hz = i2cClockHz(i), e = hz > scl ? hz - scl : scl - hz; if (e < bestErr) { bestErr = e; best = i; } }
      s.i2c_clock = best;
    }
    if (h[2] == 11) for (unsigned k = 1; k < MAX_PLANES; ++k) s.mux_high[k] = s.mux_high[0];   // [1] was the spare byte
    if (h[2] <= 3) s.plane_t10 = (uint16_t)(s.plane_t10 / 10U);   // Us -> 10 us units (same field)
    if (h[2] <= 4) s.scan_flip = settingsDefault().scan_flip;     // Was a padding byte
    settingsClamp(s); saved = s; live = s; gameplay = h[3] != 0;
  }
  f.close();
}
static bool settingsSave() {
  if (!fs_ready) return false;
  File f = LittleFS.open(CFG_PATH, "w");
  if (!f) return false;
  const uint8_t h[5] = {'O', '2', 15, (uint8_t)(gameplay ? 1 : 0), (uint8_t)sizeof(Settings)};   // 48 B; version 15 (spi_clock follows i2c_clock)
  Settings out = saved; out.transport = transportToBits(saved.transport);   // The choice, not the wiring
  const bool ok = f.write(h, 5) == 5 && f.write((const uint8_t*)&out, sizeof out) == sizeof out;
  f.close();
  if (ok) platformLog("[OLED2] settings saved\n"); else platformLog("[OLED2] ERROR | settings not saved\n");
  return ok;
}

}  // namespace oled2
