#pragma once
// Refactor v2 Phase 4: SPI probe, gameplay body, tuning demo and lab of device_oled_2bit_impl.h (code moved unchanged, same order). Included only from there.
namespace oled2 {
// ---------------------------------------------------------------- SPI probe -----------------------------------
// OLED Special Mode > SPI Probe: shows the wiring on the panel, then the SPI owns D5/D6/D7 and repeats bursts A, B, C
// (oled_2bit_core.h) every 1 ms at 1 MHz until any key (or 60 s); then the LovyanGFX panel init runs again.
// State of the SPI probe, the tuning demo and the game demos (all cold; the transports keep their own state).
struct DemoState {
  bool probe = false;
  uint32_t probe_t0 = 0, probe_last = 0, probe_rounds = 0;
  uint8_t demo_row = R_DEMO;
  bool dialog = false;
  uint8_t dialog_sel = 0;                      // 0 Yes, 1 No, 2 Cancel
  bool demo_dirty = true;
  uint32_t demo_frame = 0, demo_last_cycle = 0;
  Settings demo_before;                        // restored by "No"
  bool game_world = false, game_pool_owned = false;
  uint8_t game_world_demo = 0xFF, game_failed_demo = 0xFF, game_last_demo = 0xFF;
  float game_yaw0 = 0.0f;
  uint32_t game_renders = 0;                   // frames the game renderer drew (tests)
  uint32_t game_rng = 1;
  PlayerState game_saved_player;
};
static DemoState g_demo;
static bool probeActive() { return g_demo.probe; }
static bool probeAvailable() { return spiWiring() && OLED2_SPI_8266; }   // The probe drives ESP8266 registers
static void probeStop() {
  if (!g_demo.probe) return;
#if OLED2_SPI_8266
  spiWaitIdle();
  SPI1U &= ~(1u << 12);
  SPI.end();
#endif
  g_demo.probe = false;
#if MINESPCLONE_SSD1306_MENU
  oledMenuReattach();
#endif
  menu_dirty = true;
  platformLog("[OLED2] SPI probe stopped after %lu rounds; panel re-initialised\n", (unsigned long)g_demo.probe_rounds);
}
static bool probeStart() {
  if (!spiWiring() || !OLED2_SPI_8266) { platformLog("[OLED2] SPI probe needs an ESP8266 with the OLED on D7/D6 (SPI header)\n"); return false; }
  if (active) sessionEnd();
#if MINESPCLONE_SSD1306_MENU
  OledMenuCanvas& c = oled_menu_canvas;
  c.clear();
  deviceOledScreens::titleBand(c, FT("SPI PROBE"), nullptr);   // Texts in flash
  c.drawTextClippedSmall(2, 18, FT("D5 SCK   D7 MOSI = SDA"), true, 124);
  c.drawTextClippedSmall(2, 27, FT("D6 MISO = SCL   1 MHz"), true, 124);
  c.drawTextClippedSmall(2, 36, FT("Every 1 ms: A B C bursts"), true, 124);
  c.drawTextClippedSmall(2, 45, FT("(see the serial log)"), true, 124);
  c.drawTextClippedSmall(2, 55, FT("Any key stops (60 s max)"), true, 124);
  oledMenuPresent();                                    // last picture before the SPI takes the pins
#endif
#if OLED2_SPI_8266
  SPI.begin();
  SPI.setFrequency(PROBE_CLOCK);
  SPI.setDataMode(SPI_MODE0);
  SPI.setBitOrder(MSBFIRST);
#endif
  g_demo.probe = true; g_demo.probe_t0 = millis(); g_demo.probe_last = micros(); g_demo.probe_rounds = 0;
  platformLog("[OLED2] SPI probe: SCK D5 (GPIO14), MOSI D7 (GPIO13, SDA), MISO D6 (GPIO12, SCL), 1 MHz, every 1 ms:\n");
  platformLog("[OLED2]   A dual 4x E4 (pairs 11 10 01 00): 16 clocks if 2 bits/clock; the line toggling every clock = low bit\n");
  platformLog("[OLED2]   B dual 1x 1B (pairs 00 01 10 11): ends high; gap after A shows the low hold, after B the high hold\n");
  platformLog("[OLED2]   C single 1x A5: 8 clocks, MOSI 10100101, MISO idle (reference)\n");
  return true;
}
static void probeService() {
  if (!g_demo.probe) return;
  if (millis() - g_demo.probe_t0 > PROBE_MAX_MS) { probeStop(); return; }
  if ((uint32_t)(micros() - g_demo.probe_last) < PROBE_PERIOD_US) return;
  g_demo.probe_last = micros();
#if OLED2_SPI_8266
  SPI1U |= (1u << 12);  spiSendRaw(PROBE_A, sizeof PROBE_A); delayMicroseconds(PROBE_GAP_US);
  spiSendRaw(PROBE_B, sizeof PROBE_B); delayMicroseconds(PROBE_GAP_US);
  SPI1U &= ~(1u << 12); spiSendRaw(PROBE_C, sizeof PROBE_C);
#endif
  ++g_demo.probe_rounds;
}

// ---------------------------------------------------------------- tuning demo -----------------------------------------

// ---- Game demos ("Live game": the renderer in real time with a turning camera; "Screenshot": one frame at a
// random spot, rendered again only when the planes change, e.g. a new bit depth). They use a demo world generated in
// RAM: stored regions are ignored (nothing is read from or written to the save slot), the pool is capped at 24 slots
// so the planes still fit, and it is released when the demo moves on. It is refused while a world is in memory.
static uint32_t gameRand() { g_demo.game_rng = g_demo.game_rng * 1664525UL + 1013904223UL; return g_demo.game_rng >> 8; }

static void gameWorldEnd() {
  if (g_demo.game_pool_owned) { releaseWorldMemoryAfterSave(); player = g_demo.game_saved_player; }
  world_ignore_stored_regions = false;
  g_demo.game_world = false; g_demo.game_pool_owned = false; g_demo.game_world_demo = 0xFF;
}
static bool gameWorldBegin(uint8_t demoId) {
  gameWorldEnd();
  if (subchunk_pool) { platformLog("[OLED2] game demo: a world is in memory, not starting the demo world\n"); return false; }
  g_demo.game_saved_player = player;
  g_demo.game_rng ^= micros() * 2654435761UL;
  world_chunks_frozen = false;
  world_ignore_stored_regions = true;                   // never read the save slot (and generated chunks are not dirty)
  const uint8_t prevSlots = cfg.max_pool_slots;
  const int prevRequestedSlots = world_requested_pool_slots;
  world_requested_pool_slots = 24;
  cfg.max_pool_slots = 24;                              // 3x3 spawn area + edit reserve; leaves heap for the planes
  const bool pool = resetPoolAndGrid();
  cfg.max_pool_slots = prevSlots;
  world_requested_pool_slots = prevRequestedSlots;
  g_demo.game_pool_owned = pool;
  if (!pool) { platformLog("[OLED2] game demo: no pool (free %u B)\n", (unsigned)ESP.getFreeHeap()); gameWorldEnd(); return false; }
  stream_offset_x = 0; stream_offset_z = 0; ring_origin_cx = 0; ring_origin_cz = 0;
  // A random spot in the middle half of the world (the spawn area must fit inside it); after three misses, the centre.
  bool loaded = false;
  for (int attempt = 0; attempt < 4 && !loaded; ++attempt) {
    const int mx = active_world_w / 4, mz = active_world_d / 4, spanX = active_world_w - 2 * mx, spanZ = active_world_d - 2 * mz;
    if (attempt < 3 && spanX > 0 && spanZ > 0) {
      player.x = (float)(mx + (int)(gameRand() % (uint32_t)spanX)) + 0.5f;
      player.z = (float)(mz + (int)(gameRand() % (uint32_t)spanZ)) + 0.5f;
    } else { player.x = active_world_w * 0.5f + 0.5f; player.z = active_world_d * 0.5f + 0.5f; }
    player.y = (float)(terrainHeight((int)player.x, (int)player.z) + 1);
    if (generatorVersion >= 4 && (cfg.world_preset == 7 || cfg.world_preset == 8) && player.y <= generatorWaterLevel()) player.y = generatorWaterLevel() + 1;
    player.vy = 0.0f; player.on_ground = true; player.noclip = false; player.freefly = false;
    loaded = worldPreloadSpawnArea("oled-demo");
  }
  if (!loaded) { platformLog("[OLED2] game demo: spawn area not loaded\n"); gameWorldEnd(); return false; }
  const int sx = (int)floorf(player.x), sz = (int)floorf(player.z);
  for (int y = active_world_h - 1; y >= 0; y--) {
    const uint8_t b = worldGetVoxel(sx, y, sz);
    if (b != BLOCK_AIR && b != BLOCK_WATER) { player.y = (float)(y + 1); break; }
  }
  g_demo.game_yaw0 = (float)(gameRand() % 6283U) * 0.001f;
  player.yaw = g_demo.game_yaw0; player.pitch = -0.22f;
  if (renderer_mode >= 2) preparePlaneLanes(plane_width);
  g_demo.game_world = true; g_demo.game_world_demo = demoId; game_clear = 3;
  platformLog("[OLED2] game demo world at %.1f, %.1f, %.1f (%d pool slots, free %u B)\n", player.x, player.y, player.z,
              active_pool_slots, (unsigned)ESP.getFreeHeap());
  return true;
}
static void drawBodyText(const Planes& p, const char* line1, const char* line2) {
  clearRows(p, HUD_ROWS, 64);
  for (int k = 0; k < p.n; ++k) {
    p.c[k]->drawTextClippedSmall(4, 30, line1, true, 120);
    if (line2) p.c[k]->drawTextClippedSmall(4, 40, line2, true, 120);
  }
}
static void gameBody(uint8_t set, const Planes& p) {
  if (live.demo != g_demo.game_world_demo && g_demo.game_failed_demo != live.demo && !gameWorldBegin(live.demo)) g_demo.game_failed_demo = live.demo;
  if (!g_demo.game_world || g_demo.game_world_demo != live.demo) {
    drawBodyText(p, live.demo == D_GAME_LIVE ? FT("Realtime game demo failed") : FT("Screenshot demo failed"), FT("(see the [OLED2] log line)"));
    return;
  }
  if (live.demo == D_GAME_SHOT && (shot_valid & (1U << set))) return;   // keep the frame already in these planes
  player.yaw = g_demo.game_yaw0 + (live.demo == D_GAME_LIVE ? (float)g_demo.demo_frame * 0.03f : 0.0f);
  // Live: like gameplay, an interlaced frame only redraws every other row, so the planes are cleared only when the
  // demo world starts (game_clear). Screenshot: one complete frame, so interlacing is off for it.
  const bool shot = live.demo == D_GAME_SHOT;
  if (shot || (game_clear & (1U << set))) { clearRows(p, HUD_ROWS, 64); game_clear &= (uint8_t)~(1U << set); }
  const bool interlace = cfg.interlaced_lcd;
  if (shot) cfg.interlaced_lcd = false;
  render_row_lo = deviceOledScreens::gameCropTop(VIEW_H);
  render_row_hi = render_row_lo + deviceOledScreens::GAME_ROWS;
  draw_override = (int8_t)set;
  deviceRenderViewport();
  draw_override = -1;
  render_row_lo = 0; render_row_hi = VIEW_H;
  cfg.interlaced_lcd = interlace;
  ++g_demo.game_renders;
  if (live.demo == D_GAME_SHOT) shot_valid |= (uint8_t)(1U << set);
}

static void demoDrawInto(uint8_t set) {
  const Planes p = planesOf(set);
  if (live.demo != g_demo.game_last_demo) {                    // another demo picked: game world goes, a failure may be retried
    gameWorldEnd();
    g_demo.game_failed_demo = 0xFF; shot_valid = 0; g_demo.game_last_demo = live.demo;
  }
  char label[24], value[24], status[34];
  rowText(g_demo.demo_row, live, spiAvailable(), label, sizeof label, value, sizeof value);
  {                                                     // Free heap at the end of the status line (shorter units if too wide)
    const unsigned heapK = (unsigned)(ESP.getFreeHeap() / 1024U);
    snprintf_P(status, sizeof status, PSTR("%s %ub %.0fpl/s %.0ffps %uK"), transportTag(cur.transport),
             (unsigned)cur.bits, plane_rate, frame_rate, heapK);
    if (OledMenuCanvas::textWidthSmall(status) > 114)
      snprintf_P(status, sizeof status, PSTR("%s %ub %.0fp %.0ff %uK"), transportTag(cur.transport),
               (unsigned)cur.bits, plane_rate, frame_rate, heapK);
  }
  drawHud(p, label, value, status);
  if (demoIsGame(live.demo)) gameBody(set, p);
  else drawDemoBody(p, live.demo, g_demo.demo_frame);
}
static uint8_t drawSet() { return nsets == 2 ? (uint8_t)(stream.set ^ 1) : 0; }

// "Apply settings?" is an ordinary 1-bit screen. The grey session is stopped and the panel set up again first,
// so the question stays readable even when the settings being tried made the picture unreadable.
static void drawPrompt() {
  OledMenuCanvas& c = oled_menu_canvas;
  c.clear();
  deviceOledScreens::titleBand(c, FT("APPLY SETTINGS?"), nullptr);   // Texts and formats in flash
  char a[40], b[40];
  int n = snprintf_P(a, sizeof a, PSTR("%ub %s "), (unsigned)live.bits, transportName(live.transport));
  for (int k = 0; k < live.bits && n > 0 && n < (int)sizeof a; ++k)
    n += k ? snprintf_P(a + n, sizeof a - n, PSTR("/%u"), (unsigned)live.contrast[k]) : snprintf_P(a + n, sizeof a - n, PSTR("%u"), (unsigned)live.contrast[k]);
  snprintf_P(b, sizeof b, PSTR("D5 %02X D9 %02X DB %02X %s"), (unsigned)((live.osc << 4) | (live.divider - 1)),
             (unsigned)((live.precharge2 << 4) | live.precharge1), (unsigned)VCOMH_CODES[live.vcomh & 3], live.plane_t10 ? FT("hold") : FT("free"));
  c.drawTextClippedSmall(2, 19, a, true, 124);
  c.drawTextClippedSmall(2, 28, b, true, 124);
  // The choices in the bigger Nx7 font, centred as one row with 8 px between the boxes.
  char o[3][8]; int w[3], total = 0;
  for (int i = 0; i < 3; ++i) { copyP(o[i], sizeof o[i], DIALOG_OPT[i]); w[i] = OledMenuCanvas::textWidth(o[i]) + 6; total += w[i]; }
  int x = (OLED_MENU_W - total - 2 * 8) / 2;
  for (int i = 0; i < 3; ++i) {
    if (i == g_demo.dialog_sel) c.fillRect(x, 38, w[i], 11, true);
    c.drawTextClipped(x + 3, 39, o[i], i != g_demo.dialog_sel, w[i] - 3);
    x += w[i] + 8;
  }
  c.drawTextClippedSmall(2, 55, g_demo.dialog_sel == 0 ? FT("Save, back to the menu") : g_demo.dialog_sel == 1 ? FT("Drop changes, back to menu") : FT("Back to the demo"), true, 124);
  oledMenuPresent();                                    // normal 1-bit flush (no grey session runs now)
}
static void demoDrawAllSets() { for (uint8_t s = 0; s < nsets; ++s) demoDrawInto(s); }

static void labLogRow();
static bool demoStart() {
  if (demo) return true;
  settingsLoad();
  if (active) sessionEnd();
  live = saved; g_demo.demo_before = saved;
  g_demo.demo_row = R_DEMO; g_demo.dialog = false; g_demo.dialog_sel = 0; g_demo.demo_frame = 0; g_demo.game_last_demo = 0xFF;
  if (!sessionBegin(live, true)) return false;
  demoDrawAllSets();
  present();
  g_demo.demo_dirty = false;
  labLogRow();                                          // Where the cursor starts
  return true;
}
// Leave the demo for the menu (the prompt already stopped the grey session and set the panel up for 1-bit).
static void demoExit(bool keep) {
  if (keep) { saved = live; settingsSave(); }
  else live = saved;
  if (active) sessionStop();
  gameWorldEnd();                                       // The demo world is never kept
  demo = false; g_demo.dialog = false;
  menu_dirty = true;
  if (keep) platformLog("[OLED2] demo closed, settings applied\n"); else platformLog("[OLED2] demo closed, changes dropped\n");
}
// Apply a settings change to the running demo session.
static void demoApply(uint8_t ch) {
  if (ch & CH_RESTART) {
    // Going from SPI back to I2C needs the LovyanGFX init (it takes the pins back); so does every SPI clock
    // change (the owner's request: a panel confused by a too-fast clock starts clean). Other restarts keep the panel.
    const bool reinit = (cur.transport != T_I2C && live.transport == T_I2C) || (ch & CH_REINIT);
    sessionStop(reinit);
    if (ch & CH_REINIT) platformLog("[OLED2] %s clock changed: panel re-initialised\n", live.transport == T_I2C ? FT("I2C") : FT("SPI"));
    if (!sessionStart(live)) {                         // e.g. not enough heap for 4 planes: back to what ran before
      live.bits = cur.bits; live.transport = cur.transport; live.double_buf = cur.double_buf;
      platformLog("[OLED2] change not possible, kept the previous setup\n");
      sessionStart(live);
    }
    demoDrawAllSets();
    g_demo.demo_dirty = false;
    present();
    return;
  }
  const bool async = transportAsync(cur.transport) && fastAsyncRunning();
  if (ch & (CH_HEADS | CH_SETUP)) {
    if (async) fastAsyncStop();
    const uint8_t transport = cur.transport, bits = cur.bits, buf = cur.double_buf;
    const Settings before = cur;
    cur = live; cur.transport = transport; cur.bits = bits; cur.double_buf = buf;
    // A stream that cannot be built (a buffer too small for these settings) must never be streamed: keep the
    // previous settings instead (a half-built page list crashed the SPI interrupt).
    if (transport != T_I2C && !buildStreams()) {
      platformLog("[OLED2] ERROR | these settings do not fit the stream buffers; kept the previous ones\n");
      cur = before; live = before; live.transport = transport; buildStreams();
    }
    if (ch & CH_SETUP) sendSetup();
  } else {
    const uint8_t transport = cur.transport, bits = cur.bits, buf = cur.double_buf;
    cur = live; cur.transport = transport; cur.bits = bits; cur.double_buf = buf;
  }
  g_demo.demo_dirty = true;
}
// The tuning demo ("lab") logs every move: the row the cursor is on with its value, every value change
// (before -> after, "(held)" for auto-repeats), the Apply dialog's choices.
static void labLogRow() {
  char lb[24], v[24];
  rowText(g_demo.demo_row, live, spiAvailable(), lb, sizeof lb, v, sizeof v);
  platformLog("[OLED2] lab row: %s = %s\n", lb, v);
}
static void demoInput(int nav, int adj, bool select, uint16_t repeat) {
  if (!demo) return;
  if (g_demo.dialog) {
    if (repeat) return;                                 // The Apply dialog does not auto-repeat
    char opt[8];
    if (adj) { g_demo.dialog_sel = (uint8_t)((g_demo.dialog_sel + (adj < 0 ? 2 : 1)) % 3); drawPrompt();
               copyP(opt, sizeof opt, DIALOG_OPT[g_demo.dialog_sel]); platformLog("[OLED2] lab dialog: %s\n", opt); }
    if (select) {
      copyP(opt, sizeof opt, DIALOG_OPT[g_demo.dialog_sel]);
      platformLog("[OLED2] lab dialog chosen: %s\n", opt);
      if (g_demo.dialog_sel == 0) { demoExit(true); return; }
      if (g_demo.dialog_sel == 1) { live = g_demo.demo_before; demoExit(false); return; }
      g_demo.dialog = false;                                   // Cancel: back to the grey demo where it was
      if (!sessionStart(live)) { platformLog("[OLED2] demo could not restart\n"); demoExit(false); return; }
      demoDrawAllSets(); present(); g_demo.demo_dirty = false;
    }
    return;
  }
  if (select) {                                         // Ask in plain 1-bit
    platformLog("[OLED2] lab: Apply settings? (Yes/No/Cancel)\n");
    g_demo.dialog = true; g_demo.dialog_sel = 0;
    sessionStop();
    drawPrompt();
    return;
  }
  // Up/Down pick the HUD row (Down = next, the hint under the value), Left/Right change its value
  // (Right = +1, the "<" ">" around the value), as on the Grey Settings menu page.
  const int rowDir = nav, valDir = adj;
  if (rowDir) { g_demo.demo_row = rowStep(g_demo.demo_row, rowDir, live); g_demo.demo_dirty = true; labLogRow(); }   // Logged
  if (valDir && !repeat && rowOpenTarget(g_demo.demo_row) < R_COUNT) {   // Left/Right open a plane's page, or go Back
    g_demo.demo_row = rowOpenTarget(g_demo.demo_row); g_demo.demo_dirty = true; labLogRow();
    return;
  }
  int vd = valDir;
  if (vd && repeat && !rowRepeats(g_demo.demo_row)) vd = 0;    // A held key repeats only cheap rows
  if (vd) {
    char lb[24], before[24], after[24];                 // Every value change goes to the log
    rowText(g_demo.demo_row, live, spiAvailable(), lb, sizeof lb, before, sizeof before);
    const uint8_t row = g_demo.demo_row;
    const uint8_t ch = rowAdjust(g_demo.demo_row, vd, live, spiAvailable(), repeat);
    rowText(row, live, spiAvailable(), lb, sizeof lb, after, sizeof after);
    platformLog("[OLED2] lab %s: %s -> %s%s\n", lb, before, after, repeat ? FT(" (held)") : "");
    if (!rowVisible(g_demo.demo_row, live, rowPage(g_demo.demo_row))) g_demo.demo_row = rowStep(g_demo.demo_row, -1, live);   // e.g. fewer bits hid this plane row
    demoApply(ch);
    g_demo.demo_dirty = true;
  }
}

// From loop(): demo frames and refresh, and the planes/s log for any session.
static void service() {
  probeService();
  if (!active) return;
  const uint32_t now = millis();
  const float before = frame_rate;
  updateRate(now);
  if (!demo) return;
  if (frame_rate != before) g_demo.demo_dirty = true;         // status line shows the new rates
  const bool async = transportAsync(cur.transport);
  const bool moves = demoMoves(live.demo);
  bool draw = g_demo.demo_dirty || moves;
  if (async && nsets == 2 && stream.swap_req) draw = false;                     // the drawn set is not shown yet
  if (async && nsets == 1 && moves && !g_demo.demo_dirty && stream.cycles_done == g_demo.demo_last_cycle) draw = false;   // 1 step per cycle
  if (draw) {
    demoDrawInto(drawSet());
    if (moves) ++g_demo.demo_frame;
    ++frames_drawn;
    g_demo.demo_last_cycle = stream.cycles_done;
    g_demo.demo_dirty = false;
    present();
  } else if (!async) {
    present();                                          // blocking transports must keep cycling the planes
  }
}
}  // namespace oled2
