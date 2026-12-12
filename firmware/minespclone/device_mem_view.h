#pragma once
// V63gd: Others > Memory view. Six pages (Left/Right): Heap, World pool, Log, Display, Render, Firmware. Up/Down
// scroll a page that does not fit; Select opens the page's small menu (its own options, Close, Cancel).
// Every page is a list of rows: a bar row (bytes + % of a reference) or a text row (label + value).
// Included after device_ui_oled.h (it reads the grey-mode buffers); the state lives in device_ui.h.
// All labels are flash strings copied into RAM rows here: the drawing code reads RAM only (V63gb).

struct MemRow {
  char label[20];
  char value[24];
  int8_t pct;        // 0..100: bar row; -1: text row
  uint8_t color;     // MEM_C_*
};
enum : uint8_t { MEM_C_WHITE = 0, MEM_C_GREEN, MEM_C_CYAN, MEM_C_ORANGE, MEM_C_GREY };
static const uint8_t MEM_ROWS_MAX = 14;

struct MemRowList {
  MemRow r[MEM_ROWS_MAX];
  int n = 0;
  MemRow* next(const char* labelP) {
    if (n >= MEM_ROWS_MAX) return nullptr;
    MemRow& m = r[n++];
    platformFlashCopy(m.label, sizeof m.label, labelP);
    m.value[0] = '\0'; m.pct = -1; m.color = MEM_C_WHITE;
    return &m;
  }
  // bytes as a bar against ref (the heap total, the peak free heap, ...)
  void bar(const char* labelP, uint32_t bytes, uint32_t ref, uint8_t color) {
    MemRow* m = next(labelP); if (!m) return;
    platformSnprintf(m->value, sizeof m->value, "%lu B", (unsigned long)bytes);
    const uint32_t p = ref ? (uint32_t)((uint64_t)bytes * 100U / ref) : 0U;
    m->pct = (int8_t)(p > 100U ? 100U : p); m->color = color;
  }
  MemRow* text(const char* labelP, uint8_t color = MEM_C_GREY) {
    MemRow* m = next(labelP); if (m) m->color = color;
    return m;
  }
  void bytes(const char* labelP, uint32_t b, uint8_t color = MEM_C_GREY) {
    MemRow* m = text(labelP, color); if (m) platformSnprintf(m->value, sizeof m->value, "%lu B", (unsigned long)b);
  }
};

// The rows live on the heap only while Memory view is open (about 650 B; no static DRAM).
static MemRowList* mem_view_rows = nullptr;
static MemRowList* memViewRows() {
  if (!mem_view_rows) mem_view_rows = (MemRowList*)malloc(sizeof(MemRowList));
  return mem_view_rows;
}
static void memViewFreeRows() { free(mem_view_rows); mem_view_rows = nullptr; }

static const uint8_t MEM_VIEW_PAGES = 6;
static const char* memViewPageNameP(uint8_t p) {
  if (p == 0) return platformFlashP("Heap");
  if (p == 1) return platformFlashP("World pool");
  if (p == 2) return platformFlashP("Log");
  if (p == 3) return platformFlashP("Display");
  if (p == 4) return platformFlashP("Render");
  return platformFlashP("Firmware");
}

static void memViewBuild(uint8_t page, MemRowList& L) {
  const uint32_t heapTotal = platformHeapTotal();
  L.n = 0;
  if (page == 0) {                                     // Heap: bars against the most free heap seen
    const MemDiag d = memDiagSample();
    L.bar(platformFlashP("Free heap"), d.free, d.peak, MEM_C_GREEN);
    L.bar(platformFlashP("Largest block"), d.block, d.peak, MEM_C_CYAN);
    L.bar(platformFlashP("Lowest free"), d.low, d.peak, MEM_C_ORANGE);
    L.bytes(platformFlashP("Peak free:"), d.peak, MEM_C_WHITE);
    L.bytes(platformFlashP("Stack"), d.stack);
    MemRow* m = L.text(platformFlashP("Frag")); if (m) platformSnprintf(m->value, sizeof m->value, "%u%%", (unsigned)d.frag);
    L.bytes(platformFlashP("Heap total"), heapTotal);
  } else if (page == 1) {                              // World pool: bars against the heap total
    const uint32_t poolBytes = (uint32_t)allocated_pool_capacity * (uint32_t)sizeof(SubChunk);
    if (!subchunk_pool) { MemRow* m = L.text(platformFlashP("No world loaded"), MEM_C_WHITE); (void)m; }
    L.bar(platformFlashP("Chunk pool"), poolBytes, heapTotal, MEM_C_GREEN);
    MemRow* m = L.text(platformFlashP("Slots used"));
    if (m) platformSnprintf(m->value, sizeof m->value, "%d / %d", subchunk_pool ? active_pool_slots - poolFreeCount() : 0, active_pool_slots);
    L.bytes(platformFlashP("Slot size"), (uint32_t)sizeof(SubChunk));
    L.bar(platformFlashP("Region cache"), (uint32_t)regionstore::cacheBytes(), heapTotal, MEM_C_CYAN);
    L.bar(platformFlashP("Grey reserve"), pool_display_reserve, heapTotal, MEM_C_ORANGE);
  } else if (page == 2) {                              // Log
    const uint32_t writer = log_px1 ? logPx1WriterBytesOf(*log_px1) : 0U;
    MemRow* m = L.text(platformFlashP("Format"), MEM_C_WHITE);
    if (m) platformFlashCopy(m->value, sizeof m->value, log_px1 ? platformFlashP("PX1") : platformFlashP("Text"));
    m = L.text(platformFlashP("PX1 window"));
    if (m) {
      const uint8_t ws = logPx1WindowSetting();
      if (ws == LOG_PX1_WINDOW_OFF) platformFlashCopy(m->value, sizeof m->value, platformFlashP("Off"));
      else if (ws == LOG_PX1_WINDOW_AUTO) platformFlashCopy(m->value, sizeof m->value, platformFlashP("Auto"));
      else platformSnprintf(m->value, sizeof m->value, "%u B", (unsigned)LOG_PX1_WINDOWS[ws]);
    }
    L.bar(platformFlashP("PX1 writer"), writer, heapTotal, MEM_C_GREEN);
    L.bar(platformFlashP("Console history"), (uint32_t)menu_console.heapBytes(), heapTotal, MEM_C_CYAN);
    m = L.text(platformFlashP("Logs on flash"));
    if (m) platformSnprintf(m->value, sizeof m->value, "%lu B", (unsigned long)menu_log_usage_bytes);
    if (flashguard::state.known) L.bytes(platformFlashP("Flash free"), flashguard::freeBytes());
  } else if (page == 3) {                              // Display
    const uint32_t planes = oled2::heapPlaneBytes(), stream = oled2::heapStreamBytes(), dma = oled2::heapDmaBytes();
    MemRow* m = L.text(platformFlashP("Grey session"), MEM_C_WHITE);
    if (m) {
      if (oled2::sessionRunning())
        platformSnprintf(m->value, sizeof m->value, "%u-bit %s", (unsigned)oled2::sessionBits(), oled2::transportName(oled2::sessionTransport()));
      else platformFlashCopy(m->value, sizeof m->value, platformFlashP("off"));
    }
    L.bar(platformFlashP("Grey planes"), planes, heapTotal, MEM_C_GREEN);
    L.bar(platformFlashP("SPI stream"), stream, heapTotal, MEM_C_CYAN);
    if (dma) L.bar(platformFlashP("SPI DMA"), dma, heapTotal, MEM_C_CYAN);
    L.bar(platformFlashP("Grey total"), planes + stream + dma, heapTotal, MEM_C_ORANGE);
    L.bar(platformFlashP("Menu preview fb"), oled_menu_framebuffer ? (uint32_t)OLED_MENU_FB_SIZE : 0U, heapTotal, MEM_C_GREY);
  } else if (page == 4) {                              // Render: heap scratch, then the fixed (static) buffers
    const uint32_t edges = (edge_key ? 128U * sizeof(uint32_t) : 0U) + (edge_dist ? 128U * sizeof(uint16_t) : 0U);
    const uint32_t fs = fs_err ? 260U * (uint32_t)sizeof(int16_t) : 0U;
    L.bar(platformFlashP("Edge buffers"), edges, heapTotal, MEM_C_GREEN);
    L.bar(platformFlashP("Dither errors"), fs, heapTotal, MEM_C_CYAN);
    L.bytes(platformFlashP("Strip (static)"), (uint32_t)sizeof(strip_buf));
    L.bytes(platformFlashP("Palette (static)"), (uint32_t)sizeof(palette_lut));
    L.bytes(platformFlashP("Sweep (static)"), (uint32_t)(sizeof(sweep_slope) + sizeof(sweep_inv_slope)));
    L.bytes(platformFlashP("Columns (static)"), (uint32_t)sizeof(world_cols));
  } else {                                             // Firmware
    MemRow* m = L.text(platformFlashP("Version"), MEM_C_WHITE);
    if (m) platformFlashCopy(m->value, sizeof m->value, platformFlashP(MINESPCLONE_VERSION));
    m = L.text(platformFlashP("Built"));
    if (m) platformFlashCopy(m->value, sizeof m->value, platformFlashP(__DATE__ " " __TIME__));
    const uint32_t sketch = ESP.getSketchSize(), space = ESP.getFreeSketchSpace();
    L.bar(platformFlashP("Sketch"), sketch, sketch + space, MEM_C_GREEN);
    L.bytes(platformFlashP("Flash chip"), ESP.getFlashChipRealSize());
    if (flashguard::state.known) L.bar(platformFlashP("LittleFS used"), flashguard::state.used, flashguard::state.total, MEM_C_CYAN);
    const uint32_t iram = platformIramUsed(), dram = platformDramStatic();
    if (iram) {
      L.bar(platformFlashP("IRAM used"), iram, platformIramTotal(), MEM_C_ORANGE);
      L.bytes(platformFlashP("IRAM free"), platformIramTotal() > iram ? platformIramTotal() - iram : 0U);
    }
    if (dram) L.bar(platformFlashP("DRAM static"), dram, platformDramTotal(), MEM_C_ORANGE);
    L.bytes(platformFlashP("Heap total"), heapTotal);
    m = L.text(platformFlashP("CPU"));
    if (m) platformSnprintf(m->value, sizeof m->value, "%lu MHz", (unsigned long)ESP.getCpuFreqMHz());
  }
}

// ---- layout: bar rows are taller (label line + value line + bar on the TFT; one line + bar on the OLED).
static int memRowHeight(const MemRow& r, bool oled) { return r.pct >= 0 ? (oled ? 12 : 24) : (oled ? 9 : 10); }
static int memViewFitFrom(const MemRowList& L, int top, int avail, bool oled) {
  int h = 0, n = 0;
  for (int i = top; i < L.n; ++i) { h += memRowHeight(L.r[i], oled); if (h > avail) break; ++n; }
  return n;
}
static int memViewMaxTop(const MemRowList& L, int avail, bool oled) {
  int h = 0, i = L.n;
  while (i > 0) { const int rh = memRowHeight(L.r[i - 1], oled); if (h + rh > avail) break; h += rh; --i; }
  return i;
}
static const int MEM_TFT_BODY_Y = 30, MEM_TFT_BODY_H = 84;   // caption row at 20, hint at 117
static const int MEM_OLED_BODY_Y = 26, MEM_OLED_BODY_H = 38; // caption row at 17

// ---- the per-page menu (Select)
static const uint8_t MEM_ACT_RESET = 1, MEM_ACT_CLOSE = 2, MEM_ACT_CANCEL = 3;
static int memViewMenuItems(uint8_t page, uint8_t* acts) {
  int n = 0;
  if (page == 0) acts[n++] = MEM_ACT_RESET;
  acts[n++] = MEM_ACT_CLOSE; acts[n++] = MEM_ACT_CANCEL;
  return n;
}
static const char* memViewActNameP(uint8_t a) {
  if (a == MEM_ACT_RESET) return platformFlashP("Reset peak/lowest");
  if (a == MEM_ACT_CLOSE) return platformFlashP("Close Memory view");
  return platformFlashP("Cancel");
}

static uint16_t memTftColor(uint8_t c) {
  return c == MEM_C_GREEN ? rgb565(80, 230, 110) : c == MEM_C_CYAN ? rgb565(80, 205, 255) :
         c == MEM_C_ORANGE ? rgb565(255, 170, 60) : c == MEM_C_WHITE ? TFT_WHITE : rgb565(170, 170, 190);
}

// ---- TFT
static void memViewDrawBodyTft() {
  MemRowList* LP = memViewRows(); if (!LP) return;
  MemRowList& L = *LP;
  memViewBuild(mem_view_page, L);
  const uint16_t bg = rgb565(10, 15, 28), track = rgb565(40, 48, 64);
  const int maxTop = memViewMaxTop(L, MEM_TFT_BODY_H, false);
  if (mem_view_top > maxTop) mem_view_top = (uint8_t)maxTop;
  const int vis = memViewFitFrom(L, mem_view_top, MEM_TFT_BODY_H, false);
  const bool scroll = maxTop > 0;
  const int right = SCREEN_W - (scroll ? 8 : 4);
  int y = MEM_TFT_BODY_Y;
  char t[8];
  for (int i = mem_view_top; i < mem_view_top + vis; ++i) {
    const MemRow& r = L.r[i];
    const int h = memRowHeight(r, false);
    lcd.fillRect(0, y, scroll ? SCREEN_W - 5 : SCREEN_W, h, bg);
    menuFontBeginTft(bg, 4, right);
    if (r.pct >= 0) {
      menuFontTextTftRaw(r.label, 4, y, TFT_WHITE);
      platformSnprintf(t, sizeof t, "%d%%", (int)r.pct);
      menuFontTextTftRaw(t, right - menuFontWidth(t), y, memTftColor(r.color));
      menuFontTextTftRaw(r.value, 4, y + 9, memTftColor(r.color));
      menuFontEndTft();
      const int bw = right - 4, fw = bw * r.pct / 100;
      if (fw > 0) lcd.fillRect(4, y + 18, fw, 4, memTftColor(r.color));
      if (fw < bw) lcd.fillRect(4 + fw, y + 18, bw - fw, 4, track);
    } else {
      menuFontTextTftRaw(r.label, 4, y, r.color == MEM_C_WHITE ? TFT_WHITE : memTftColor(MEM_C_GREY));
      menuFontTextTftRaw(r.value, right - menuFontWidth(r.value), y, memTftColor(r.color));
      menuFontEndTft();
    }
    y += h;
  }
  if (y < MEM_TFT_BODY_Y + MEM_TFT_BODY_H) lcd.fillRect(0, y, scroll ? SCREEN_W - 5 : SCREEN_W, MEM_TFT_BODY_Y + MEM_TFT_BODY_H - y, bg);
  if (scroll) {                                         // scrollbar: track + thumb
    const int th = MEM_TFT_BODY_H * vis / L.n < 6 ? 6 : MEM_TFT_BODY_H * vis / L.n;
    const int ty = MEM_TFT_BODY_Y + (MEM_TFT_BODY_H - th) * mem_view_top / maxTop;
    lcd.fillRect(SCREEN_W - 4, MEM_TFT_BODY_Y, 2, MEM_TFT_BODY_H, track);
    lcd.fillRect(SCREEN_W - 4, ty, 2, th, TFT_CYAN);
  }
}
static void memViewDrawMenuTft() {
  uint8_t acts[4]; const int n = memViewMenuItems(mem_view_page, acts);
  const int bx = 10, bw = SCREEN_W - 20, bh = 8 + n * 12, by = 40;
  const uint16_t box = rgb565(20, 35, 60);
  lcd.fillRect(bx, by, bw, bh, box);
  lcd.drawRect(bx, by, bw, bh, TFT_CYAN);
  char name[24];
  for (int i = 0; i < n; ++i) {
    const int y = by + 4 + i * 12;
    const bool sel = i == mem_view_menu_cursor;
    if (sel) lcd.fillRect(bx + 2, y - 1, bw - 4, 11, rgb565(40, 90, 140));
    platformFlashCopy(name, sizeof name, memViewActNameP(acts[i]));
    menuFontBeginTft(sel ? rgb565(40, 90, 140) : box, bx + 2, bx + bw - 2);
    menuFontTextTftRaw(name, bx + 6, y, sel ? TFT_WHITE : rgb565(170, 170, 190));
    menuFontEndTft();
  }
}
static void memViewDrawCaptionTft() {
  const uint16_t bg = rgb565(10, 15, 28);
  char name[24], cap[32];
  platformFlashCopy(name, sizeof name, memViewPageNameP(mem_view_page));
  platformSnprintf(cap, sizeof cap, "< %s >", name);
  lcd.fillRect(0, 19, SCREEN_W, 10, bg);
  menuFontBeginTft(bg, 4, SCREEN_W - 4);
  menuFontTextTftRaw(cap, (SCREEN_W - menuFontWidth(cap)) / 2, 20, TFT_CYAN);
  menuFontEndTft();
}
static void renderMemDiagTft() {
  if (menu_dirty) {
    menu_dirty = false;
    char title[12], pg[8], hint[24];
    platformFlashCopy(title, sizeof title, platformFlashP("MEMORY VIEW"));
    platformSnprintf(pg, sizeof pg, "%u/%u", (unsigned)(mem_view_page + 1), (unsigned)MEM_VIEW_PAGES);
    platformFlashCopy(hint, sizeof hint, platformFlashP("</>: page  SEL: menu"));
    menuTftHeader(title, pg);
    memViewDrawCaptionTft();
    menuFontBeginTft(rgb565(10, 15, 28), 4, SCREEN_W - 4);
    menuFontTextTftRaw(hint, 4, 117, rgb565(110, 120, 140));
    menuFontEndTft();
    memViewDrawBodyTft();
    if (mem_view_menu) memViewDrawMenuTft();
  } else if (mem_diag_dirty && !mem_view_menu) memViewDrawBodyTft();   // live values; the menu box stays still
  mem_diag_dirty = false; menu_status_dirty = false; menu_console_dirty = false;
}

// ---- OLED
static void renderOledMemDiag() {
  OledMenuCanvas& c = oled_menu_canvas;
  MemRowList* LP = memViewRows();
  c.clear();
  if (!LP) return;
  MemRowList& L = *LP;
  memViewBuild(mem_view_page, L);
  char title[12], pg[8], name[24], cap[32];
  platformFlashCopy(title, sizeof title, platformFlashP("MEMORY VIEW"));
  platformSnprintf(pg, sizeof pg, "%u/%u", (unsigned)(mem_view_page + 1), (unsigned)MEM_VIEW_PAGES);
  deviceOledScreens::titleBand(c, title, pg, 11);
  platformFlashCopy(name, sizeof name, memViewPageNameP(mem_view_page));
  platformSnprintf(cap, sizeof cap, "< %s >", name);
  c.drawTextClipped((OLED_MENU_W - OledMenuCanvas::textWidth(cap)) / 2, 17, cap, true, OLED_MENU_W);
  const int maxTop = memViewMaxTop(L, MEM_OLED_BODY_H, true);
  if (mem_view_top > maxTop) mem_view_top = (uint8_t)maxTop;
  const int vis = memViewFitFrom(L, mem_view_top, MEM_OLED_BODY_H, true);
  const bool scroll = maxTop > 0;
  const int right = OLED_MENU_W - (scroll ? 4 : 1);
  int y = MEM_OLED_BODY_Y;
  char t[8];
  for (int i = mem_view_top; i < mem_view_top + vis; ++i) {
    const MemRow& r = L.r[i];
    c.drawTextClipped(1, y, r.label, true, 70);
    if (r.pct >= 0) {
      platformSnprintf(t, sizeof t, "%d%%", (int)r.pct);
      const int pw = OledMenuCanvas::textWidth(t);
      c.drawTextClipped(right - pw, y, t, true, 30);
      c.drawTextClipped(right - pw - 4 - OledMenuCanvas::textWidth(r.value), y, r.value, true, 50);
      const int bw = right - 1;
      c.hline(1, y + 10, bw, true);
      c.fillRect(1, y + 8, bw * r.pct / 100, 3, true);
    } else {
      c.drawTextClipped(right - OledMenuCanvas::textWidth(r.value), y, r.value, true, 90);
    }
    y += memRowHeight(r, true);
  }
  if (scroll) {
    const int th = MEM_OLED_BODY_H * vis / L.n < 4 ? 4 : MEM_OLED_BODY_H * vis / L.n;
    c.fillRect(127, MEM_OLED_BODY_Y, 1, MEM_OLED_BODY_H, true);
    c.fillRect(126, MEM_OLED_BODY_Y + (MEM_OLED_BODY_H - th) * mem_view_top / maxTop, 2, th, true);
  }
  if (mem_view_menu) {                                  // the page menu, a framed box over the body
    uint8_t acts[4]; const int n = memViewMenuItems(mem_view_page, acts);
    const int bh = 3 + n * 10, by = 63 - bh;
    c.fillRect(4, by - 1, OLED_MENU_W - 8, bh + 1, false);
    c.fillRect(4, by - 1, OLED_MENU_W - 8, 1, true); c.fillRect(4, 63, OLED_MENU_W - 8, 1, true);
    c.fillRect(4, by - 1, 1, bh + 1, true); c.fillRect(OLED_MENU_W - 5, by - 1, 1, bh + 1, true);
    for (int i = 0; i < n; ++i) {
      const int ry = by + 1 + i * 10;
      const bool sel = i == mem_view_menu_cursor;
      if (sel) c.fillRect(6, ry, OLED_MENU_W - 12, 9, true);
      platformFlashCopy(name, sizeof name, memViewActNameP(acts[i]));
      c.drawTextClipped(9, ry + 1, name, !sel, OLED_MENU_W - 18);
    }
  }
}

// ---- input (from handleMenuAction)
static void memViewInput(int nav_dir, int adj_dir, bool select_pressed) {
  if (mem_view_menu) {
    uint8_t acts[4]; const int n = memViewMenuItems(mem_view_page, acts);
    if (nav_dir) { mem_view_menu_cursor = (uint8_t)((mem_view_menu_cursor + n + (nav_dir > 0 ? 1 : -1)) % n); menu_dirty = true; }
    else if (adj_dir) { mem_view_menu = false; menu_dirty = true; }
    else if (select_pressed) {
      const uint8_t a = acts[mem_view_menu_cursor < n ? mem_view_menu_cursor : n - 1];
      mem_view_menu = false; menu_dirty = true;
      if (a == MEM_ACT_RESET) { memDiagReset(); platformLog("[MEM] view: peak and lowest reset\n"); }
      else if (a == MEM_ACT_CLOSE) { menu_show_mem_diag = false; mem_diag_dirty = false; menu_sync_req = true; memViewFreeRows(); }
    }
    return;
  }
  if (select_pressed) { mem_view_menu = true; mem_view_menu_cursor = 0; menu_dirty = true; return; }
  if (adj_dir) {
    mem_view_page = (uint8_t)((mem_view_page + MEM_VIEW_PAGES + (adj_dir > 0 ? 1 : -1)) % MEM_VIEW_PAGES);
    mem_view_top = 0; menu_dirty = true;
    return;
  }
  if (nav_dir) {
    MemRowList* LP = memViewRows(); if (!LP) return;
    MemRowList& L = *LP;
    memViewBuild(mem_view_page, L);
    const bool oled = menuOnOled();
    const int maxTop = memViewMaxTop(L, oled ? MEM_OLED_BODY_H : MEM_TFT_BODY_H, oled);
    const int t = (int)mem_view_top + (nav_dir > 0 ? 1 : -1);
    const uint8_t nt = (uint8_t)(t < 0 ? 0 : t > maxTop ? maxTop : t);
    if (nt != mem_view_top) { mem_view_top = nt; if (oled) menu_dirty = true; else mem_diag_dirty = true; }
  }
}
