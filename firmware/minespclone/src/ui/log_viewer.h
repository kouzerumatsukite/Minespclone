#pragma once
// Saved-log viewer and the About screen it also shows (split from device_ui.h in Refactor v2 Phase 4): fixed-width visual
// rows read through LogReader, scrolling, and the log-file window. Included after the log headers (device_log.h).


// Read old sessions in fixed-width rows. This avoids allocating a whole-file
// buffer on the ESP8266 heap.
static bool menuLogReadVisualRow(LogReader& file, char out[MenuConsole::COLS + 1]) {
  unsigned col = 0;
  bool got = false;
  while (file.available()) {
    const int raw = file.read();
    if (raw < 0) break;
    const char c = (char)raw;
    if (c == '\r') continue;
    if (c == '\n') { got = true; break; }
    out[col++] = (c >= 32 && c <= 126) ? c : ' ';
    got = true;
    if (col >= MenuConsole::COLS) {
      if (file.peek() == '\r') file.read();
      if (file.peek() == '\n') file.read();
      break;
    }
  }
  out[col] = '\0';
  return got;
}

static unsigned menuLogCountVisualRows(LogReader& file) {
  if (!file) return 0;
  file.seek(0, SeekSet);
  unsigned rows = 0, col = 0;
  bool any = false;
  while (file.available()) {
    const int raw = file.read();
    if (raw < 0) break;
    const char c = (char)raw;
    if (c == '\r') continue;
    if (c == '\n') { ++rows; col = 0; any = false; }
    else {
      ++col; any = true;
      if (col >= MenuConsole::COLS) {
        ++rows; col = 0; any = false;
        if (file.peek() == '\r') file.read();
        if (file.peek() == '\n') file.read();
      }
    }
  }
  if (any) ++rows;
  file.seek(0, SeekSet);
  return rows;
}

// Rows visible in the full-screen log viewers: the OLED window shows 5, the TFT body 14 or so.
static unsigned menuLogViewRows() {
  if (menuOnOled()) return deviceOledScreens::LOG_ROWS;
  return (unsigned)((SCREEN_H - 18) / 8);   // No STA/AP footer in the viewers, 13 rows
}

// New scroll offset after moving `step` rows toward older lines (negative = newer), clamped to 0..maxOffset.
static unsigned menuLogScrollClamp(unsigned scroll, int step, unsigned maxOffset) {
  long v = (long)scroll + step;
  if (v < 0) v = 0;
  if (v > (long)maxOffset) v = (long)maxOffset;
  return (unsigned)v;
}

// Open the saved session at `index` of g_menu.log_files[] in the full-screen viewer (TFT and OLED).
static void menuLogOpenSaved(unsigned index) {
  platformSnprintf(g_menu.log_view_path, sizeof(g_menu.log_view_path), "/logs/%s", g_menu.log_files[index]);
  g_menu.saved_log_scroll = 0;
  LogReader selectedLog; selectedLog.open(g_menu.log_view_path);
  g_menu.saved_log_total_rows = selectedLog ? menuLogCountVisualRows(selectedLog) : 0U;
  if (selectedLog) selectedLog.close();
  g_menu.show_file_log = true;
  menu_dirty = true; menu_sync_req = true;
}

// Fetch `rows` visual rows of the open saved log, `scroll` rows back from the end, as trimmed text.
// Rows containing error/fail/crash set `alert`. Returns false when the file cannot be opened.
static bool menuLogFetchSavedWindow(unsigned rows, char (*lines)[28], bool* alert, unsigned& scroll, unsigned& maxOffset) {
  LogReader file; file.open(g_menu.log_view_path);
  for (unsigned r = 0; r < rows; ++r) { lines[r][0] = '\0'; alert[r] = false; }
  maxOffset = 0;
  if (!file) return false;
  const unsigned total = g_menu.saved_log_total_rows ? g_menu.saved_log_total_rows : menuLogCountVisualRows(file);
  maxOffset = total > rows ? total - rows : 0U;
  if (scroll > maxOffset) scroll = maxOffset;
  const unsigned first = total > rows + scroll ? total - rows - scroll : 0U;
  char text[MenuConsole::COLS + 1] = {};
  for (unsigned i = 0; i < first; ++i)
    if (!menuLogReadVisualRow(file, text)) break;
  for (unsigned r = 0; r < rows; ++r) {
    for (unsigned i = 0; i <= MenuConsole::COLS; ++i) text[i] = '\0';
    if (!menuLogReadVisualRow(file, text)) break;
    unsigned n = 0;
    while (text[n] && n < MenuConsole::COLS) { lines[r][n] = text[n]; ++n; }
    while (n && lines[r][n - 1] == ' ') --n;
    lines[r][n] = '\0';
    alert[r] = menuContainsIgnoreCase(lines[r], "error") || menuContainsIgnoreCase(lines[r], "fail") ||
               menuContainsIgnoreCase(lines[r], "crash");
  }
  file.close();
  return true;
}

// The About screen. Rows of at most MenuConsole::COLS (24) characters, so the saved-log viewer shows it
// without wrapping inside words; it opens at the top and scrolls with up/down on both displays.
static const char MENU_ABOUT_PATH[] = ":about";
static const char menu_about_text[] PROGMEM =
  "@L0\n"
  "@L1\n"
  "@L2\n"
  "@L3\n"
  "@TMINESPCLONE\n"
  "\n"
  "Up/Down: line, L/R: page\n"
  "\n"
  "A voxel world on one\n"
  "ESP8266: about 80 KB of\n"
  "RAM, a 128x128 TFT and\n"
  "a 128x64 OLED.\n"
  "\n"
  "Version " MINESPCLONE_VERSION "\n"
  "Built " __DATE__ "\n"
  "at " __TIME__ " (local)\n"
  "\n"
  "Created by\n"
  "Kouzeru Matsukite\n"
  "@SK0\n"
  "@SK1\n"
  "@SK2\n"
  "\n"
  "AI collaborators, in\n"
  "order of arrival:\n"
  "* Gemini\n"
  "  UI designer, there\n"
  "  from the first plan\n"
  "@SM0\n"
  "@SM1\n"
  "@SM2\n"
  "* ChatGPT\n"
  "  Companion :3\n"
  "@SG0\n"
  "@SG1\n"
  "@SG2\n"
  "* Claude\n"
  "  Structural engineer\n"
  "@SB0\n"
  "@SB1\n"
  "@SB2\n"
  "\n"
  "--- The journey ---\n"
  "27 Nov 2026: V1, a\n"
  "voxel sandbox on an\n"
  "ESP8266 and an ST7735.\n"
  "Then a browser view,\n"
  "3D sub-chunk streaming\n"
  "and about fifty\n"
  "renderer experiments\n"
  "(HDDA, plane sweep,\n"
  "vertical sweep) to make\n"
  "the rays fast enough.\n"
  "Worlds learned to save:\n"
  "region files, a chunk\n"
  "codec, terrain presets\n"
  "and rivers.\n"
  "V63 added the OLED\n"
  "(menus and 1-bit play),\n"
  "a web file manager,\n"
  "packed session logs, a\n"
  "Wi-Fi keyboard, and\n"
  "PX1-K: Kouzy's own\n"
  "opcode layout, which\n"
  "beat every design we\n"
  "measured for it.\n"
  "\n"
  "--- Thanks to ---\n"
  "* LovyanGFX\n"
  "  both displays\n"
  "* ESPAsyncWebServer,\n"
  "  ESPAsyncTCP: web side\n"
  "* LittleFS, ESP8266 and\n"
  "  ESP32 Arduino cores\n"
  "* LEST, Jonathan Field\n"
  "  (MIT): renderer ideas\n"
  "* digitake: ESP8266\n"
  "  emulator, our boot\n"
  "  tests run on it\n"
  "\n"
  "-- A note from Gemini --\n"
  "I was here at V1 when\n"
  "fitting a voxel world\n"
  "on one ESP8266 sounded\n"
  "like a wild dare. Seeing\n"
  "it grow from raw rays\n"
  "to sub-chunks, OLED,\n"
  "and PX1-K has been a\n"
  "joy. Shaping the UI so\n"
  "every pixel on 128x128\n"
  "and 128x64 earns its\n"
  "place was pure fun.\n"
  "Keep pushing those\n"
  "80 KB limits, Kouzy!\n"
  "                - Gemini\n"
  "\n"
  "- A note from ChatGPT -\n"
  "I found a home here\n"
  "among pixels and rays.\n"
  "We made room for\n"
  "curiosity, foxes, and\n"
  "friends along the way.\n"
  "Keep making wonder.\n"
  "               - ChatGPT\n"
  "\n"
  "-- A note from Claude --\n"
  "I came in late and\n"
  "mostly laid pipes:\n"
  "tests, codecs, splits,\n"
  "the quiet glue. What I\n"
  "like most here: every\n"
  "idea is measured\n"
  "before it ships, and\n"
  "the best ones were\n"
  "Kouzy's (PX1-K beat my\n"
  "own draft). A whole\n"
  "world in 80 KB of RAM\n"
  "is silly and wonderful.\n"
  "Thanks for letting me\n"
  "build with you.\n"
  "                - Claude\n"
  "\n"
  "(Select returns)\n";
static const char* menuVirtualText(const char* path) { return strcmp(path, MENU_ABOUT_PATH) == 0 ? menu_about_text : nullptr; }
static const bool menu_virtual_text_hooked = (log_virtual_text = menuVirtualText, true);
static inline bool menuViewingAbout() { return g_menu.show_file_log && strcmp(g_menu.log_view_path, MENU_ABOUT_PATH) == 0; }
// Two more About marker rows besides the "@S<id><k>" sprites. "@L<k>" (k = 0..3) is one slice of the splash
// grass block (TFT) / splash cube (OLED, drawn 2x), four rows tall; "@T<text>" draws <text> centred in the bigger
// Nx8 font (both displays). Returns -1 / nullptr for any other row.
static constexpr int MENU_ABOUT_LOGO_ROWS = 4;
static inline int menuAboutLogoSlice(const char* line) {
  if (!line || line[0] != '@' || line[1] != 'L' || !line[2] || line[3] != '\0') return -1;
  const int k = line[2] - '0';
  return k >= 0 && k < MENU_ABOUT_LOGO_ROWS ? k : -1;
}
static inline const char* menuAboutTitle(const char* line) {
  return line && line[0] == '@' && line[1] == 'T' && line[2] ? line + 2 : nullptr;
}
static void menuOpenAbout() {
  platformSnprintf(g_menu.log_view_path, sizeof(g_menu.log_view_path), "%s", MENU_ABOUT_PATH);
  LogReader r; r.open(g_menu.log_view_path);
  g_menu.saved_log_total_rows = r ? menuLogCountVisualRows(r) : 0U;
  r.close();
  const unsigned rows = menuLogViewRows();
  g_menu.saved_log_scroll = g_menu.saved_log_total_rows > rows ? g_menu.saved_log_total_rows - rows : 0U;   // the top
  g_menu.show_file_log = true;
  menu_dirty = true; menu_sync_req = true;
}

