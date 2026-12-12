#pragma once
// V63cs: SSD1306 (OLED) drawing, moved out of device_ui.h: menu canvas and panel, preview on the TFT, special
// screens (Wi-Fi manager, log viewer), the menu screen, and OLED-only gameplay.
// Included by device_ui.h after device_ui_tft.h; not meant to be included on its own.
// SSD1306 menu content is separate from input/action handling. The physical
// OLED binds to LovyanGFX's panel buffer. Preview builds allocate their portable
// 1 KiB canvas lazily from the heap, so OLED storage does not occupy static DRAM
// in builds where the feature is disabled.
static OledMenuCanvas oled_menu_canvas;

// OLED-only animation state. The menu itself remains event-driven; these
// clocks request a redraw only while a marquee is moving or a HUD slide changes.
// Plain one-line text of the shared menu description: ANSI colour sequences removed, runs of white space
// collapsed. Reads flash or RAM through menuTftDescriptionChar(). Truncates at cap-1.
static void menuPlainDescription(const DeviceMenuItem& item, char* out, size_t cap) {
  if (!cap) return;
  size_t n = 0; bool space = true;
  const char* text = item.tftDescription;
  if (text) {
    for (size_t i = 0; n + 1 < cap; ) {
      const char ch = menuTftDescriptionChar(text, i++, item.tftDescriptionInProgmem);
      if (!ch) break;
      if ((uint8_t)ch == 0x1B) {                       // ESC [ ... final byte (@..~)
        if (menuTftDescriptionChar(text, i, item.tftDescriptionInProgmem) == '[') {
          ++i;
          for (;;) {
            const char c = menuTftDescriptionChar(text, i++, item.tftDescriptionInProgmem);
            if (!c || (c >= '@' && c <= '~')) break;
          }
        }
        continue;
      }
      if (ch == ' ' || ch == '\t' || ch == '\n') { if (!space) out[n++] = ' '; space = true; continue; }
      out[n++] = ch; space = false;
    }
  }
  while (n && out[n - 1] == ' ') --n;
  out[n] = 0;
}

static uint32_t oled_menu_hud_last_ms = 0;
static OledMarqueeState oled_menu_marquee = {0, 0, 0, 0};
static int oled_menu_row1_w = 0;
static int oled_menu_row2_w = 0;
static int oled_menu_hud_slide = 0;
static const uint32_t OLED_MENU_HUD_SLIDES = 4;   // V63fp: STA, AP, URL, clients + heap
static int oled_menu_scroll_state = -1;
static int oled_menu_scroll_cursor = -1;

static void oledMenuAnimationTick(uint32_t now) {
  bool redraw = false;
  if (oled_menu_hud_last_ms == 0) oled_menu_hud_last_ms = now;
  if ((uint32_t)(now - oled_menu_hud_last_ms) >= 4000U) {
    const uint32_t steps = (uint32_t)(now - oled_menu_hud_last_ms) / 4000U;
    oled_menu_hud_last_ms += steps * 4000U;
    oled_menu_hud_slide = (int)(((uint32_t)oled_menu_hud_slide + steps) % OLED_MENU_HUD_SLIDES);   // V63fp: 4 slides
    redraw = true;
  }

  if (oledMarqueeTick(oled_menu_marquee, now)) redraw = true;
  if (redraw) menu_dirty = true;
}

// V63bs: with an OLED the canvas is bound to the panel at boot; without one (TFT, or the TFT preview build) the
// canvas gets its own 1 KB buffer on first use.
static uint8_t* oled_menu_framebuffer = nullptr;
static bool ensureOledMenuCanvas() {
  if (oled_menu_canvas.hasTarget()) return true;
  if (displayHasOled()) return false;
  oled_menu_framebuffer = (uint8_t*)malloc(OLED_MENU_FB_SIZE);
  if (!oled_menu_framebuffer) return false;
  memset(oled_menu_framebuffer, 0, OLED_MENU_FB_SIZE);
  oled_menu_canvas.bind(oled_menu_framebuffer);
  return true;
}

#if MINESPCLONE_SSD1306_MENU
static int oled_direct_mode = 0;   // V63dz: platformOledDirectProbe() result at boot (0 sink, 1 identity, 2 flip180)
// Start the SSD1306 found by displayDetect() and point the 1-bit canvas at its page buffer (setup() and host tools).
static bool oledMenuAttachPanel() {
  if (!platformBeginSsd1306Menu()) return false;
  const int direct = platformOledDirectProbe();
  oled_direct_mode = direct;
  if (direct != 0) {
    oled_menu_canvas.bindDirect(oled.framebuffer(), direct == 2);
    platformLog("[OLED] direct page framebuffer (%s)\n", direct == 2 ? "flip180" : "identity");
  } else {
    oled_menu_canvas.bindPixelSink(&oled, platformOledMenuDrawPixel, platformOledMenuClear);
    platformLog("[OLED] direct probe failed; using per-pixel sink\n");
  }
  return true;
}
// V63dz: after a 2-bit session: run the LovyanGFX panel init again (contrast, addressing, I2C pins after the SPI
// transport) and bind the menu canvas to its page buffer again (the pointer may change).
static void oledMenuReattach() {
  if (!platformBeginSsd1306Menu()) { platformLog("[OLED] panel re-init failed after 2-bit mode\n"); return; }
  if (oled_direct_mode != 0) oled_menu_canvas.bindDirect(oled.framebuffer(), oled_direct_mode == 2);
}
#endif

#if MINESPCLONE_OLED_MENU_PREVIEW
static uint16_t oled_preview_row[OLED_MENU_W];
#endif

// Push the finished 128x64 canvas to the panel (SSD1306) or the TFT preview.
static void oledMenuPresent() {
#if MINESPCLONE_SSD1306_MENU
  if (oled2::sessionActive()) { oled2::present(); return; }   // V63dz: 2-bit planes (demo or gameplay)
  if (displayHasOled()) {
    if (!platformPresentOledMenu(oled_menu_canvas.pixels, OLED_MENU_FB_SIZE))
      platformLog("[OLED] Menu frame not sent (display unavailable)\n");
    return;
  }
#endif
#if MINESPCLONE_OLED_MENU_PREVIEW
  lcd.fillScreen(TFT_BLACK);
  lcd.startWrite();
  for (int y = 0; y < OLED_MENU_H; ++y) {
    const uint16_t lit = y < 16 ? rgb565(255, 218, 72) : rgb565(38, 145, 210);
    for (int x = 0; x < OLED_MENU_W; ++x)
      oled_preview_row[x] = oled_menu_canvas.pixel(x, y) ? lit : TFT_BLACK;
    lcd.pushImage(0, 32 + y, OLED_MENU_W, 1, oled_preview_row);
  }
  lcd.endWrite();
  lcd.drawRect(0, 31, OLED_MENU_W, OLED_MENU_H + 2, TFT_DARKGREY);
#endif
}

// 1-bit versions of the Wi-Fi manager pages and the live log viewer. Returns true when it drew the frame.
// V63dw: each special screen is its own non-inlined function, and the menu page (8 items, values, descriptions)
// is too (renderOledMenuPage). Before, the saved-log viewer ran its file reads on top of the page's unused ~770 B
// frame and the About arrays; the owner's V63dv capture showed 576 B of stack left while viewing a long log.
static __attribute__((noinline)) void renderOledWifiPage() {
  if (wifi_ui_page == 1) {
    deviceOledScreens::ScanView v{wifi_scan_state, wifi_scan_count, wifi_scan_cursor, wifi_scan_ssids,
                                  wifi_scan_rssi, wifi_scan_locked, (unsigned)(millis() / 250U)};
    deviceOledScreens::renderScan(oled_menu_canvas, v);
  } else if (wifi_ui_page == 2) {
    deviceOledScreens::KeyboardView v{wifi_keyboard_upper != 0, wifi_keyboard_numbers != 0, wifi_keyboard_symbols != 0,
                                      wifi_password_visible != 0, wifi_keyboard_key,
                                      wifi_candidate_ssid, wifi_password_input, wifi_keyboard_lock,
                                      wifi_password_cursor, wifiCaretOn(millis()), wifi_clear_armed};
    wifi_caret_shown = (int8_t)v.caretOn;
    deviceOledScreens::renderKeyboard(oled_menu_canvas, v);
  } else {
    deviceOledScreens::renderConnect(oled_menu_canvas, wifi_manager_connect_state, wifi_candidate_ssid);
  }
}

// About only: sprite slices, the logo and the big title rows, then the window itself.
static __attribute__((noinline)) void renderOledAboutWindow(const char* title, char (*lines)[28], bool* alerts, unsigned maxOffset) {
  static const unsigned kRows = deviceOledScreens::LOG_ROWS;
  aboutSprites::Sprite spr[kRows]; bool hasSpr[kRows]; int slice[kRows];   // V63cw: sprite marker rows draw a slice instead
  for (unsigned r = 0; r < kRows; ++r) {
    slice[r] = 0; hasSpr[r] = aboutSprites::marker(lines[r], slice[r], spr[r]);
    if (hasSpr[r]) lines[r][0] = '\0';
  }
  int logo[kRows]; char big[kRows][28];                       // V63dd: logo slices and the big title row
  for (unsigned r = 0; r < kRows; ++r) {
    logo[r] = menuAboutLogoSlice(lines[r]);
    const char* t = menuAboutTitle(lines[r]);
    big[r][0] = '\0';
    if (t) platformSnprintf(big[r], sizeof(big[r]), "%s", t);
    if (logo[r] >= 0 || t) lines[r][0] = '\0';
  }
  deviceOledScreens::LogWindow w{title, menu_saved_log_scroll, maxOffset, kRows, lines, alerts};
  deviceOledScreens::renderLogWindow(oled_menu_canvas, w);
  for (unsigned r = 0; r < kRows; ++r) {
    if (!hasSpr[r]) continue;
    const aboutSprites::Sprite& s = spr[r];
    const int y0 = 18 + (int)r * 9, x0 = (OLED_MENU_W - s.w) / 2;
    for (int dy = 0; dy < 9 && y0 + dy < OLED_MENU_H; ++dy)
      for (int bx = 0; bx < s.w; ++bx)
        if (aboutSprites::oledLit(s, aboutSprites::pixelIndex(s, bx, slice[r] * 9 + dy)))
          oled_menu_canvas.fillRect(x0 + bx, y0 + dy, 1, 1, true);
  }
  for (unsigned r = 0; r < kRows; ++r) {                      // V63dd: 30x28 cube centred in its four 9 px rows
    const int y = 18 + (int)r * 9;
    if (logo[r] >= 0)
      deviceOledScreens::splashBlockScaled(oled_menu_canvas, (OLED_MENU_W - 30) / 2, y - logo[r] * 9 + 4, 2, y, y + 9 < OLED_MENU_H ? y + 9 : OLED_MENU_H);
    if (big[r][0]) oled_menu_canvas.drawTextBig((OLED_MENU_W - OledMenuCanvas::textWidthBig(big[r])) / 2, y, big[r]);
  }
}

static __attribute__((noinline)) void renderOledSavedLog() {
  static const unsigned kRows = deviceOledScreens::LOG_ROWS;
  char lines[kRows][28];
  bool alerts[kRows];
  unsigned maxOffset = 0;
  static char title[24];                                    // V63eo: room for "Minespclone Vxxyy"
  const char* base = strrchr(menu_log_view_path, '/');
  const char* digits = base ? base + 1 + 8 : "";           // "session_000002.txt" -> "000002"
  if (menuViewingAbout()) platformSnprintf(title, sizeof(title), "Minespclone " MINESPCLONE_VERSION);   // V63eo (was "ABOUT")
  else platformSnprintf(title, sizeof(title), "LOG #%.6s", strlen(digits) >= 6 ? digits : "?");
  if (!menuLogFetchSavedWindow(kRows, lines, alerts, menu_saved_log_scroll, maxOffset))
    platformSnprintf(lines[0], sizeof(lines[0]), "Cannot open file");
  if (menuViewingAbout()) { renderOledAboutWindow(title, lines, alerts, maxOffset); return; }
  deviceOledScreens::LogWindow w{title, menu_saved_log_scroll, maxOffset, kRows, lines, alerts};
  deviceOledScreens::renderLogWindow(oled_menu_canvas, w);
}

static __attribute__((noinline)) void renderOledLiveLog() {
  // 5 rows x 24 columns from the shared MenuConsole window; red cells mark an alert row.
  static const unsigned kRows = deviceOledScreens::LOG_ROWS;
  char lines[kRows][28];
  bool alerts[kRows];
  const unsigned maxOffset = menu_console.maxHistoryOffsetFor(kRows);
  if (menu_history_scroll > maxOffset) menu_history_scroll = maxOffset;
  for (unsigned r = 0; r < kRows; ++r) {
    unsigned n = 0;
    alerts[r] = false;
    for (unsigned col = 0; col < MenuConsole::COLS; ++col) {
      lines[r][n++] = menu_console.windowChar(r, col, menu_history_scroll, kRows);
      if (menu_console.windowColor(r, col, menu_history_scroll, kRows) != 0xC618) alerts[r] = true;
    }
    while (n && lines[r][n - 1] == ' ') --n;
    lines[r][n] = '\0';
  }
  deviceOledScreens::LogWindow w{"LIVE LOG", menu_history_scroll, maxOffset, kRows, lines, alerts};
  deviceOledScreens::renderLogWindow(oled_menu_canvas, w);
}

// V63ga: Memory diag on the OLED: title band, then 4 rows of 12 px in the body (text + a 3 px bar for the first three).
static void renderOledMemDiag() {
  OledMenuCanvas& c = oled_menu_canvas;
  const MemDiag d = memDiagSample();
  c.clear();
  char right[12]; platformSnprintf(right, sizeof(right), "%u B", (unsigned)d.peak);   // peak free heap
  // V63gb: the drawing code reads RAM; a flash (PSTR) string passed straight in crashed the board (Exception 3).
  char title[8]; platformFlashCopy(title, sizeof title, platformFlashP("MEMORY"));
  deviceOledScreens::titleBand(c, title, right, 10);
  char names[3][6];
  platformFlashCopy(names[0], sizeof names[0], platformFlashP("Free"));
  platformFlashCopy(names[1], sizeof names[1], platformFlashP("Block"));
  platformFlashCopy(names[2], sizeof names[2], platformFlashP("Low"));
  const uint32_t vals[3] = {d.free, d.block, d.low};
  char t[28];
  for (int r = 0; r < 3; ++r) {
    const int y = 17 + r * 12;
    const unsigned pct = memDiagPct(vals[r], d.peak);
    c.drawTextClipped(1, y, names[r], true, 34);
    platformSnprintf(t, sizeof(t), "%u B", (unsigned)vals[r]);
    c.drawTextClipped(34, y, t, true, 62);
    platformSnprintf(t, sizeof(t), "%u%%", pct);
    c.drawTextClipped(OLED_MENU_W - OledMenuCanvas::textWidth(t) - 1, y, t, true, 30);
    const int w = (int)((OLED_MENU_W - 2) * (pct > 100U ? 100U : pct) / 100U);
    c.hline(1, y + 10, OLED_MENU_W - 2, true);                     // track
    c.fillRect(1, y + 8, w, 3, true);                               // bar
  }
  platformSnprintf(t, sizeof(t), "Stk %u B  Frag %u%%", (unsigned)d.stack, (unsigned)d.frag);
  c.drawTextClipped(1, 17 + 3 * 12, t, true, OLED_MENU_W - 2);
}

static bool renderOledSpecialScreen() {
  // No dirty-flag test here: renderMenuScreen() clears menu_dirty before it calls us, and a special screen must win
  // over the plain menu page every time it is asked to draw (V63aq).
  const bool wifiPage = app_state == STATE_MENU_WIFI && wifi_ui_page != 0;
  if (!wifiPage && !menu_show_log && !menu_show_file_log && !menu_show_mem_diag) return false;
  if (menu_show_mem_diag) renderOledMemDiag();          // V63ga
  else if (wifiPage) renderOledWifiPage();
  else if (menu_show_file_log) renderOledSavedLog();
  else renderOledLiveLog();
  menu_dirty = false; menu_status_dirty = false; menu_console_dirty = false;
  oledMenuPresent();
  return true;
}

static __attribute__((noinline)) void renderOledMenuPage() {   // V63dw: the plain menu page, its own stack frame
  DeviceMenuItem sharedItems[8] = {};
  char values[8][20] = {};
  int count = 0;
  menuBuildItems(sharedItems, values, count);
  if (count <= 0) return;
  if (menu_cursor < 0) menu_cursor = 0;
  if (menu_cursor >= count) menu_cursor = (int8_t)(count - 1);

  const char* title = menuTitleForState();
  char pageText[12];
  platformSnprintf(pageText, sizeof(pageText), "%d/%d", (int)menu_cursor + 1, count);

  // Both displays read the description from the same shared table (by item ID).
  menuAssignTftDescriptions(sharedItems, count);
  char description1[160];
  char description2[2] = "";
  menuPlainDescription(sharedItems[(int)menu_cursor], description1, sizeof(description1));
  oled_menu_row1_w = OledMenuCanvas::textWidthSmall(description1);
  oled_menu_row2_w = 0;
  const int maxT = oledMarqueeOverflowPx(oled_menu_row1_w);

  // Restart the marquee whenever the selected item/page (or its text length) changes.
  if (oled_menu_scroll_state != (int)app_state ||
      oled_menu_scroll_cursor != (int)menu_cursor ||
      oled_menu_marquee.maxT != maxT) {
    oled_menu_scroll_state = (int)app_state;
    oled_menu_scroll_cursor = (int)menu_cursor;
    oledMarqueeReset(oled_menu_marquee, millis(), maxT);
  }
  const int scroll1 = oledMarqueeScrollPx(oled_menu_marquee.t, oled_menu_row1_w);
  const int scroll2 = 0;

  const bool staAvailable = cfg.wifi_mode != 1;
  const bool apAvailable = cfg.wifi_mode != 2;
  const bool staConnected = staAvailable && ws_ctrl.sta_connected;
  const bool apActive = apAvailable && ws_ctrl.ap_ip_str[0] &&
      strcmp(ws_ctrl.ap_ip_str, "0.0.0.0") != 0;
  char hud1[40], hud2[2];
  if (oled_menu_hud_slide == 0) {
    if (!staAvailable) platformSnprintf(hud1, sizeof(hud1), "STA DISABLED");
    else if (staConnected) platformSnprintf(hud1, sizeof(hud1), "STA READY: %s", ws_ctrl.sta_ip_str);
    else if (ws_ctrl.sta_connecting) platformSnprintf(hud1, sizeof(hud1), "STA AVAILABLE / CONNECTING");
    else platformSnprintf(hud1, sizeof(hud1), "STA AVAILABLE / WAITING");
  } else if (oled_menu_hud_slide == 1) {
    if (!apAvailable) platformSnprintf(hud1, sizeof(hud1), "AP DISABLED");
    else if (apActive) platformSnprintf(hud1, sizeof(hud1), "AP READY: %s", ws_ctrl.ap_ip_str);
    else platformSnprintf(hud1, sizeof(hud1), "AP AVAILABLE / INACTIVE");
  } else if (oled_menu_hud_slide == 2) {
    platformSnprintf(hud1, sizeof(hud1), "http://%s.local", MINESPCLONE_HOSTNAME);
  } else {
    platformSnprintf(hud1, sizeof(hud1), "Client: %u  Heap free: %uKB",
                     (unsigned)ws_ctrl.client_count, (unsigned)(ESP.getFreeHeap() / 1024U));
    if (OledMenuCanvas::textWidthSmall(hud1) > OLED_MENU_W - 4)   // too wide for 124 px: shorter wording
      platformSnprintf(hud1, sizeof(hud1), "Cli: %u  Heap: %uKB",
                       (unsigned)ws_ctrl.client_count, (unsigned)(ESP.getFreeHeap() / 1024U));
  }
  hud2[0] = '\0';   // one-line HUD since V63ao

  OledMenuItem oledItems[8] = {};
  for (int i = 0; i < count; ++i) {
    oledItems[i].label = sharedItems[i].label;
    oledItems[i].value = sharedItems[i].value;
  }
  renderOledMenu(oled_menu_canvas, title, pageText, oledItems, count,
                 menu_cursor, description1, description2, hud1, hud2,
                 menu_scroll_direction, true, true,
                 scroll1, scroll2);

  oledMenuPresent();
}

static void renderOledMenuScreen() {
  oled_game_clear_pending = true;
  if (!ensureOledMenuCanvas()) {
    platformLog("[OLED] Menu framebuffer unavailable; using TFT menu\n");
    if (displayHasTft()) renderMenuScreenTft();
    return;
  }
  if (renderOledSpecialScreen()) return;
  renderOledMenuPage();
}

// OLED gameplay (V63bs: compiled in every build, used when the game is shown on the OLED).
// OLED-only gameplay: strips are dithered into the 1-bit canvas as they are produced (oledGameplayPixels),
// rows 0..15 carry the HUD (refreshed at 4 Hz), rows 16..63 the 48-row centre crop of the 128x112 view.
// V63fj: Floyd-Steinberg to the 2^N grey levels (FS Dither in grey gameplay): the same carry rules as fsDiffuseRow,
// the error measured against the nearest level instead of black/white.
static void greyDiffuseRow(const oled2::Planes& planes, const uint16_t* px, int y, int* lastY, int16_t* err, int bias, bool invert) {
  int16_t* cur = err; int16_t* next = err + 130;
  if (y <= *lastY) { for (int i = 0; i < 260; ++i) err[i] = 0; }
  else for (int i = 0; i < 130; ++i) { cur[i] = next[i]; next[i] = 0; }
  *lastY = y;
  const int top = (int)planes.top();
  for (int x = 0; x < OLED_MENU_W; ++x) {
    const int v = deviceOledScreens::ditherTone(px[x], bias) + cur[x + 1];
    int lv = (v * top + 127) / 255; if (v < 0) lv = 0; if (lv > top) lv = top; if (lv < 0) lv = 0;
    const int e = v - lv * 255 / top;
    cur[x + 2] += (int16_t)(e * 7 / 16);
    next[x] += (int16_t)(e * 3 / 16);
    next[x + 1] += (int16_t)(e * 5 / 16);
    next[x + 2] += (int16_t)(e / 16);
    planes.set(x, y, (unsigned)(invert ? top - lv : lv));
  }
}
static void oledGameplayPixelsImpl(int x, int y, int w, int h, const uint16_t* px) {
  if (!px) return;
  const int top = deviceOledScreens::gameCropTop(VIEW_H);
  // V63dx: the 4x2 Bayer turns 2x4 (transposed) while V-Sweep renders; read per strip, so a renderer change applies at once.
  const uint8_t mode = oled_dither == DITHER_FS ? (uint8_t)DITHER_THRESHOLD
                     : (oled_dither == DITHER_BAYER42 && vertical_sweep) ? (uint8_t)DITHER_BAYER24 : oled_dither;
  if (oled2::sessionActive()) {   // V63dz/V63ea: grey gameplay, every output mode dithered to 2^N levels over N planes
    // V63fj: with the output mode's own dither between neighbouring levels (was always the 4x4 Bayer).
    const oled2::Planes planes = oled2::drawPlanes();
    const unsigned topLevel = planes.top();
    for (int yy = 0; yy < h; ++yy) {
      const int sy = y + yy - top;
      if (sy < 0 || sy >= deviceOledScreens::GAME_ROWS) continue;
      const int dy = deviceOledScreens::BODY_Y + sy;
      if (oled_dither == DITHER_FS && w == OLED_MENU_W && x == 0) {
        if (!fs_err) fs_err = (int16_t*)calloc(260, sizeof(int16_t));
        if (fs_err) { greyDiffuseRow(planes, px + yy * w, dy, &fs_last_y, fs_err, oled_brightness, oled_invert); continue; }
      }
      for (int xx = 0; xx < w; ++xx) {
        unsigned lv = deviceOledScreens::greyLevelMode(px[yy * w + xx], x + xx, dy, mode, oled_brightness, planes.n);
        if (oled_invert) lv = topLevel - lv;
        planes.set(x + xx, dy, lv);
      }
    }
    return;
  }
  for (int yy = 0; yy < h; ++yy) {
    const int sy = y + yy - top;
    if (sy < 0 || sy >= deviceOledScreens::GAME_ROWS) continue;
    const int dy = deviceOledScreens::BODY_Y + sy;
    if (oled_dither == DITHER_FS && w == OLED_MENU_W && x == 0) {
      if (!fs_err) fs_err = (int16_t*)calloc(260, sizeof(int16_t));
      if (fs_err) {
        deviceOledScreens::fsDiffuseRow(oled_menu_canvas, px + yy * w, dy, &fs_last_y, fs_err, oled_brightness, oled_invert);
        continue;
      }
    }
    for (int xx = 0; xx < w; ++xx)
      oled_menu_canvas.setPixel(x + xx, dy, deviceOledScreens::ditherPixelMode(px[yy * w + xx], x + xx, dy, mode, oled_brightness, oled_invert));
  }
}

static void oledGameplayPixels(int x, int y, int w, int h, const uint16_t* px) {
  RPROF_T0(rp_d);
  oledGameplayPixelsImpl(x, y, w, h, px);
  RPROF_ADD(rp_d, dither_cyc);
}

// Per-second OLED gameplay timing (printed next to [FPS]): render = engine trace + dither into the 1-bit canvas
// (includes platformYield() calls inside the renderer), hud = HUD/crosshair draw, flush = I2C transfer of the canvas.
struct OledGameTiming { uint32_t render_us, hud_us, flush_us, max_render_us, max_flush_us, frames, other_us, period_frames; };
static OledGameTiming oled_game_timing = {};
static void oledGameTimingReport() {
  OledGameTiming& t = oled_game_timing;
  if (!t.frames) return;
  {
    // Render split (V-Sweep only): trace = render - dither - shade - sky - yield. Cycles -> ms at the CPU clock.
    const float mhz = (float)ESP.getCpuFreqMHz();
    const float per = 1000.0f * mhz * t.frames;
    const RenderProf& r = render_prof;
    const float dith = r.dither_cyc / per, shade = r.shade_cyc / per, sky = r.sky_cyc / per, yld = r.yield_cyc / per;
    const float render = t.render_us / 1000.0f / t.frames;
    float trace = render - dith - shade - sky - yld; if (trace < 0) trace = 0;
    platformSerialPrintf("[RENDER-SPLIT] trace %.1f | shade %.1f | dither %.1f | sky %.1f | yield %.1f ms/frame | other(loop outside render) %.1f ms/frame\n",
                         trace, shade, dith, sky, yld, t.period_frames ? t.other_us / 1000.0f / t.period_frames : 0.0f);
    render_prof = RenderProf{};
  }
  platformSerialPrintf("[OLED-TIME] render %.1f ms avg (max %.1f) | hud %.1f ms | flush %.1f ms avg (max %.1f) | %u frames\n",
                       t.render_us / 1000.0f / t.frames, t.max_render_us / 1000.0f, t.hud_us / 1000.0f / t.frames,
                       t.flush_us / 1000.0f / t.frames, t.max_flush_us / 1000.0f, (unsigned)t.frames);
  t = OledGameTiming{};
  const LogTiming& l = log_timing;
  platformSerialPrintf("[LOG-TIME] %lu lines | serial %lu ms (max %lu us) | file %lu ms (max %lu ms) | %lu flushes | cpu %u MHz flash %lu MHz\n",
                       (unsigned long)l.lines, (unsigned long)(l.serial_us / 1000UL), (unsigned long)l.max_serial_us,
                       (unsigned long)(l.file_us / 1000UL), (unsigned long)(l.max_file_us / 1000UL), (unsigned long)l.flushes,
                       (unsigned)ESP.getCpuFreqMHz(), (unsigned long)(ESP.getFlashChipSpeed() / 1000000UL));
  log_timing = LogTiming{};
}

static void renderOledWorld(float fps) {
  if (!ensureOledMenuCanvas()) return;
  // Loop time outside this function (input, physics, streaming, WiFi): gap between frame starts minus the
  // previous frame's time inside this function. Gaps over 1 s (menus, pauses) are ignored.
  static uint32_t prev_start_us = 0, prev_total_us = 0;
  const uint32_t frame_start_us = platformMicros();
  if (prev_start_us) {
    const uint32_t gap = frame_start_us - prev_start_us;
    if (gap < 1000000UL && gap > prev_total_us) { oled_game_timing.other_us += gap - prev_total_us; ++oled_game_timing.period_frames; }
  }
  prev_start_us = frame_start_us;
  // V63dz/V63ea: grey gameplay starts with the first frame, with the settings saved from the tuning demo (and again
  // after a toggle if it could not start, e.g. not enough heap for the planes).
  if (oled2::gameplay && !oled2::sessionActive() && !oled2::gameplay_failed && cfg.play_mode != 1) {
    oled2::settingsLoad();
    if (oled2::sessionBegin(oled2::saved, false)) oled_game_clear_pending = true;
    else oled2::gameplay_failed = true;
  }
  if (oled_game_clear_pending) {
    if (oled2::sessionActive()) oled2::clearAllPlanes(); else oled_menu_canvas.clear();
    oled_game_clear_pending = false;
  }
  if (cfg.play_mode == 1) {
    oled_menu_canvas.clear();
    deviceOledScreens::titleBand(oled_menu_canvas, "SRV MODE", nullptr, 10);
    char t[28];
    platformSnprintf(t, sizeof(t), "%.1f fps  %u clients", fps, (unsigned)ws_ctrl.client_count);
    oled_menu_canvas.drawTextClippedSmall(2, 19, t, true, 124);
    platformSnprintf(t, sizeof(t), "AP %s", ws_ctrl.ap_ip_str);
    oled_menu_canvas.drawTextClippedSmall(2, 30, t, true, 124);
    platformSnprintf(t, sizeof(t), "STA %s", ws_ctrl.sta_ip_str);
    oled_menu_canvas.drawTextClippedSmall(2, 41, t, true, 124);
    platformSnprintf(t, sizeof(t), "heap %uK", (unsigned)(ESP.getFreeHeap() / 1024));
    oled_menu_canvas.drawTextClippedSmall(2, 52, t, true, 124);
  } else {
    // Only the 48-row centre crop is shown; do not trace the other 64 rows (renderer.h, row window).
    render_row_lo = deviceOledScreens::gameCropTop(VIEW_H);
    render_row_hi = render_row_lo + deviceOledScreens::GAME_ROWS;
    const uint32_t t_render0 = platformMicros();
    engineRenderViewport();
    const uint32_t render_us = platformMicros() - t_render0;
    oled_game_timing.render_us += render_us;
    if (render_us > oled_game_timing.max_render_us) oled_game_timing.max_render_us = render_us;
    render_row_lo = 0;
    render_row_hi = VIEW_H;
    const uint32_t t_hud0 = platformMicros();
    static uint32_t hud_ms = 0;
    const uint32_t now = millis();
    if (now - hud_ms >= 250U || oled2::sessionActive()) {   // grey: every frame (double buffering swaps the planes)
      hud_ms = now;
      char net[28];
      if ((now / 4000U) & 1U) platformSnprintf(net, sizeof(net), "AP %s", ws_ctrl.ap_ip_str);
      else {
        const bool sta_up = ws_ctrl.sta_ip_str[0] && strcmp(ws_ctrl.sta_ip_str, "0.0.0.0") != 0;
        platformSnprintf(net, sizeof(net), "STA %s", sta_up ? ws_ctrl.sta_ip_str : "OFFLINE");
      }
      deviceOledScreens::HudView hv{(int)(fps + 0.5f), net, active_pool_slots - poolFreeCount(), active_pool_slots,
                                    (int)player.selected_block, getBlockName(player.selected_block), (int)(ESP.getFreeHeap() / 1024U), ESP.getFreeHeap() < EMERGENCY_FREE_HEAP_BYTES + 2048U,
                                    saveFlashFull() ? "FLASH FULL" : nullptr};
      if (oled2::sessionActive()) {                      // HUD white = every plane lit
        const oled2::Planes planes = oled2::drawPlanes();
        for (int k = 0; k < planes.n; ++k) deviceOledScreens::gameHud(*planes.c[k], hv);
      } else deviceOledScreens::gameHud(oled_menu_canvas, hv);
    }
    if (cfg.show_crosshair) {
      if (oled2::sessionActive()) {
        const oled2::Planes planes = oled2::drawPlanes();
        for (int k = 0; k < planes.n; ++k) deviceOledScreens::gameCrosshair(*planes.c[k]);
      } else deviceOledScreens::gameCrosshair(oled_menu_canvas);
    }
    oled_game_timing.hud_us += platformMicros() - t_hud0;
  }
  const uint32_t t_flush0 = platformMicros();
  oledMenuPresent();
  if (cfg.play_mode != 1) {
    const uint32_t fl = platformMicros() - t_flush0;
    oled_game_timing.flush_us += fl;
    if (fl > oled_game_timing.max_flush_us) oled_game_timing.max_flush_us = fl;
    ++oled_game_timing.frames;
  }
  prev_total_us = platformMicros() - frame_start_us;
}

#include "device_oled_2bit_impl.h"   // V63dz: 2-bit sessions (needs the canvas and oledMenuReattach above)
