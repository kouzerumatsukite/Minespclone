#pragma once
// V63cs: ST7735 (TFT) drawing, moved out of device_ui.h: save progress screen, menu descriptions and console,
// saved-log viewer, Wi-Fi manager and keyboard, the menu screen, and the gameplay HUD/world output.
// Included by device_ui.h after the shared menu model; not meant to be included on its own.
static unsigned save_ui_active_map_side = 0;

// Single TFT text path: the project's variable-width font engine.
static int deviceUiDrawText(const char* text, int x, int y,
                            uint16_t foreground, uint16_t background,
                            int clipLeft = 0, int clipRight = SCREEN_W) {
  return menuFontDrawTft(text ? text : "", x, y, foreground, background,
                         clipLeft, clipRight);
}

// V63dv: the format is a flash string; call it through the deviceUiDrawTextf macro below with a literal format.
static int deviceUiDrawTextfP(int x, int y, uint16_t foreground,
                              uint16_t background, const char* format, ...) {
  char buffer[128];
  va_list args;
  va_start(args, format);
#if defined(ESP8266)
  vsnprintf_P(buffer, sizeof(buffer), format, args);
#else
  vsnprintf(buffer, sizeof(buffer), format, args);
#endif
  va_end(args);
  return deviceUiDrawText(buffer, x, y, foreground, background);
}
#define deviceUiDrawTextf(x, y, fg, bg, fmt, ...) deviceUiDrawTextfP((x), (y), (fg), (bg), platformFlashP(fmt), ##__VA_ARGS__)

static uint16_t saveUiColor(uint8_t status) {
  return status == SAVE_MAP_YELLOW ? rgb565(255, 220, 0) :
         status == SAVE_MAP_ORANGE ? rgb565(255, 135, 0) :
         status == SAVE_MAP_RED ? rgb565(255, 35, 35) :
         status == SAVE_MAP_GREEN ? rgb565(30, 220, 70) : TFT_BLACK;
}

static void saveUiGeometry(unsigned mapSide, int& mapX, int& mapY,
                           int& outerSide, int& titleY, int& barX, int& barY) {
  if (mapSide > SAVE_MAP_MAX) mapSide = SAVE_MAP_MAX;
  outerSide = int(mapSide) + 2;
  const int totalH = outerSide + 28;
  mapY = (SCREEN_H - totalH) / 2 + 12;
  mapX = (SCREEN_W - outerSide) / 2;
  titleY = mapY - 12;
  barX = (SCREEN_W - 100) / 2;
  barY = mapY + outerSide + 4;
}

static void saveUiDrawTextAndBar(const char* label, unsigned percent, uint16_t barColor,
                                 int titleY, int barX, int barY) {
  if (percent > 100) percent = 100;
  lcd.fillRect(0, titleY, SCREEN_W, 8, TFT_BLACK);
  const int textW = menuFontWidth(label);
  deviceUiDrawText(label, (SCREEN_W - textW) / 2, titleY, TFT_WHITE, TFT_BLACK);
  lcd.fillRect(barX + 1, barY + 1, 98, 10, TFT_BLACK);
  const unsigned fill = (98U * percent) / 100U;
  if (fill) lcd.fillRect(barX + 1, barY + 1, fill, 10, barColor);
}

static void platformSaveUiReset() { save_ui_active_map_side = 0; }

static void platformSaveUiBegin(const char* label, unsigned percent, uint16_t barColor,
                                unsigned mapSide) {
  if (!displayHasTft()) return;   // no TFT attached (V63bs: decided at boot)
  if (mapSide > SAVE_MAP_MAX) mapSide = SAVE_MAP_MAX;
  int mapX, mapY, outerSide, titleY, barX, barY;
  saveUiGeometry(mapSide, mapX, mapY, outerSide, titleY, barX, barY);
  save_ui_active_map_side = mapSide;
  lcd.fillScreen(TFT_BLACK);
  lcd.drawRect(mapX, mapY, outerSide, outerSide, TFT_WHITE);
  lcd.drawRect(barX, barY, 100, 12, TFT_WHITE);
  saveUiDrawTextAndBar(label, percent, barColor, titleY, barX, barY);
}

static void platformSaveUiProgress(const char* label, unsigned percent, uint16_t barColor, unsigned mapSide) {
  if (!displayHasTft()) return;   // no TFT attached (V63bs: decided at boot)
  int mapX, mapY, outerSide, titleY, barX, barY;
  saveUiGeometry(mapSide, mapX, mapY, outerSide, titleY, barX, barY);
  saveUiDrawTextAndBar(label, percent, barColor, titleY, barX, barY);
}

static void platformSaveUiClearMap(unsigned mapSide) {
  if (!displayHasTft()) return;   // no TFT attached (V63bs: decided at boot)
  if (mapSide > SAVE_MAP_MAX) mapSide = SAVE_MAP_MAX;
  int mapX, mapY, outerSide, titleY, barX, barY;
  saveUiGeometry(mapSide, mapX, mapY, outerSide, titleY, barX, barY);
  lcd.fillRect(mapX + 1, mapY + 1, int(mapSide), int(mapSide), TFT_BLACK);
}

static void platformSaveUiPaintRect(unsigned x, unsigned y, unsigned w, unsigned h, uint8_t status) {
  if (!displayHasTft()) return;   // no TFT attached (V63bs: decided at boot)
  const uint16_t color = saveUiColor(status);
  if (!w || !h || color == TFT_BLACK) return;
  int mapX, mapY, outerSide, titleY, barX, barY;
  // The active layout may be smaller than the maximum; callers pass already
  // clipped coordinates, so use the geometry established by platformSaveUiBegin.
  saveUiGeometry(save_ui_active_map_side, mapX, mapY, outerSide, titleY, barX, barY);
  if (x >= save_ui_active_map_side || y >= save_ui_active_map_side) return;
  if (x + w > save_ui_active_map_side) w = save_ui_active_map_side - x;
  if (y + h > save_ui_active_map_side) h = save_ui_active_map_side - y;
  lcd.fillRect(mapX + 1 + int(x), mapY + 1 + int(y), int(w), int(h), color);
}

// V63bq splash grass block, as a function (V63dd) so the About logo can reuse it: top diamond 2*half wide and half
// tall at (cx, y0), faces `side` px tall, two shadow lines under it. Only rows in [yMin, yMax) are drawn, so a marker
// row can draw its own 8-pixel slice. The splash calls it with half 24, side 26 (pixel-identical to V63br).
static void tftGrassBlock(int cx, int y0, int half, int side, int yMin, int yMax) {
  auto speck = [](int x, int y) { return (unsigned)((x * 31 + y * 17) ^ (x * y)) & 7U; };
  auto px = [&](int x, int y, uint16_t c) { if (y >= yMin && y < yMax) lcd.drawPixel(x, y, c); };
  for (int x = cx - half; x < cx + half; ++x) {
    const int d = x < cx ? cx - 1 - x : x - cx;          // 0 at the middle columns
    const int span = half - d;                            // half-height of the diamond at this column
    const int top = y0 + half / 2 - span / 2, bottom = y0 + half / 2 + span / 2;
    for (int y = top; y <= bottom; ++y) {                 // grass top
      const unsigned k = speck(x, y);
      px(x, y, k == 0 ? rgb565(52, 140, 44) : k == 1 ? rgb565(110, 204, 86) : rgb565(78, 172, 62));
    }
    const bool left = x < cx;
    const int fringe = 3 + (int)(speck(x, 1) & 3U);       // jagged grass edge down the side
    for (int y = bottom + 1; y <= bottom + side; ++y) {
      const unsigned k = speck(x, y);
      uint16_t c;
      if (y - bottom <= fringe) c = left ? rgb565(62, 150, 50) : rgb565(44, 116, 38);
      else if (left) c = k == 0 ? rgb565(104, 68, 38) : k == 1 ? rgb565(160, 110, 66) : rgb565(134, 90, 52);
      else c = k == 0 ? rgb565(74, 48, 26) : k == 1 ? rgb565(118, 80, 46) : rgb565(98, 64, 36);
      px(x, y, c);
    }
  }
  const int s1 = half * 5 / 6, s2 = half * 7 / 12;         // 20 and 14 for the splash's half 24
  for (int x = cx - s1; x < cx + s1; ++x) px(x, y0 + half + side + 2, rgb565(4, 6, 12));   // soft shadow line
  for (int x = cx - s2; x < cx + s2; ++x) px(x, y0 + half + side + 3, rgb565(4, 6, 12));
}
// V63dd: About logo, marker row k of MENU_ABOUT_LOGO_ROWS (rows of 8 px): a 32 px wide block, 32 rows with its shadow.
static void menuAboutLogoTft(int k, int y) { tftGrassBlock(SCREEN_W / 2, y - k * 8, 16, 12, y, y + 8); }
// V63dd: About title row: text centred in the Nx8 font.
static void menuAboutTitleTft(const char* text, int y) {
  font_load(&font_kouzuNx8, 1);
  const int tw = font_width(text);
  menuFontDrawTft(text, (SCREEN_W - tw) / 2, y, TFT_WHITE, TFT_BLACK, 0, SCREEN_W, &font_kouzuNx8);
}

// V63cw: one 8-pixel slice (marker row k) of an About sprite, centred, in its own palette.
static void menuAboutSpriteTft(const aboutSprites::Sprite& s, int k, int y) {
  const int x0 = (SCREEN_W - s.w) / 2;
  for (int dy = 0; dy < 8; ++dy)
    for (int bx = 0; bx < s.w; ++bx) {
      const uint8_t i = aboutSprites::pixelIndex(s, bx, k * 8 + dy);
      if (i) lcd.drawPixel(x0 + bx, y + dy, aboutSprites::color(s, i));
    }
}
static void menuLogRenderSavedFile(unsigned visibleRows) {
  LogReader file; file.open(menu_log_view_path);
  lcd.fillRect(0, 17, SCREEN_W, SCREEN_H - 17, TFT_BLACK);   // V63de: the viewer runs to the bottom (no footer)
  if (!file) {
    menuFontBeginTft(TFT_BLACK, 4, SCREEN_W - 4);
    char t[24]; platformFlashCopy(t, sizeof t, platformFlashP("Unable to open log file"));
    menuFontDrawTft(t, 4, 24, TFT_RED, TFT_BLACK, 4, SCREEN_W - 4);
    menuFontEndTft();
    return;
  }
  const unsigned totalRows = menu_saved_log_total_rows ? menu_saved_log_total_rows : menuLogCountVisualRows(file);
  const unsigned maxOffset = totalRows > visibleRows ? totalRows - visibleRows : 0U;
  if (menu_saved_log_scroll > maxOffset) menu_saved_log_scroll = maxOffset;
  const unsigned firstRow = totalRows > visibleRows + menu_saved_log_scroll
      ? totalRows - visibleRows - menu_saved_log_scroll : 0U;
  char rowText[MenuConsole::COLS + 1] = {};
  for (unsigned i = 0; i < firstRow; ++i)
    if (!menuLogReadVisualRow(file, rowText)) break;
  menuFontBeginTft(TFT_BLACK, 4, SCREEN_W - 4);
  for (unsigned row = 0; row < visibleRows; ++row) {
    if (!menuLogReadVisualRow(file, rowText)) break;
    int slice = 0;
    aboutSprites::Sprite spr;
    if (menuViewingAbout() && aboutSprites::marker(rowText, slice, spr)) { menuAboutSpriteTft(spr, slice, 21 + (int)row * 8); continue; }   // V63cw
    if (menuViewingAbout()) {                                                       // V63dd: logo and title rows
      const int logo = menuAboutLogoSlice(rowText);
      if (logo >= 0) { menuAboutLogoTft(logo, 21 + (int)row * 8); continue; }
      if (const char* t = menuAboutTitle(rowText)) { menuAboutTitleTft(t, 21 + (int)row * 8); continue; }
    }
    menuFontDrawTft(rowText, 4, 21 + (int)row * 8, TFT_WHITE, TFT_BLACK, 4, SCREEN_W - 4);
  }
  menuFontEndTft();
  file.close();
}

// Description text accepts ANSI SGR colors just like the rolling console.
// The cursor is the source of truth for the panel's final height.
static uint16_t menuDescriptionBasicColor(unsigned index) {
  static const uint8_t rgb[16][3] = {
    {0,0,0}, {170,0,0}, {0,170,0}, {170,85,0},
    {0,0,170}, {170,0,170}, {0,170,170}, {170,170,170},
    {85,85,85}, {255,85,85}, {85,255,85}, {255,255,85},
    {85,85,255}, {255,85,255}, {85,255,255}, {255,255,255}
  };
  if (index > 15) index = 7;
  return rgb565(rgb[index][0], rgb[index][1], rgb[index][2]);
}

static uint16_t menuDescriptionIndexedColor(unsigned index) {
  if (index < 16) return menuDescriptionBasicColor(index);
  if (index >= 232) {
    const unsigned v = 8U + (index - 232U) * 10U;
    return rgb565(v, v, v);
  }
  index -= 16;
  const unsigned r = index / 36U, g = (index / 6U) % 6U, b = index % 6U;
  static const uint8_t levels[6] = {0, 95, 135, 175, 215, 255};
  return rgb565(levels[r], levels[g], levels[b]);
}

static void menuDescriptionApplySgr(const unsigned* params, unsigned count,
                                    uint16_t& color, bool& bold) {
  for (unsigned i = 0; i < count; ++i) {
    const unsigned code = params[i];
    if (code == 0) { color = TFT_LIGHTGREY; bold = false; }
    else if (code == 1) bold = true;
    else if (code == 22) bold = false;
    else if (code == 39) color = TFT_LIGHTGREY;
    else if (code >= 30 && code <= 37)
      color = menuDescriptionBasicColor(code - 30U + (bold ? 8U : 0U));
    else if (code >= 90 && code <= 97)
      color = menuDescriptionBasicColor(code - 90U + 8U);
    else if (code == 38 && i + 2 < count && params[i+1] == 5) {
      color = menuDescriptionIndexedColor(params[i+2]); i += 2;
    } else if (code == 38 && i + 4 < count && params[i+1] == 2) {
      color = rgb565(params[i+2], params[i+3], params[i+4]); i += 4;
    }
  }
}

// Render one variable-length description. Character access is flash-safe for
// PROGMEM strings and remains compatible with runtime RAM strings.
static char menuTftDescriptionChar(const char* text, size_t offset, bool inProgmem) {
  if (!text) return '\0';
  return inProgmem ? menuDatabaseReadChar(text, offset) : text[offset];
}

// Measure the next visible word without consuming it. ANSI CSI sequences are
// zero-width and are skipped, so formatting never affects wrap decisions.
static int menuTftNextWordWidth(const char* text, size_t offset, bool inProgmem) {
  int width = 0;
  for (;;) {
    const char ch = menuTftDescriptionChar(text, offset, inProgmem);
    if (!ch || ch == ' ' || ch == '\t' || ch == '\r' || ch == '\n') break;
    if ((uint8_t)ch == 0x1B && menuTftDescriptionChar(text, offset + 1, inProgmem) == '[') {
      offset += 2;
      // Consume a complete CSI sequence through its final byte (normally 'm').
      for (;;) {
        const char c = menuTftDescriptionChar(text, offset++, inProgmem);
        if (!c || (c >= '@' && c <= '~')) break;
      }
      continue;
    }
    if ((uint8_t)ch >= 32 && (uint8_t)ch <= 126) {
      char glyph[2] = { ch, 0 };
      const int advance = font_width(glyph);
      if (advance > 0) width += advance;
    }
    ++offset;
  }
  return width;
}

static bool menuRenderDescription(const DeviceMenuItem& item, int& finalY) {
  const char* text = item.tftDescription;
  if (!text || menuTftDescriptionChar(text, 0, item.tftDescriptionInProgmem) == '\0') {
    finalY = 60;
    return false;
  }

  const uint16_t panelBg = rgb565(17, 24, 39);
  int x = 4;
  int y = 61;
  bool drewVisible = false;
  uint16_t color = TFT_LIGHTGREY;
  bool bold = false;
  size_t offset = 0;
  menuFontBeginTft(panelBg, 4, SCREEN_W - 4);

  for (;;) {
    const char ch = menuTftDescriptionChar(text, offset, item.tftDescriptionInProgmem);
    if (!ch) break;
    if ((uint8_t)ch == 0x1B && menuTftDescriptionChar(text, offset + 1, item.tftDescriptionInProgmem) == '[') {
      offset += 2;
      unsigned params[8] = {}, count = 0, value = 0;
      bool haveValue = false;
      for (;;) {
        const char c = menuTftDescriptionChar(text, offset++, item.tftDescriptionInProgmem);
        if (!c) break;
        if (c >= '0' && c <= '9') {
          value = value * 10U + (unsigned)(c - '0');
          if (value > 255U) value = 255U;
          haveValue = true;
        } else if (c == ';' || c == 'm') {
          if (count < 8) params[count++] = haveValue ? value : 0U;
          value = 0; haveValue = false;
          if (c == 'm') break;
        } else {
          while (c && (c < '@' || c > '~')) {
            // Continue consuming malformed CSI bytes without drawing them.
            const char next = menuTftDescriptionChar(text, offset++, item.tftDescriptionInProgmem);
            if (!next) break;
          }
          break;
        }
      }
      menuDescriptionApplySgr(params, count, color, bold);
      continue;
    }

    ++offset;
    if (ch == '\r') { x = 4; continue; }
    if (ch == '\n') { x = 4; y += 8; if (y >= SCREEN_H - 16) break; continue; }
    if ((uint8_t)ch < 32 || (uint8_t)ch > 126) continue;
    char glyph[2] = { ch, 0 };
    const int advance = font_width(glyph);
    if (advance <= 0) continue;

    // Prefer wrapping at word boundaries. Spaces that trigger a wrap are
    // discarded, avoiding a leading blank on the next line. A single word
    // wider than the whole panel falls back to character-level wrapping.
    if (ch == ' ' || ch == '\t') {
      const int wordWidth = menuTftNextWordWidth(text, offset, item.tftDescriptionInProgmem);
      const int lineWidth = (SCREEN_W - 4) - 4;
      if (x > 4 && wordWidth <= lineWidth && x + advance + wordWidth > SCREEN_W - 4) {
        x = 4;
        y += 8;
        while (menuTftDescriptionChar(text, offset, item.tftDescriptionInProgmem) == ' ' ||
               menuTftDescriptionChar(text, offset, item.tftDescriptionInProgmem) == '\t') ++offset;
        if (y >= SCREEN_H - 16) break;
        continue;
      }
    }
    if (x + advance > SCREEN_W - 4) { x = 4; y += 8; }
    if (y >= SCREEN_H - 16) break;
    menuFontCharTftRaw(ch, x, y, color);
    x += advance;
    drewVisible = true;
  }

  menuFontEndTft();
  finalY = drewVisible ? y + 8 : 60;
  return drewVisible;
}

static void menuRenderConsole(bool drawStatus, bool drawLog,
                              int consoleTop, unsigned visibleRows) {
  char line1[40];
  char line2[40];
  const bool staConnected = ws_ctrl.sta_connected;   // same test as the OLED HUD (V63fr)
  const bool apActive = ws_ctrl.ap_ip_str[0] &&
      strcmp(ws_ctrl.ap_ip_str, "0.0.0.0") != 0;
  const unsigned freeK = (unsigned)(ESP.getFreeHeap() / 1024U);
  const int maxW = SCREEN_W - 8;   // text starts at x=4, clipped at the right edge
  if (tft_status_page == 0) {
    if (staConnected) platformSnprintf(line1, sizeof(line1), "STA READY: %s", ws_ctrl.sta_ip_str);
    else platformSnprintf(line1, sizeof(line1), "STA OFFLINE");
    if (apActive) platformSnprintf(line2, sizeof(line2), "AP READY: %s", ws_ctrl.ap_ip_str);
    else platformSnprintf(line2, sizeof(line2), "AP OFFLINE");
  } else {
    // V63ft: the .local name resolves only while the DNS catch-all runs (AP side) or mDNS runs with STA connected.
    if (tftNameLinkOk()) platformSnprintf(line1, sizeof(line1), "http://%s.local", MINESPCLONE_HOSTNAME);
    else platformSnprintf(line1, sizeof(line1), "DNS inactive");
    platformSnprintf(line2, sizeof(line2), "Client: %u  Heap free: %uKB", (unsigned)ws_ctrl.client_count, freeK);
    if (menuFontWidth(line2) > maxW)   // measured with the real font; shorter wording if it does not fit
      platformSnprintf(line2, sizeof(line2), "Cli: %u  Heap: %uKB", (unsigned)ws_ctrl.client_count, freeK);
  }

  menuFontBeginTft(TFT_BLACK, 4, SCREEN_W - 1);
  if (drawStatus) {
    const int hudTop = SCREEN_H - 16;
    lcd.fillRect(0, hudTop, SCREEN_W, 16, TFT_BLACK);
    const uint16_t c1 = tft_status_page == 0 ? (staConnected ? rgb565(80, 230, 110) : rgb565(255, 90, 90))
                                            : (tftNameLinkOk() ? TFT_YELLOW : rgb565(255, 90, 90));   // V63fs: the URL line is yellow
    menuFontTextTftRaw(line1, 4, hudTop, c1);
    menuFontTextTftRaw(line2, 4, hudTop + 8, rgb565(80, 205, 255));
  }
  if (drawLog) {
    const int hudTop = SCREEN_H - 16;
    const int logBottom = hudTop;
    if (consoleTop < 60) consoleTop = 60;
    if (consoleTop > logBottom) consoleTop = logBottom;
    lcd.fillRect(0, consoleTop, SCREEN_W, logBottom - consoleTop, TFT_BLACK);
    const unsigned maxRows = (unsigned)(logBottom - consoleTop) / 8U;
    if (visibleRows > maxRows) visibleRows = maxRows;
    for (unsigned row = 0; row < visibleRows; ++row) {
      int x = 4;
      const int y = logBottom - (int)visibleRows * 8 + (int)row * 8;
      for (unsigned col = 0; col < MenuConsole::COLS; ++col) {
        const char ch = menu_console.windowChar(row, col, 0, visibleRows);
        const uint16_t color = menu_console.windowColor(row, col, 0, visibleRows);
        const int advance = menuFontCharTftRaw(ch, x, y, color);
        if (advance > 0) x += advance;
        if (x >= SCREEN_W - 4) break;
      }
    }
  }
  menuFontEndTft();
}

static void wifiKeyboardTftClear(void*, uint16_t color) { lcd.fillScreen(color); }
static void wifiKeyboardTftFill(void*, int x, int y, int w, int h, uint16_t color) { lcd.fillRect(x, y, w, h, color); }
static void wifiKeyboardTftRect(void*, int x, int y, int w, int h, uint16_t color) { lcd.drawRect(x, y, w, h, color); }
static void wifiKeyboardTftLine(void*, int x, int y, int w, uint16_t color) { lcd.drawFastHLine(x, y, w, color); }
static void wifiKeyboardTftText(void*, const char* text, int x, int y, uint16_t fg, uint16_t bg, bool title) {
  menuFontDrawTft(text, x, y, fg, bg, 0, SCREEN_W, title ? &font_kouzuNx8 : &font_kouzuNx7);
}
static int wifiKeyboardTftTextWidth(void*, const char* text, bool title) {
  font_load(title ? &font_kouzuNx8 : &font_kouzuNx7, 1);
  return font_width(text ? text : "");
}
static deviceUiKeyboard::Backend wifiKeyboardTftBackend = {
  nullptr, wifiKeyboardTftClear, wifiKeyboardTftFill, wifiKeyboardTftRect,
  wifiKeyboardTftLine, wifiKeyboardTftText, wifiKeyboardTftTextWidth
};

static void renderWifiManagerTft() {
  const uint16_t bg = rgb565(10, 15, 28);
  const uint16_t head = rgb565(20, 35, 60);
  if (wifi_ui_page != 2) {
    lcd.fillScreen(bg);
    lcd.fillRect(0, 0, SCREEN_W, 16, head);
    if (wifi_ui_page == 1) deviceUiDrawTextf(4, 4, TFT_CYAN, head, "SCAN WI-FI");
    else deviceUiDrawTextf(4, 4, TFT_CYAN, head, "WI-FI CONNECT");
  }

  if (wifi_ui_page == 1) {
    if (wifi_scan_state == 1) {
      deviceUiDrawTextf(8, 40, TFT_YELLOW, bg, "Scanning nearby networks...");
      deviceUiDrawTextf(8, 54, TFT_LIGHTGREY, bg, "Please wait");
      deviceUiDrawTextf(8, 116, TFT_CYAN, bg, "SELECT: CANCEL");
    } else {
      if (wifi_scan_state == 3) deviceUiDrawTextf(4, 20, TFT_LIGHTGREY, bg, "Scan failed or timed out");
      else if (!wifi_scan_count) deviceUiDrawTextf(4, 20, TFT_LIGHTGREY, bg, "No networks found");
      else deviceUiDrawTextf(4, 20, TFT_LIGHTGREY, bg, "Found %u networks", (unsigned)wifi_scan_count);
      const int total = (int)wifi_scan_count + 2;
      const int visible = 8;
      int top = wifi_scan_cursor - visible + 1; if (top < 0) top = 0;
      const int maxTop = total > visible ? total - visible : 0; if (top > maxTop) top = maxTop;
      for (int row = 0; row < visible; ++row) {
        const int index = top + row;
        if (index >= total) break;
        const int y = 32 + row * 10;
        const bool selected = index == wifi_scan_cursor;
        const uint16_t rowBg = selected ? rgb565(16, 185, 129) : bg;
        const uint16_t rowFg = selected ? TFT_BLACK : TFT_WHITE;
        lcd.fillRect(0, y, SCREEN_W, 10, rowBg);
        if (index < wifi_scan_count) {
          char ssidLabel[15]; platformSnprintf(ssidLabel, sizeof(ssidLabel), "%.14s", wifi_scan_ssids[index]);
          deviceUiDrawText(ssidLabel, 3, y + 1, rowFg, rowBg, 3, 88);
          deviceUiDrawTextf(91, y + 1, rowFg, rowBg, "%d", (int)wifi_scan_rssi[index]);
          deviceUiDrawText(wifi_scan_locked[index] ? "*" : "-", 118, y + 1, rowFg, rowBg, 118, SCREEN_W);
        } else if (index == wifi_scan_count) deviceUiDrawTextf(3, y + 1, rowFg, rowBg, "Scan Again");
        else deviceUiDrawTextf(3, y + 1, rowFg, rowBg, "Back");
      }
    }
    if (wifi_scan_state != 1) deviceUiDrawTextf(4, 116, TFT_CYAN, bg, "UP/DN  SELECT");
  } else if (wifi_ui_page == 2) {
    deviceUiKeyboard::State keyboardState = {
      wifi_keyboard_upper != 0,
      wifi_keyboard_numbers != 0,
      wifi_keyboard_symbols != 0,
      wifi_password_visible != 0,
      wifi_keyboard_key,
      wifi_candidate_ssid,
      wifi_password_input,
      wifi_keyboard_lock,
      wifi_password_cursor,
      wifiCaretOn(millis()),
      wifi_clear_armed
    };
    wifi_caret_shown = (int8_t)keyboardState.caretOn;
    deviceUiKeyboard::render(wifiKeyboardTftBackend, keyboardState);
  } else if (wifi_ui_page == 3) {
    const uint16_t statusFg = wifi_manager_connect_state == 1 ? TFT_YELLOW : wifi_manager_connect_state == 2 ? TFT_GREEN : TFT_RED;
    if (wifi_manager_connect_state == 1) deviceUiDrawTextf(8, 38, statusFg, bg, "Connecting...");
    else if (wifi_manager_connect_state == 2) deviceUiDrawTextf(8, 38, statusFg, bg, "Connected!");
    else deviceUiDrawTextf(8, 38, statusFg, bg, "Connection failed");
    deviceUiDrawTextf(8, 54, TFT_WHITE, bg, "%.20s", wifi_candidate_ssid);
    if (wifi_manager_connect_state == 1) deviceUiDrawTextf(8, 78, TFT_LIGHTGREY, bg, "Waiting for DHCP...");
    else if (wifi_manager_connect_state == 2) deviceUiDrawTextf(8, 78, TFT_LIGHTGREY, bg, "Credentials saved");
    else deviceUiDrawTextf(8, 78, TFT_LIGHTGREY, bg, "Saved settings unchanged");
    deviceUiDrawTextf(8, 112, TFT_LIGHTGREY, bg, "SELECT: RETURN");
  }
  if (wifi_ui_page != 2) lcd.drawFastHLine(0, 126, SCREEN_W, TFT_DARKGREY);
}

// V63dw: title bar of every TFT menu screen (title left, page text right).
static __attribute__((noinline)) void menuTftHeader(const char* title, const char* pageText) {
  MinespcloneDiag::setStageQuiet(MinespcloneDiag::STAGE_MENU_RENDER_CLEAR);
  lcd.fillScreen(rgb565(10, 15, 28));
  MinespcloneDiag::setStageQuiet(MinespcloneDiag::STAGE_MENU_RENDER_HEADER);
  lcd.fillRect(0, 0, SCREEN_W, 16, rgb565(20, 35, 60));
  lcd.drawFastHLine(0, 16, SCREEN_W, TFT_CYAN);
  const uint16_t headerBg = rgb565(20, 35, 60);
  // Use the larger Nx8 font for the title; page text and all other TFT
  // menu elements retain the default Nx7 font. Nx8 title widths fit the
  // 94-pixel title lane beside the page indicator.
  MinespcloneDiag::setStageQuiet(MinespcloneDiag::STAGE_MENU_RENDER_TITLE);
  menuFontDrawTft(title, 4, 4, TFT_CYAN, headerBg, 4, SCREEN_W - 30,
                  &font_kouzuNx8);
  MinespcloneDiag::setStageQuiet(MinespcloneDiag::STAGE_MENU_RENDER_PAGE);
  const int pageWidth = menuFontWidth(pageText);
  menuFontDrawTft(pageText, SCREEN_W - pageWidth - 4, 4, TFT_LIGHTGREY,
                  headerBg, SCREEN_W - pageWidth - 4, SCREEN_W - 2);
}

// V63dw: the plain TFT menu page is its own non-inlined function (8 items + values ~300 B), so the log viewers
// below no longer read files on top of that unused frame.
static __attribute__((noinline)) void renderMenuPageTft(uint32_t renderStartedUs) {
  DeviceMenuItem items[8] = {};
  char values[8][20] = {};
  int count = 0;
  menuBuildItems(items, values, count);
  menuAssignTftDescriptions(items, count);
  if (count <= 0) {
    menuRenderDiagFinish(renderStartedUs, platformFlashP("empty"));
    return;
  }
  if (menu_cursor < 0) menu_cursor = 0;
  if (menu_cursor >= count) menu_cursor = (int8_t)(count - 1);

  char pageText[12];
  platformSnprintf(pageText, sizeof(pageText), "%d/%d", (int)menu_cursor + 1, count);
  menuTftHeader(menuTitleForState(), pageText);

  const int visible = 4;
  const int focusRow = menu_scroll_direction > 0 ? 2 : 1;
  int top = menu_cursor - focusRow;
  if (top < 0) top = 0;
  const int maxTop = count > visible ? count - visible : 0;
  if (top > maxTop) top = maxTop;
  MinespcloneDiag::setStageQuiet(MinespcloneDiag::STAGE_MENU_RENDER_ITEMS);
  for (int row = 0; row < visible; ++row) {
    const int index = top + row;
    const int y = 18 + row * 10;
    const bool selected = index == menu_cursor;
    const uint16_t bg = selected ? rgb565(16, 185, 129) : rgb565(10, 15, 28);
    const uint16_t fg = selected ? TFT_BLACK : TFT_WHITE;
    lcd.fillRect(0, y, SCREEN_W, 10, bg);
    if (index >= count) continue;
    menuFontDrawTft(selected ? ">" : " ", 3, y + 1, fg, bg, 3, 9);
    const char* label = items[index].label ? items[index].label : "";
    if (items[index].value && items[index].value[0]) {
      const int valueWidth = menuFontWidth(items[index].value);
      const int valueX = SCREEN_W - valueWidth - 4;
      menuFontDrawTft(label, 10, y + 1, fg, bg, 10, valueX - 3);
      menuFontDrawTft(items[index].value, valueX, y + 1, fg, bg, valueX, SCREEN_W - 2);
    } else {
      menuFontDrawTft(label, 10, y + 1, fg, bg, 10, SCREEN_W - 4);
    }
  }
  if (count > visible) {
    const int trackY = 18, trackH = 40;
    const int thumbH = (trackH * visible / count) < 7 ? 7 : trackH * visible / count;
    const int thumbY = trackY + (maxTop ? (trackH - thumbH) * top / maxTop : 0);
    lcd.fillRect(SCREEN_W - 2, trackY, 2, trackH, TFT_DARKGREY);
    lcd.fillRect(SCREEN_W - 2, thumbY, 2, thumbH, TFT_CYAN);
  }

  // Paint a temporary description canvas, then use the renderer's final
  // cursor position as the panel boundary. Empty descriptions create no panel.
  const uint16_t panelBg = rgb565(17, 24, 39);
  // Clear the whole lower viewport first so a previous description cannot
  // leave stale pixels when the newly selected item has no description.
  lcd.fillRect(0, 59, SCREEN_W, SCREEN_H - 75, TFT_BLACK);
  int descriptionBottom = 60;
  const char* selectedDescription = items[(int)menu_cursor].tftDescription;
  const bool descriptionPresent = selectedDescription &&
      menuTftDescriptionChar(selectedDescription, 0, items[(int)menu_cursor].tftDescriptionInProgmem) != '\0';
  if (descriptionPresent) {
    lcd.fillRect(0, 60, SCREEN_W, SCREEN_H - 76, panelBg);
    lcd.drawFastHLine(0, 59, SCREEN_W, TFT_DARKGREY);
  }
  MinespcloneDiag::setStageQuiet(MinespcloneDiag::STAGE_MENU_RENDER_DESCRIPTION);
  const bool hasDescription = menuRenderDescription(items[(int)menu_cursor], descriptionBottom);
  if (hasDescription) {
    if (descriptionBottom > SCREEN_H - 16) descriptionBottom = SCREEN_H - 16;
    lcd.fillRect(0, 60, 2, descriptionBottom - 60, TFT_CYAN);
    lcd.drawFastHLine(0, descriptionBottom, SCREEN_W, TFT_DARKGREY);
    menu_live_console_top = descriptionBottom + 1;
  } else {
    // nullptr and empty strings suppress the panel entirely, including rules.
    menu_live_console_top = 60;
  }

  // The rolling console consumes all remaining space above the fixed bottom HUD.
  const int hudTop = SCREEN_H - 16;
  if (menu_live_console_top < 60) menu_live_console_top = 60;
  if (menu_live_console_top > hudTop) menu_live_console_top = hudTop;
  menu_live_console_rows = (unsigned)(hudTop - menu_live_console_top) / 8U;
  lcd.fillRect(0, menu_live_console_top, SCREEN_W,
               hudTop - menu_live_console_top, TFT_BLACK);
  MinespcloneDiag::setStageQuiet(MinespcloneDiag::STAGE_MENU_RENDER_CONSOLE);
  menuRenderConsole(true, true, menu_live_console_top, menu_live_console_rows);
  menu_status_dirty = false;
  menu_console_dirty = false;
  menuRenderDiagFinish(renderStartedUs, platformFlashP("full"));
}

// V63ga: Memory diag on the TFT. Full paint on menu_dirty; every 250 ms only the values and bars (mem_diag_dirty), each
// drawn over its own background, so nothing flickers.
static void memDiagDrawTftValues() {
  const MemDiag d = memDiagSample();
  const uint16_t bg = rgb565(10, 15, 28), track = rgb565(40, 48, 64);
  char names[3][16];                                    // V63gb: RAM copies (the font code reads RAM, not flash)
  platformFlashCopy(names[0], sizeof names[0], platformFlashP("Free heap"));
  platformFlashCopy(names[1], sizeof names[1], platformFlashP("Largest block"));
  platformFlashCopy(names[2], sizeof names[2], platformFlashP("Lowest free"));
  const uint32_t vals[3] = {d.free, d.block, d.low};
  const uint16_t cols[3] = {rgb565(80, 230, 110), rgb565(80, 205, 255), rgb565(255, 170, 60)};
  char t[32];
  for (int r = 0; r < 3; ++r) {
    const int y = 21 + r * 24;
    const unsigned pct = memDiagPct(vals[r], d.peak);
    lcd.fillRect(0, y, SCREEN_W, 9, bg);
    menuFontBeginTft(bg, 4, SCREEN_W - 4);
    menuFontTextTftRaw(names[r], 4, y, TFT_WHITE);
    platformSnprintf(t, sizeof(t), "%u%%", pct);
    menuFontTextTftRaw(t, SCREEN_W - 4 - menuFontWidth(t), y, cols[r]);
    menuFontEndTft();
    lcd.fillRect(0, y + 9, SCREEN_W, 9, bg);
    menuFontBeginTft(bg, 4, SCREEN_W - 4);
    platformSnprintf(t, sizeof(t), "%u B", (unsigned)vals[r]);
    menuFontTextTftRaw(t, 4, y + 9, cols[r]);
    menuFontEndTft();
    const int bx = 4, bw = SCREEN_W - 8, fw = (int)((uint32_t)bw * (pct > 100U ? 100U : pct) / 100U);
    if (fw > 0) lcd.fillRect(bx, y + 18, fw, 4, cols[r]);
    if (fw < bw) lcd.fillRect(bx + fw, y + 18, bw - fw, 4, track);
  }
  lcd.fillRect(0, 93, SCREEN_W, 18, bg);
  menuFontBeginTft(bg, 4, SCREEN_W - 4);
  platformSnprintf(t, sizeof(t), "Peak free: %u B", (unsigned)d.peak);
  menuFontTextTftRaw(t, 4, 93, TFT_WHITE);
  platformSnprintf(t, sizeof(t), "Stack %u B  Frag %u%%", (unsigned)d.stack, (unsigned)d.frag);
  menuFontTextTftRaw(t, 4, 102, rgb565(170, 170, 190));
  menuFontEndTft();
}
static void renderMemDiagTft() {
  if (menu_dirty) {
    menu_dirty = false;
    char title[12], live[6], hint[24];                  // V63gb: RAM copies
    platformFlashCopy(title, sizeof title, platformFlashP("MEMORY"));
    platformFlashCopy(live, sizeof live, platformFlashP("LIVE"));
    platformFlashCopy(hint, sizeof hint, platformFlashP("</>: reset  SEL: back"));
    menuTftHeader(title, live);
    menuFontBeginTft(rgb565(10, 15, 28), 4, SCREEN_W - 4);
    menuFontTextTftRaw(hint, 4, 117, rgb565(110, 120, 140));
    menuFontEndTft();
    memDiagDrawTftValues();
  } else if (mem_diag_dirty) memDiagDrawTftValues();
  mem_diag_dirty = false; menu_status_dirty = false; menu_console_dirty = false;
}

static void renderMenuScreenTft() {
  if (menu_show_mem_diag) { renderMemDiagTft(); return; }   // V63ga
  if (app_state == STATE_MENU_WIFI && wifi_ui_page != 0) {
    // V63ce: these pages show neither the console nor the status footer, so only a page change (menu_dirty: scan
    // finished, connect state, key press) redraws them. Before, every log line repainted the whole screen (flicker,
    // and with Debug Trace a loop: each render logged a trace line that caused the next render).
    menu_status_dirty = false; menu_console_dirty = false;
    if (!menu_dirty) return;
    menu_dirty = false;
    renderWifiManagerTft();
    return;
  }
  const uint32_t renderStartedUs = micros();
  // V63de: the log viewers have no STA/AP footer, so only new log text (live view) redraws them; a status change
  // alone (IP, client count, free heap) is dropped instead of painting the footer over the last rows.
  if (menu_show_log || menu_show_file_log) {
    if (!menu_dirty && menu_show_log && menu_console_dirty) menu_dirty = true;
    if (!menu_dirty) { menu_status_dirty = false; menu_console_dirty = false; return; }
  }
  if (!menu_dirty) {
    if (menu_status_dirty || menu_console_dirty) {
      MinespcloneDiag::setStageQuiet(MinespcloneDiag::STAGE_MENU_RENDER_CONSOLE);
      menuRenderConsole(menu_status_dirty, menu_console_dirty,
                        menu_live_console_top, menu_live_console_rows);
      menu_status_dirty = false;
      menu_console_dirty = false;
      menuRenderDiagFinish(renderStartedUs, platformFlashP("console-only"));
    }
    return;
  }
  menu_dirty = false;
  MinespcloneDiag::setStageQuiet(MinespcloneDiag::STAGE_MENU_RENDER_PREPARE);
  if (menu_show_log || menu_show_file_log) {
    char pageText[12];
    if (menu_show_log) platformSnprintf(pageText, sizeof(pageText), "LIVE-%u", menu_history_scroll);
    else if (menuViewingAbout()) {   // V63ct: position from the top, like a page counter
      const unsigned rows = menuLogViewRows(), total = menu_saved_log_total_rows;
      const unsigned maxOff = total > rows ? total - rows : 0U;
      platformSnprintf(pageText, sizeof(pageText), "%u/%u", maxOff - (menu_saved_log_scroll < maxOff ? menu_saved_log_scroll : maxOff) + 1U, maxOff + 1U);
    }
    else platformSnprintf(pageText, sizeof(pageText), "OLD-%u", menu_saved_log_scroll);
    menuTftHeader(menuTitleForState(), pageText);
    if (menu_show_log) {
      MinespcloneDiag::setStageQuiet(MinespcloneDiag::STAGE_MENU_RENDER_LOG);
      // V63de: the log viewport runs from the title to the bottom edge; the STA/AP footer is hidden here.
      const unsigned visibleLogRows = menuLogViewRows();
      const unsigned maxOffset = menu_console.maxHistoryOffsetFor(visibleLogRows);
      if (menu_history_scroll > maxOffset) menu_history_scroll = maxOffset;
      lcd.fillRect(0, 17, SCREEN_W, SCREEN_H - 17, TFT_BLACK);
      menuFontBeginTft(TFT_BLACK, 4, SCREEN_W - 4);
      for (unsigned row = 0; row < visibleLogRows; ++row) {
        int x = 4;
        const int y = 21 + (int)row * 8; // 3px lower for improved Show Log text alignment.
        for (unsigned col = 0; col < MenuConsole::COLS; ++col) {
          const char ch = menu_console.windowChar(row, col, menu_history_scroll, visibleLogRows);
          const uint16_t color = menu_console.windowColor(row, col, menu_history_scroll, visibleLogRows);
          const int advance = menuFontCharTftRaw(ch, x, y, color);
          if (advance > 0) x += advance;
          if (x >= SCREEN_W - 4) break;
        }
      }
      menuFontEndTft();
      menu_status_dirty = false;
      menu_console_dirty = false;
      menuRenderDiagFinish(renderStartedUs, platformFlashP("log"));
      return;
    }
    if (menu_show_file_log) {
      MinespcloneDiag::setStageQuiet(MinespcloneDiag::STAGE_MENU_RENDER_LOG);
      menuLogRenderSavedFile(menuLogViewRows());   // V63de: no STA/AP footer
      menu_status_dirty = false;
      menu_console_dirty = false;
      menuRenderDiagFinish(renderStartedUs, platformFlashP("saved-log"));
      return;
    }
  }
  renderMenuPageTft(renderStartedUs);
}


static void renderServerStatsDisplay(float fps) {
  static uint32_t last_lcd_ms = 0;
  uint32_t now = millis();
  if (now - last_lcd_ms < 250) return;
  last_lcd_ms = now;

  int used_slots = active_pool_slots - poolFreeCount();
  uint32_t free_kb = ESP.getFreeHeap() / 1024;
  int wx = (int)floorf(player.x) + stream_offset_x;
  int wy = (int)floorf(player.y);
  int wz = (int)floorf(player.z) + stream_offset_z;
  const uint16_t bg = rgb565(8, 12, 21);
  lcd.fillScreen(bg);
  lcd.fillRect(0, 0, SCREEN_W, 15, rgb565(20, 45, 70));
  deviceUiDrawTextf(6, 4, TFT_CYAN, rgb565(20, 45, 70), "SRV MODE  %.1fFPS", fps);
  deviceUiDrawTextf(6, 22, TFT_GREENYELLOW, bg, "Free RAM: %u KB", free_kb);
  deviceUiDrawTextf(6, 34, TFT_WHITE, bg, "Pool: %2d/%2d slabs", used_slots, active_pool_slots);
  deviceUiDrawTextf(6, 46, TFT_WHITE, bg, "Pos: X%d Y%d Z%d", wx, wy, wz);
  deviceUiDrawTextf(6, 70, TFT_YELLOW, bg, "Slot:%u W:%dx%dx%d", cfg.world_slot + 1, active_world_w, active_world_h, active_world_d);
  deviceUiDrawTextf(6, 84, TFT_CYAN, bg, "WS Clients: %u", ws_ctrl.client_count);
  deviceUiDrawTextf(6, 96, TFT_ORANGE, bg, "AP : %s", ws_ctrl.ap_ip_str);
  deviceUiDrawTextf(6, 108, TFT_GREENYELLOW, bg, "STA: %s", ws_ctrl.sta_ip_str);
}

static void renderLcdWorld(float fps) {
  engineRenderViewport();
  int used_slots = active_pool_slots - poolFreeCount();
  lcd.fillRect(0, VIEW_H, SCREEN_W, HUD_H, TFT_BLACK);
  lcd.drawFastHLine(0, VIEW_H, SCREEN_W, TFT_DARKGREY);
  deviceUiDrawTextf(2, VIEW_H + 1, TFT_GREENYELLOW, TFT_BLACK,
                    "%.1fFPS %2d/%dSL %2dKB", fps, used_slots, active_pool_slots, ESP.getFreeHeap() / 1024);
  if (saveFlashFull()) {
    deviceUiDrawTextf(2, VIEW_H + 9, TFT_RED, TFT_BLACK, "FLASH FULL - quit to save");
  } else if (ws_ctrl.client_count > 0) {
    deviceUiDrawTextf(2, VIEW_H + 9, TFT_CYAN, TFT_BLACK, "WS:%u X%d Y%d Z%d",
                      ws_ctrl.client_count, (int)floorf(player.x) + stream_offset_x,
                      (int)floorf(player.y), (int)floorf(player.z) + stream_offset_z);
  } else {
    deviceUiDrawTextf(2, VIEW_H + 9, TFT_ORANGE, TFT_BLACK, "AP %s", ws_ctrl.ap_ip_str);
  }
}

