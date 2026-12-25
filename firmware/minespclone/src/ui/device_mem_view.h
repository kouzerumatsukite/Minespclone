#pragma once
// Others > Memory view. Six pages (Left/Right): Heap, World pool, Log, Display, Render, Firmware. Up/Down
// scroll a page that does not fit; Select opens the page's small menu (its own options, Close, Cancel).
// Every page is a list of rows: a bar row (bytes + % of a reference) or a text row (label + value).
// Included after device_ui_oled.h (it reads the grey-mode buffers); the page state (g_menu.show_mem_diag, g_menu.mem_view_page...)
// is in menu_model.h. The heap tracker (Refactor v2 Phase 4: moved here from device_ui.h) comes first.

static uint32_t mem_peak_free = 0, mem_low_free = 0xFFFFFFFFUL;
struct MemDiag { uint32_t free, block, low, peak, stack; uint8_t frag; };
static inline void memDiagTrack() {
  const uint32_t f = platformFreeHeap();
  if (f > mem_peak_free) mem_peak_free = f;
  if (f < mem_low_free) mem_low_free = f;
}
static MemDiag memDiagSample() {
  memDiagTrack();
  MemDiag d;
  d.free = platformFreeHeap(); d.block = platformMaxFreeBlock(); d.frag = platformHeapFragPct();
  d.low = mem_low_free; d.peak = mem_peak_free ? mem_peak_free : 1U; d.stack = platformFreeStack();
  return d;
}
static inline unsigned memDiagPct(uint32_t v, uint32_t peak) { return peak ? (unsigned)((uint64_t)v * 100U / peak) : 0U; }
static void memDiagReset() { mem_peak_free = 0; mem_low_free = 0xFFFFFFFFUL; memDiagTrack(); }
static void menuOpenMemDiag() {
  g_menu.show_mem_diag = true; g_menu.mem_diag_dirty = false;
  g_menu.mem_view_page = 0; g_menu.mem_view_top = 0; g_menu.mem_view_menu = false; g_menu.mem_view_menu_cursor = 0;
  menu_dirty = true; menu_sync_req = true;
  const MemDiag d = memDiagSample();
  platformLog("[MEM] diag open: free %u B, block %u B, lowest %u B, peak %u B, frag %u%%\n",
              (unsigned)d.free, (unsigned)d.block, (unsigned)d.low, (unsigned)d.peak, (unsigned)d.frag);
}
static bool memDiagTick(uint32_t now) {               // true every 250 ms while the diag is open
  static uint32_t last = 0;
  if ((uint32_t)(now - last) < 250U) return false;
  last = now;
  return true;
}

// All labels are flash strings copied into RAM rows here: the drawing code reads RAM only.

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

// The title band shows the page's own name in capitals ("HEAP", "WORLD POOL"...), not "MEMORY VIEW".
static void memViewTitle(char* out, size_t n) {
  platformFlashCopy(out, n, memViewPageNameP(g_menu.mem_view_page));
  for (char* q = out; *q; ++q) if (*q >= 'a' && *q <= 'z') *q = (char)(*q - 'a' + 'A');
}

static void memViewBuild(uint8_t page, MemRowList& L) {
  const uint32_t heapTotal = platformHeapTotal();
  L.n = 0;
  if (page == 0) {                                     // Heap: bars against the most free heap seen
    const MemDiag d = memDiagSample();
    L.bar(platformFlashP("Free heap"), d.free, d.peak, MEM_C_GREEN);
    L.bar(platformFlashP("Largest block"), d.block, d.peak, MEM_C_CYAN);
    L.bar(platformFlashP("Lowest free"), d.low, d.peak, MEM_C_ORANGE);
    L.bytes(platformFlashP("Peak free"), d.peak, MEM_C_WHITE);
    L.bytes(platformFlashP("Stack"), d.stack);
    MemRow* m = L.text(platformFlashP("Frag")); if (m) platformSnprintf(m->value, sizeof m->value, "%u%%", (unsigned)d.frag);
    L.bytes(platformFlashP("Heap total"), heapTotal);
    L.bytes(platformFlashP("This view"), (uint32_t)sizeof(MemRowList));   // Its rows are in the numbers above while open
    L.bytes(platformFlashP("USB host"), usbhost::g_usb.mem ? (uint32_t)sizeof(usbhost::Mem) : 0U);   // Heap while on
  } else if (page == 1) {                              // World pool: bars against the heap total
    const uint32_t poolBytes = (uint32_t)allocated_pool_capacity * (uint32_t)sizeof(SubChunk);
    if (!subchunk_pool) { MemRow* m = L.text(platformFlashP("No world loaded"), MEM_C_WHITE); (void)m; }
    L.bar(platformFlashP("Chunk pool"), poolBytes, heapTotal, MEM_C_GREEN);
    MemRow* m = L.text(platformFlashP("Units (120 B)"));
    if (m) platformSnprintf(m->value, sizeof m->value, "%d / %d", subchunk_pool ? 2*active_pool_slots-poolFreeHalves() : 0, 2*active_pool_slots);
    m=L.text(platformFlashP("Free pairs"));
    if(m) platformSnprintf(m->value,sizeof m->value,"%d / %d",subchunk_pool?poolFreeCount():0,active_pool_slots);
    L.bar(platformFlashP("Region cache"), (uint32_t)regionstore::cacheBytes(), heapTotal, MEM_C_CYAN);
    L.bar(platformFlashP("Grey reserve"), pool_display_reserve, heapTotal, MEM_C_ORANGE);
    // Residency metrics (residency.h); the same numbers as the [RESIDENCY] serial line
    const ResidencyMetrics& rm = res_metrics;
    m = L.text(platformFlashP("Holes/frame"));
    if (m) platformSnprintf(m->value, sizeof m->value, "%u (max %u)", (unsigned)rm.last_holes, (unsigned)rm.win_holes_max);
    m = L.text(platformFlashP("First unknown"));   // Unloaded subchunks the rays met first
    if (m) platformSnprintf(m->value, sizeof m->value, "%u", (unsigned)res_first_unknown_count);
    m = L.text(platformFlashP("Predicted empty"));   // Subchunks set empty from column summaries
    if (m) platformSnprintf(m->value, sizeof m->value, "%u (%d/%d col)", (unsigned)res_predicted, resSummaryCount(), active_cols_xz * active_cols_xz);
    m = L.text(platformFlashP("Loads b/d/v/r"));   // Loads per class: bubble, demand, view cone, rest
    if (m) platformSnprintf(m->value, sizeof m->value, "%s%u/%u/%u/%u", stream_order_view ? "" : "N ",
      (unsigned)res_class_loads[RES_CLASS_BUBBLE], (unsigned)res_class_loads[RES_CLASS_DEMAND],
      (unsigned)(res_class_loads[RES_CLASS_CONE_SURFACE] + res_class_loads[RES_CLASS_CONE]),
      (unsigned)res_class_loads[RES_CLASS_REST]);
    m = L.text(platformFlashP("Touched slots"));
    if (m) platformSnprintf(m->value, sizeof m->value, "%u", (unsigned)rm.last_touched);
    m = L.text(platformFlashP("Shift fill"));
    if (m) {
      if (rm.shift_axis) platformFlashCopy(m->value, sizeof m->value, platformFlashP("filling"));
      else platformSnprintf(m->value, sizeof m->value, "%lu ms (max %lu)", (unsigned long)rm.shift_fill_last_ms, (unsigned long)rm.shift_fill_max_ms);
    }
    m = L.text(platformFlashP("Turn fill"));
    if (m) {
      if (rm.turn_active) platformFlashCopy(m->value, sizeof m->value, platformFlashP("filling"));
      else platformSnprintf(m->value, sizeof m->value, "%lu ms (max %lu)", (unsigned long)rm.turn_fill_last_ms, (unsigned long)rm.turn_fill_max_ms);
    }
    L.bytes(platformFlashP("Metrics (static)"), (uint32_t)(sizeof(res_metrics) + sizeof(res_touched)
                                                           + sizeof(res_first_unknown) + sizeof(res_first_unknown_count)
                                                           + sizeof(res_col_sum) + sizeof(res_sum_key) + sizeof(res_predicted)
                                                           + sizeof(res_class_loads)));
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
    L.bar(platformFlashP("Console history"), (uint32_t)g_menu.console.heapBytes(), heapTotal, MEM_C_CYAN);
    m = L.text(platformFlashP("Logs on flash"));
    if (m) platformSnprintf(m->value, sizeof m->value, "%lu B", (unsigned long)g_log.usage_bytes);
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
    L.bytes(platformFlashP("Window metadata"), (uint32_t)worldWindowBytes(world_window_capacity,active_world_h));
    L.bytes(platformFlashP("Load guards"), (uint32_t)res_guard_bytes);   // Swap Guard / Prefetch Pause tables
  } else {                                             // Firmware
    MemRow* m = L.text(platformFlashP("Version"), MEM_C_WHITE);
    if (m) platformFlashCopy(m->value, sizeof m->value, platformFlashP(MINESPCLONE_VERSION));
    m = L.text(platformFlashP("Built"));
    if (m) platformFlashCopy(m->value, sizeof m->value, platformFlashP(__DATE__ " " __TIME__));
    const uint32_t sketch = ESP.getSketchSize(), space = ESP.getFreeSketchSpace();
    L.bar(platformFlashP("Sketch"), sketch, sketch + space, MEM_C_GREEN);
    L.bytes(platformFlashP("Flash chip"), platformFlashChipSize());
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
// No "< page >" caption row any more (the title names the page), so the body starts right under the header.
static const int MEM_TFT_BODY_Y = 21, MEM_TFT_BODY_H = 93;   // hint at 117
static const int MEM_OLED_BODY_Y = 18, MEM_OLED_BODY_H = 46; // rows 18..63, under the yellow band
static const int MEM_OLED_LEFT = 4;   // Labels and bars start at x 4, the title's x (titleBand draws at 4)

// ---- the per-page menu (Select)
static const uint8_t MEM_ACT_RESET = 1, MEM_ACT_CLOSE = 2, MEM_ACT_CANCEL = 3;
static const uint8_t MEM_ACT_COMPRESS = 4, MEM_ACT_PICK = 5, MEM_ACT_RECOMPRESS = 6, MEM_ACT_UNCOMPRESS = 7;   // Log page
static const uint8_t MEM_ACT_PRINT_PAGE = 8, MEM_ACT_PRINT_ALL = 9;   // Every page
static const uint8_t MEM_ACTS_MAX = 10;
// The menu box shows at most this many rows and scrolls with the cursor.
// OLED 4 rows (3 + 4 x 10 = 43 px from row 20): the box stays in the blue body (rows 16..63), never the
// yellow band (rows 0..15); 5 rows were 53 px and reached row 10.
static const int MEM_MENU_VIS_TFT = 7, MEM_MENU_VIS_OLED = 4;
static int memMenuFirst(int n, int vis) {
  if (n <= vis) return 0;
  const int c = g_menu.mem_view_menu_cursor;
  return c < vis ? 0 : (c - vis + 1 > n - vis ? n - vis : c - vis + 1);
}
static int memViewMenuItems(uint8_t page, uint8_t* acts) {
  int n = 0;
  if (page == 0) acts[n++] = MEM_ACT_RESET;
  if (page == 2) { acts[n++] = MEM_ACT_COMPRESS; acts[n++] = MEM_ACT_PICK; acts[n++] = MEM_ACT_RECOMPRESS; acts[n++] = MEM_ACT_UNCOMPRESS; }
  acts[n++] = MEM_ACT_PRINT_PAGE; acts[n++] = MEM_ACT_PRINT_ALL;
  acts[n++] = MEM_ACT_CLOSE; acts[n++] = MEM_ACT_CANCEL;
  return n;
}
static const char* memViewActNameP(uint8_t a) {
  if (a == MEM_ACT_RESET) return platformFlashP("Reset peak/lowest");
  if (a == MEM_ACT_CLOSE) return platformFlashP("Close Memory view");
  if (a == MEM_ACT_COMPRESS) return platformFlashP("Compress all");
  if (a == MEM_ACT_PICK) return platformFlashP("Compress selected");
  if (a == MEM_ACT_RECOMPRESS) return platformFlashP("Recompress all");
  if (a == MEM_ACT_UNCOMPRESS) return platformFlashP("Uncompress all");
  if (a == MEM_ACT_PRINT_PAGE) return platformFlashP("Print page to log");
  if (a == MEM_ACT_PRINT_ALL) return platformFlashP("Print all to log");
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
  memViewBuild(g_menu.mem_view_page, L);
  const uint16_t bg = rgb565(10, 15, 28), track = rgb565(40, 48, 64);
  const int maxTop = memViewMaxTop(L, MEM_TFT_BODY_H, false);
  if (g_menu.mem_view_top > maxTop) g_menu.mem_view_top = (uint8_t)maxTop;
  const int vis = memViewFitFrom(L, g_menu.mem_view_top, MEM_TFT_BODY_H, false);
  const bool scroll = maxTop > 0;
  const int right = SCREEN_W - (scroll ? 8 : 4);
  int y = MEM_TFT_BODY_Y;
  char t[8];
  for (int i = g_menu.mem_view_top; i < g_menu.mem_view_top + vis; ++i) {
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
    const int ty = MEM_TFT_BODY_Y + (MEM_TFT_BODY_H - th) * g_menu.mem_view_top / maxTop;
    lcd.fillRect(SCREEN_W - 4, MEM_TFT_BODY_Y, 2, MEM_TFT_BODY_H, track);
    lcd.fillRect(SCREEN_W - 4, ty, 2, th, TFT_CYAN);
  }
}
static void memViewDrawMenuTft() {
  uint8_t acts[MEM_ACTS_MAX]; const int n = memViewMenuItems(g_menu.mem_view_page, acts);
  const int vis = n < MEM_MENU_VIS_TFT ? n : MEM_MENU_VIS_TFT, first = memMenuFirst(n, vis);
  const int bx = 10, bw = SCREEN_W - 20, bh = 8 + vis * 12, by = vis > 4 ? 24 : 40;
  const uint16_t box = rgb565(20, 35, 60);
  lcd.fillRect(bx, by, bw, bh, box);
  lcd.drawRect(bx, by, bw, bh, TFT_CYAN);
  char name[24];
  for (int v = 0; v < vis; ++v) {
    const int i = first + v, y = by + 4 + v * 12;
    const bool sel = i == g_menu.mem_view_menu_cursor;
    if (sel) lcd.fillRect(bx + 2, y - 1, bw - 4 - (n > vis ? 4 : 0), 11, rgb565(40, 90, 140));
    platformFlashCopy(name, sizeof name, memViewActNameP(acts[i]));
    menuFontBeginTft(sel ? rgb565(40, 90, 140) : box, bx + 2, bx + bw - 6);
    menuFontTextTftRaw(name, bx + 6, y, sel ? TFT_WHITE : rgb565(170, 170, 190));
    menuFontEndTft();
  }
  if (n > vis) {                                        // scroll thumb inside the box
    const int th = (bh - 4) * vis / n, ty = by + 2 + (bh - 4 - th) * first / (n - vis);
    lcd.fillRect(bx + bw - 5, by + 2, 2, bh - 4, rgb565(40, 48, 64));
    lcd.fillRect(bx + bw - 5, ty, 2, th, TFT_CYAN);
  }
}
static void renderMemDiagTft() {
  if (menu_dirty) {
    menu_dirty = false;
    char title[16], pg[8], hint[24];
    memViewTitle(title, sizeof title);
    platformSnprintf(pg, sizeof pg, "%u/%u", (unsigned)(g_menu.mem_view_page + 1), (unsigned)MEM_VIEW_PAGES);
    platformFlashCopy(hint, sizeof hint, platformFlashP("</>: page  SEL: menu"));
    menuTftHeader(title, pg);
    menuFontBeginTft(rgb565(10, 15, 28), 4, SCREEN_W - 4);
    menuFontTextTftRaw(hint, 4, 117, rgb565(110, 120, 140));
    menuFontEndTft();
    memViewDrawBodyTft();
    if (g_menu.mem_view_menu) memViewDrawMenuTft();
  } else if (g_menu.mem_diag_dirty && !g_menu.mem_view_menu) memViewDrawBodyTft();   // live values; the menu box stays still
  g_menu.mem_diag_dirty = false; g_menu.status_dirty = false; g_menu.console_dirty = false;
}

// ---- OLED
static void renderOledMemDiag() {
  OledMenuCanvas& c = oled_menu_canvas;
  MemRowList* LP = memViewRows();
  c.clear();
  if (!LP) return;
  MemRowList& L = *LP;
  memViewBuild(g_menu.mem_view_page, L);
  char title[16], pg[8], name[24];
  memViewTitle(title, sizeof title);
  platformSnprintf(pg, sizeof pg, "%u/%u", (unsigned)(g_menu.mem_view_page + 1), (unsigned)MEM_VIEW_PAGES);
  deviceOledScreens::titleBand(c, title, pg, 11);
  const int maxTop = memViewMaxTop(L, MEM_OLED_BODY_H, true);
  if (g_menu.mem_view_top > maxTop) g_menu.mem_view_top = (uint8_t)maxTop;
  const int vis = memViewFitFrom(L, g_menu.mem_view_top, MEM_OLED_BODY_H, true);
  const bool scroll = maxTop > 0;
  const int right = OLED_MENU_W - (scroll ? 4 : 1);
  int y = MEM_OLED_BODY_Y;
  char t[8];
  for (int i = g_menu.mem_view_top; i < g_menu.mem_view_top + vis; ++i) {
    const MemRow& r = L.r[i];
    c.drawTextClipped(MEM_OLED_LEFT, y, r.label, true, 70);
    if (r.pct >= 0) {
      platformSnprintf(t, sizeof t, "%d%%", (int)r.pct);
      const int pw = OledMenuCanvas::textWidth(t);
      c.drawTextClipped(right - pw, y, t, true, 30);
      c.drawTextClipped(right - pw - 4 - OledMenuCanvas::textWidth(r.value), y, r.value, true, 50);
      const int bw = right - MEM_OLED_LEFT;
      c.hline(MEM_OLED_LEFT, y + 10, bw, true);
      c.fillRect(MEM_OLED_LEFT, y + 8, bw * r.pct / 100, 3, true);
    } else {
      c.drawTextClipped(right - OledMenuCanvas::textWidth(r.value), y, r.value, true, 90);
    }
    y += memRowHeight(r, true);
  }
  if (scroll) {
    const int th = MEM_OLED_BODY_H * vis / L.n < 4 ? 4 : MEM_OLED_BODY_H * vis / L.n;
    c.fillRect(127, MEM_OLED_BODY_Y, 1, MEM_OLED_BODY_H, true);
    c.fillRect(126, MEM_OLED_BODY_Y + (MEM_OLED_BODY_H - th) * g_menu.mem_view_top / maxTop, 2, th, true);
  }
  if (g_menu.mem_view_menu) {                                  // the page menu, a framed box over the body
    uint8_t acts[MEM_ACTS_MAX]; const int n = memViewMenuItems(g_menu.mem_view_page, acts);
    const int vis = n < MEM_MENU_VIS_OLED ? n : MEM_MENU_VIS_OLED, first = memMenuFirst(n, vis);
    const int rh = 10, bh = 3 + vis * rh, by = 63 - bh;
    c.fillRect(4, by - 1, OLED_MENU_W - 8, bh + 1, false);
    c.fillRect(4, by - 1, OLED_MENU_W - 8, 1, true); c.fillRect(4, 63, OLED_MENU_W - 8, 1, true);
    c.fillRect(4, by - 1, 1, bh + 1, true); c.fillRect(OLED_MENU_W - 5, by - 1, 1, bh + 1, true);
    const int hw = OLED_MENU_W - 12 - (n > vis ? 3 : 0);
    for (int v = 0; v < vis; ++v) {
      const int i = first + v, ry = by + 1 + v * rh;
      const bool sel = i == g_menu.mem_view_menu_cursor;
      if (sel) c.fillRect(6, ry, hw, rh, true);          // One pixel taller than rh - 1
      platformFlashCopy(name, sizeof name, memViewActNameP(acts[i]));
      c.drawTextClipped(9, ry + 1, name, !sel, hw - 4);
    }
    if (n > vis) {                                      // scroll thumb
      const int th = (bh - 2) * vis / n, ty = by + (bh - 2 - th) * first / (n - vis);
      c.fillRect(OLED_MENU_W - 8, by, 1, bh - 1, true);
      c.fillRect(OLED_MENU_W - 9, ty, 2, th, true);
    }
  }
}

// Print Memory view to the log: one line per row, "[MEMVIEW] <page> | <label> = <value>, <pct>%".
static void memViewPrintPage(uint8_t page, MemRowList& L) {
  memViewBuild(page, L);
  char pname[24]; platformFlashCopy(pname, sizeof pname, memViewPageNameP(page));
  for (int i = 0; i < L.n; ++i) {
    const MemRow& r = L.r[i];
    if (r.pct >= 0) platformLog("[MEMVIEW] %s | %s = %s, %d%%\n", pname, r.label, r.value, (int)r.pct);
    else if (r.value[0]) platformLog("[MEMVIEW] %s | %s = %s\n", pname, r.label, r.value);
    else platformLog("[MEMVIEW] %s | %s\n", pname, r.label);
  }
}
static void memViewPrint(bool all) {
  MemRowList* LP = memViewRows(); if (!LP) return;
  platformLog("[MEMVIEW] ---- Memory view " MINESPCLONE_VERSION ", uptime %lu s ----\n", (unsigned long)(millis() / 1000UL));
  if (all) { for (uint8_t p = 0; p < MEM_VIEW_PAGES; ++p) memViewPrintPage(p, *LP); }
  else memViewPrintPage(g_menu.mem_view_page, *LP);
}

// ---- input (from handleMenuAction)
static void memViewInput(int nav_dir, int adj_dir, bool select_pressed) {
  if (g_menu.mem_view_menu) {
    uint8_t acts[MEM_ACTS_MAX]; const int n = memViewMenuItems(g_menu.mem_view_page, acts);
    if (nav_dir) { g_menu.mem_view_menu_cursor = (uint8_t)((g_menu.mem_view_menu_cursor + n + (nav_dir > 0 ? 1 : -1)) % n); menu_dirty = true; }
    else if (adj_dir) { g_menu.mem_view_menu = false; menu_dirty = true; }
    else if (select_pressed) {
      const uint8_t a = acts[g_menu.mem_view_menu_cursor < n ? g_menu.mem_view_menu_cursor : n - 1];
      g_menu.mem_view_menu = false; menu_dirty = true;
      if (a == MEM_ACT_RESET) { memDiagReset(); platformLog("[MEM] view: peak and lowest reset\n"); }
      else if (a == MEM_ACT_PRINT_PAGE || a == MEM_ACT_PRINT_ALL) memViewPrint(a == MEM_ACT_PRINT_ALL);
      else if (a == MEM_ACT_CLOSE) { g_menu.show_mem_diag = false; g_menu.mem_diag_dirty = false; menu_sync_req = true; memViewFreeRows(); }
      else if (a == MEM_ACT_COMPRESS || a == MEM_ACT_RECOMPRESS || a == MEM_ACT_UNCOMPRESS) {
        memViewFreeRows();
        menuLogConvert(a == MEM_ACT_COMPRESS ? logconv::OP_COMPRESS : a == MEM_ACT_RECOMPRESS ? logconv::OP_RECOMPRESS : logconv::OP_UNCOMPRESS);
      } else if (a == MEM_ACT_PICK) { memViewFreeRows(); menuLogPickStart(); }
    }
    return;
  }
  if (select_pressed) { g_menu.mem_view_menu = true; g_menu.mem_view_menu_cursor = 0; menu_dirty = true; return; }
  if (adj_dir) {
    g_menu.mem_view_page = (uint8_t)((g_menu.mem_view_page + MEM_VIEW_PAGES + (adj_dir > 0 ? 1 : -1)) % MEM_VIEW_PAGES);
    g_menu.mem_view_top = 0; menu_dirty = true;
    return;
  }
  if (nav_dir) {
    MemRowList* LP = memViewRows(); if (!LP) return;
    MemRowList& L = *LP;
    memViewBuild(g_menu.mem_view_page, L);
    const bool oled = menuOnOled();
    const int maxTop = memViewMaxTop(L, oled ? MEM_OLED_BODY_H : MEM_TFT_BODY_H, oled);
    const int t = (int)g_menu.mem_view_top + (nav_dir > 0 ? 1 : -1);
    const uint8_t nt = (uint8_t)(t < 0 ? 0 : t > maxTop ? maxTop : t);
    if (nt != g_menu.mem_view_top) { g_menu.mem_view_top = nt; if (oled) menu_dirty = true; else g_menu.mem_diag_dirty = true; }
  }
}

// ---- Log conversion progress / result screen (both displays).
// Bars are stacked: [1] output written (green), [2] source read (cyan), [3] the rest of the total (grey track).
// For uncompress the output is bigger than the source, so only [2] and [3] are drawn and the output is in the text.
struct ConvBar { uint32_t out, done, total; };
static ConvBar convAll() {
  const bool cur = logconv::st.step != logconv::S_NEXT && logconv::running();
  return { logconv::st.allOut + (cur ? logconv::st.fileOut : 0U), logconv::st.allInDone + (cur ? logconv::st.fileInPos : 0U), logconv::st.allIn };
}
static ConvBar convFile() { return { logconv::st.fileOut, logconv::st.fileInPos, logconv::st.fileIn }; }
static unsigned convPct(uint32_t a, uint32_t b) { return b ? (unsigned)((uint64_t)(a > b ? b : a) * 100U / b) : 100U; }
static const char* convOpNameP() {
  return logconv::st.op == logconv::OP_UNCOMPRESS ? platformFlashP("Uncompressing") :
         logconv::st.op == logconv::OP_RECOMPRESS ? platformFlashP("Recompressing") : platformFlashP("Compressing");
}
static void convStackTft(int x, int y, int w, int h, const ConvBar& b) {
  const uint32_t t = b.total ? b.total : 1U;
  const uint32_t done = b.done > t ? t : b.done;
  const uint32_t out = logconv::st.op == logconv::OP_UNCOMPRESS ? 0U : (b.out > done ? done : b.out);
  const int wDone = (int)((uint64_t)w * done / t), wOut = (int)((uint64_t)w * out / t);
  if (wOut > 0) lcd.fillRect(x, y, wOut, h, rgb565(80, 230, 110));
  if (wDone > wOut) lcd.fillRect(x + wOut, y, wDone - wOut, h, rgb565(80, 205, 255));
  if (w > wDone) lcd.fillRect(x + wDone, y, w - wDone, h, rgb565(70, 78, 96));
}
static void convStackOled(OledMenuCanvas& c, int x, int y, int w, int h, const ConvBar& b) {
  const uint32_t t = b.total ? b.total : 1U;
  const uint32_t done = b.done > t ? t : b.done;
  const uint32_t out = logconv::st.op == logconv::OP_UNCOMPRESS ? 0U : (b.out > done ? done : b.out);
  const int wDone = (int)((uint64_t)w * done / t), wOut = (int)((uint64_t)w * out / t);
  c.fillRect(x, y + h - 1, w, 1, true);                                    // [3] total: the track line
  c.fillRect(x, y, wOut, h, true);                                         // [1] output: solid
  for (int i = wOut; i < wDone; ++i) for (int j = 0; j < h - 1; ++j)       // [2] read: checkered
    if (((i + j) & 1) == 0) c.setPixel(x + i, y + j, true);
}
static void renderLogConvTft() {
  const uint16_t bg = rgb565(10, 15, 28), green = rgb565(80, 230, 110), cyan = rgb565(80, 205, 255), grey = rgb565(170, 170, 190);
  char title[16], right[12], t[40], name[24];
  platformFlashCopy(title, sizeof title, platformFlashP("LOG CONVERT"));
  platformSnprintf(right, sizeof right, "%u/%u", (unsigned)logconv::st.filesDone, (unsigned)logconv::st.filesTotal);
  menuTftHeader(title, right);
  menuFontBeginTft(bg, 4, SCREEN_W - 4);
  platformFlashCopy(name, sizeof name, convOpNameP());
  if (logconv::st.op != logconv::OP_UNCOMPRESS)
    platformSnprintf(t, sizeof t, "%s, PX1 %u B", name, (unsigned)LOG_PX1_WINDOWS[logconv::st.window]);
  else platformSnprintf(t, sizeof t, "%s to .txt", name);
  menuFontTextTftRaw(t, 4, 20, TFT_WHITE);
  const ConvBar a = convAll();
  platformSnprintf(t, sizeof t, "All files %u/%u", (unsigned)logconv::st.filesDone, (unsigned)logconv::st.filesTotal);
  menuFontTextTftRaw(t, 4, 31, TFT_WHITE);
  platformSnprintf(t, sizeof t, "%u%%", convPct(a.done, a.total));
  menuFontTextTftRaw(t, SCREEN_W - 4 - menuFontWidth(t), 31, cyan);
  platformSnprintf(t, sizeof t, "%lu / %lu B", (unsigned long)a.done, (unsigned long)a.total);
  menuFontTextTftRaw(t, 4, 40, cyan);
  menuFontEndTft();
  convStackTft(4, 49, SCREEN_W - 8, 5, a);
  menuFontBeginTft(bg, 4, SCREEN_W - 4);
  if (logconv::running()) {
    const ConvBar f = convFile();
    platformSnprintf(t, sizeof t, "session_%06lu.%s", (unsigned long)logconv::st.fileId, logconv::srcPx1() ? "px1" : "txt");
    menuFontTextTftRaw(t, 4, 59, TFT_WHITE);
    platformSnprintf(t, sizeof t, "%u%%", convPct(f.done, f.total));
    menuFontTextTftRaw(t, SCREEN_W - 4 - menuFontWidth(t), 59, cyan);
    platformSnprintf(t, sizeof t, "%lu / %lu B", (unsigned long)f.done, (unsigned long)f.total);
    menuFontTextTftRaw(t, 4, 68, cyan);
    menuFontEndTft();
    convStackTft(4, 77, SCREEN_W - 8, 5, f);
    menuFontBeginTft(bg, 4, SCREEN_W - 4);
    platformSnprintf(t, sizeof t, "Written %lu B", (unsigned long)a.out);
    menuFontTextTftRaw(t, 4, 88, green);
    if (logconv::st.step == logconv::S_VERIFY) { platformFlashCopy(name, sizeof name, platformFlashP("checking")); menuFontTextTftRaw(name, SCREEN_W - 4 - menuFontWidth(name), 88, grey); }
  } else {
    char why[32]; logconv::whyText(logconv::st.why, why, sizeof why);
    platformFlashCopy(name, sizeof name, logconv::st.phase == logconv::DONE ? platformFlashP("Done") :
                                         logconv::st.phase == logconv::STOPPED ? platformFlashP("Stopped") : platformFlashP("Failed"));
    menuFontTextTftRaw(name, 4, 59, logconv::st.phase == logconv::DONE ? green : rgb565(255, 90, 90));
    if (why[0]) menuFontTextTftRaw(why, 4, 68, grey);
    platformSnprintf(t, sizeof t, "%lu B -> %lu B", (unsigned long)logconv::st.allInDone, (unsigned long)logconv::st.allOut);
    menuFontTextTftRaw(t, 4, 79, green);
    platformSnprintf(t, sizeof t, "kept %u, skipped %u", (unsigned)logconv::st.kept, (unsigned)logconv::st.skipped);
    menuFontTextTftRaw(t, 4, 88, grey);
  }
  platformFlashCopy(name, sizeof name, logconv::running() ? platformFlashP("SEL: stop") : platformFlashP("SEL: close"));
  menuFontTextTftRaw(name, 4, 117, rgb565(110, 120, 140));
  menuFontEndTft();
}
static void renderLogConvOled() {
  OledMenuCanvas& c = oled_menu_canvas;
  c.clear();
  char title[16], right[12], t[40], name[24];
  platformFlashCopy(title, sizeof title, platformFlashP("LOG CONVERT"));
  platformSnprintf(right, sizeof right, "%u/%u", (unsigned)logconv::st.filesDone, (unsigned)logconv::st.filesTotal);
  deviceOledScreens::titleBand(c, title, right, 11);
  const ConvBar a = convAll();
  platformSnprintf(t, sizeof t, "All %lu/%lu B", (unsigned long)a.done, (unsigned long)a.total);
  c.drawTextClipped(1, 17, t, true, 100);
  platformSnprintf(t, sizeof t, "%u%%", convPct(a.done, a.total));
  c.drawTextClipped(OLED_MENU_W - 1 - OledMenuCanvas::textWidth(t), 17, t, true, 30);
  convStackOled(c, 1, 26, OLED_MENU_W - 2, 4, a);
  if (logconv::running()) {
    const ConvBar f = convFile();
    platformSnprintf(t, sizeof t, "#%06lu %lu/%lu B", (unsigned long)logconv::st.fileId, (unsigned long)f.done, (unsigned long)f.total);
    c.drawTextClipped(1, 33, t, true, 104);
    platformSnprintf(t, sizeof t, "%u%%", convPct(f.done, f.total));
    c.drawTextClipped(OLED_MENU_W - 1 - OledMenuCanvas::textWidth(t), 33, t, true, 30);
    convStackOled(c, 1, 42, OLED_MENU_W - 2, 4, f);
    platformFlashCopy(name, sizeof name, convOpNameP());
    platformSnprintf(t, sizeof t, "%s %lu B", name, (unsigned long)a.out);
    c.drawTextClipped(1, 50, t, true, OLED_MENU_W - 2);
  } else {
    char why[32]; logconv::whyText(logconv::st.why, why, sizeof why);
    platformFlashCopy(name, sizeof name, logconv::st.phase == logconv::DONE ? platformFlashP("Done") :
                                         logconv::st.phase == logconv::STOPPED ? platformFlashP("Stopped") : platformFlashP("Failed"));
    platformSnprintf(t, sizeof t, "%s %lu -> %lu B", name, (unsigned long)logconv::st.allInDone, (unsigned long)logconv::st.allOut);
    c.drawTextClipped(1, 33, t, true, OLED_MENU_W - 2);
    if (why[0]) c.drawTextClipped(1, 42, why, true, OLED_MENU_W - 2);
    else { platformSnprintf(t, sizeof t, "kept %u, skipped %u", (unsigned)logconv::st.kept, (unsigned)logconv::st.skipped); c.drawTextClipped(1, 42, t, true, OLED_MENU_W - 2); }
    platformFlashCopy(name, sizeof name, platformFlashP("SEL: close"));
    c.drawTextClipped(1, 52, name, true, OLED_MENU_W - 2);
  }
}
