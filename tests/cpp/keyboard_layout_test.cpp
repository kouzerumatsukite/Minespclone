// Wi-Fi keyboard (V63bv spatial navigation, V63bw one layout table for both displays): navigation, reachability,
// and that what each display draws is the table and what the handler does. Build and run from the project root:
//   g++ -std=gnu++17 -w -O1 -Itests/ui/mock -I. tests/cpp/keyboard_layout_test.cpp -o /tmp/keyboard_layout -lm && /tmp/keyboard_layout
#define ESP8266 1
#define ARDUINO_ARCH_ESP8266 1
#include "../ui/mock/Arduino.h"
#include "../../firmware/minespclone/src/app/device_platform.h"
#include "../../firmware/minespclone/src/core/engine.h"
#include "../../firmware/minespclone/src/app/device_session.h"
#include "../../firmware/minespclone/src/ui/device_ui.h"
#include <cstdio>
#include <string>
#include <vector>

static int fails = 0;
#define CHECK(c) do { if (!(c)) { ++fails; std::printf("FAIL line %d: %s\n", __LINE__, #c); } } while (0)

struct Display { const char* name; const kb::Lines& lines; };
static const Display DISPLAYS[2] = {{"TFT", kb::TFT_LINES}, {"OLED", kb::OLED_LINES}};
static const char* const PAGE_NAME[3] = {"abc", "123", "SYM"};
static void setPage(int p) {
  g_wifi_ui.keyboard_upper = g_wifi_ui.keyboard_lock = false;
  g_wifi_ui.keyboard_numbers = p == kb::PAGE_NUM; g_wifi_ui.keyboard_symbols = p == kb::PAGE_SYM;
}
static std::string keyName(int i) {
  if (i < 0) return "none";
  const kb::Key k = kb::keyAt((uint8_t)i);
  static const char* const kinds[] = {"char", "SHIFT", "BKSP", "MODE", "SPACE", "BACK", "DONE", "SHOW", "LEFT", "RIGHT", "del", "HOME", "END", "CLR"};
  if (k.kind == kb::CHAR) { const char c = kb::charOf(k, kb::page(g_wifi_ui.keyboard_numbers, g_wifi_ui.keyboard_symbols), false); return std::string("'") + (c ? c : '?') + "'"; }
  return kinds[k.kind];
}
static bool move(const Display& d, uint8_t& sel, char dir) {
  const int dx = dir == 'L' ? -1 : dir == 'R' ? 1 : 0, dy = dir == 'U' ? -1 : dir == 'D' ? 1 : 0;
  return kb::navigate(d.lines, kb::page(g_wifi_ui.keyboard_numbers, g_wifi_ui.keyboard_symbols), sel, dx, dy);
}
static void expectMove(const Display& d, int from, char dir, int to) {
  uint8_t sel = (uint8_t)from; const bool moved = move(d, sel, dir);
  const bool ok = to < 0 ? !moved : (moved && sel == to);
  if (!ok) std::printf("  %s %s %c -> %s, expected %s\n", d.name, keyName(from).c_str(), dir, moved ? keyName(sel).c_str() : "stay", keyName(to).c_str());
  CHECK(ok);
}
static int ch(char c) {   // key index of a character on the abc / 123 pages
  for (int p = 0; p < 2; ++p) for (uint8_t i = 0; i < kb::KEY_COUNT; ++i) if (kb::charOf(kb::keyAt(i), (uint8_t)p, false) == c) return i;
  return -1;
}

// TFT drawing capture.
struct Fill { int x, y, w, h; uint16_t c; };
struct Text { std::string s; int x, y; };
static std::vector<Fill> fills; static std::vector<Text> texts;
static void cClear(void*, uint16_t) {}
static void cFill(void*, int x, int y, int w, int h, uint16_t c) { fills.push_back({x, y, w, h, c}); }
static void cRect(void*, int, int, int, int, uint16_t) {}
static void cLine(void*, int, int, int, uint16_t) {}
static void cText(void*, const char* s, int x, int y, uint16_t, uint16_t, bool) { texts.push_back({s, x, y}); }
static int cWidth(void*, const char* s, bool) { return 6 * (int)strlen(s); }
static deviceUiKeyboard::Backend rec = {nullptr, cClear, cFill, cRect, cLine, cText, cWidth};
static void renderTft(uint8_t sel) {
  fills.clear(); texts.clear();
  deviceUiKeyboard::State st = {g_wifi_ui.keyboard_upper, g_wifi_ui.keyboard_numbers, g_wifi_ui.keyboard_symbols, g_wifi_ui.password_visible, sel, "Net", "", g_wifi_ui.keyboard_lock};
  deviceUiKeyboard::render(rec, st);
}
static std::string tftLabel(const kb::Key& k) {
  const int y = kb::TFT_LINES.y[k.line], h = kb::TFT_LINES.h[k.line];
  for (const Text& t : texts) if (t.x >= k.x && t.x < k.x + k.w && t.y >= y && t.y < y + h) return t.s;
  return "";
}
static void renderOled(uint8_t sel, uint8_t out[64][128]) {
  deviceOledScreens::KeyboardView kv{g_wifi_ui.keyboard_upper, g_wifi_ui.keyboard_numbers, g_wifi_ui.keyboard_symbols, g_wifi_ui.password_visible, sel, "Net", "", g_wifi_ui.keyboard_lock};
  deviceOledScreens::renderKeyboard(oled_menu_canvas, kv);
  for (int y = 0; y < 64; ++y) for (int x = 0; x < 128; ++x) out[y][x] = oled_menu_canvas.pixel(x, y);
}

int main() {
  ensureOledMenuCanvas();
  app_state = STATE_MENU_WIFI; g_wifi_session.ui_page = 2;
  const Display& T = DISPLAYS[0]; const Display& O = DISPLAYS[1];
  const int SHOW = kb::find(kb::SHOW), DEL = kb::find(kb::BKSP), SHIFT = kb::find(kb::SHIFT), MODE = kb::find(kb::MODE);
  const int SPACE = kb::find(kb::SPACE), BACK = kb::find(kb::BACK), DONE = kb::find(kb::DONE);
  const int LEFT = kb::find(kb::LEFT), RIGHT = kb::find(kb::RIGHT), FDEL = kb::find(kb::FDEL);
  const int HOME = kb::find(kb::HOME), END = kb::find(kb::END), CLR = kb::find(kb::CLR);
  CHECK(LEFT >= 0 && RIGHT >= 0 && FDEL >= 0 && HOME >= 0 && END >= 0 && CLR >= 0);
  CHECK(kb::KEY_COUNT == 39 && SHOW >= 0 && DEL >= 0 && SHIFT >= 0 && MODE >= 0 && SPACE >= 0 && BACK >= 0 && DONE >= 0);
  CHECK(kb::keyAt(0).kind == kb::CHAR && ch('q') == 0);   // default selection is q

  // 1. Directions, on both displays (same table, different line heights).
  setPage(kb::PAGE_ABC);
  for (const Display& d : DISPLAYS) {
    expectMove(d, ch('l'), 'D', DEL);
    expectMove(d, ch('m'), 'R', DEL);
    expectMove(d, DONE, 'U', DEL);
    expectMove(d, ch('q'), 'U', SHOW);
    expectMove(d, ch('p'), 'R', -1);       // end of row: stay
    expectMove(d, ch('l'), 'R', -1);       // does not drop to DEL
    expectMove(d, ch('t'), 'D', ch('g'));  // f and g equally close: keep the column
    expectMove(d, ch('g'), 'U', ch('t'));
    expectMove(d, SHIFT, 'D', MODE);
    expectMove(d, ch('v'), 'D', SPACE);
    expectMove(d, SPACE, 'R', BACK);
    expectMove(d, SHOW, 'D', ch('o'));
    expectMove(d, ch('a'), 'L', -1);
  }
  setPage(kb::PAGE_SYM);
  for (const Display& d : DISPLAYS) {
    expectMove(d, kb::findChar(1, 0), 'D', SHIFT);              // ^ down -> shift
    expectMove(d, kb::findChar(1, 2), 'D', HOME);               // { down -> |<-
    expectMove(d, kb::findChar(1, 5), 'U', kb::findChar(0, 5)); // ~ up: tie between two, keeps the column
    expectMove(d, SHIFT, 'R', HOME);
    expectMove(d, HOME, 'R', LEFT);
    expectMove(d, LEFT, 'R', RIGHT);
    expectMove(d, RIGHT, 'R', END);
    expectMove(d, END, 'R', DEL);
    expectMove(d, kb::findChar(1, 5), 'R', CLR);                // ~ right -> CLR
    expectMove(d, CLR, 'R', FDEL);
    expectMove(d, CLR, 'D', END);                               // CLR above ->|
    expectMove(d, FDEL, 'D', DEL);                              // del is right above backspace
    expectMove(d, DEL, 'U', FDEL);
    expectMove(d, END, 'U', CLR);                               // ->| up -> CLR (nearest x)
    expectMove(d, HOME, 'D', MODE);
    expectMove(d, LEFT, 'D', SPACE);
  }
  setPage(kb::PAGE_ABC);
  for (const Display& d : DISPLAYS) expectMove(d, ch('z'), 'L', SHIFT);   // cursor keys are not on abc

  // 2. Every shown key reachable from shift, no hidden key ever selected; both displays, every page.
  for (const Display& d : DISPLAYS) for (int p = 0; p < 3; ++p) {
    setPage(p);
    std::vector<int> seen(kb::KEY_COUNT, 0), stack{SHIFT}; seen[SHIFT] = 1; int hidden = 0;
    while (!stack.empty()) {
      const int i = stack.back(); stack.pop_back();
      for (char dir : {'U', 'D', 'L', 'R'}) {
        uint8_t sel = (uint8_t)i;
        if (!move(d, sel, dir)) continue;
        if (!kb::present(kb::keyAt(sel), (uint8_t)p)) ++hidden;
        if (!seen[sel]) { seen[sel] = 1; stack.push_back(sel); }
      }
    }
    int shown = 0, reached = 0;
    for (uint8_t i = 0; i < kb::KEY_COUNT; ++i) if (kb::present(kb::keyAt(i), (uint8_t)p)) { ++shown; reached += seen[i]; }
    std::printf("[KB] %-4s %s: %d/%d keys reachable, hidden selected %d\n", d.name, PAGE_NAME[p], reached, shown, hidden);
    CHECK(reached == shown); CHECK(hidden == 0);
  }

  // 2b. Navigation depends only on x and line order, so TFT and OLED move identically.
  {
    int diff = 0;
    for (int p = 0; p < 3; ++p) { setPage(p);
      for (uint8_t i = 0; i < kb::KEY_COUNT; ++i) for (char dir : {'U', 'D', 'L', 'R'}) {
        uint8_t a = i, b = i; const bool ma = move(T, a, dir), mb = move(O, b, dir);
        if (ma != mb || a != b) ++diff; } }
    std::printf("[KB] TFT and OLED navigation identical: %s\n", diff ? "NO" : "yes");
    CHECK(diff == 0);
  }

  // 3. Drawing = table. TFT: the highlight is the key's rectangle and the label is the key's text.
  //    OLED: the highlight changes pixels only inside the key's rectangle and fills most of it.
  static uint8_t base[64][128], img[64][128];
  for (int p = 0; p < 3; ++p) {
    setPage(p); int bad = 0;
    renderOled(0xFF, base);
    for (uint8_t i = 0; i < kb::KEY_COUNT; ++i) {
      const kb::Key k = kb::keyAt(i); if (!kb::present(k, (uint8_t)p)) continue;
      renderTft(i);
      bool hit = false;
      for (const Fill& f : fills) if (f.c == deviceUiKeyboard::SELECT) { hit = f.x == k.x && f.y == kb::TFT_LINES.y[k.line] && f.w == k.w && f.h == kb::TFT_LINES.h[k.line]; break; }
      if (!hit) { ++bad; std::printf("  TFT %s %s: highlight not at the table rectangle\n", PAGE_NAME[p], keyName(i).c_str()); }
      if (k.kind != kb::SHIFT && !kb::hasIcon(k.kind) && tftLabel(k).empty()) { ++bad; std::printf("  TFT %s %s: no label\n", PAGE_NAME[p], keyName(i).c_str()); }
      renderOled(i, img);
      const int y0 = kb::OLED_LINES.y[k.line], y1 = y0 + kb::OLED_LINES.h[k.line];
      int inside = 0, outside = 0;
      for (int y = 16; y < 64; ++y) for (int x = 0; x < 128; ++x) if (img[y][x] != base[y][x]) {
        if (x >= k.x && x < k.x + k.w && y >= y0 && y < y1) ++inside; else ++outside; }
      if (outside || inside < k.w * (y1 - y0) / 3) { ++bad; std::printf("  OLED %s %s: %d px changed inside, %d outside\n", PAGE_NAME[p], keyName(i).c_str(), inside, outside); }
    }
    CHECK(bad == 0);
  }
  // Keys of one line that share a page never overlap, and every key fits the 128 px width.
  for (uint8_t i = 0; i < kb::KEY_COUNT; ++i) {
    const kb::Key a = kb::keyAt(i); CHECK(a.x + a.w <= 128); CHECK(a.pages != 0);
    for (uint8_t j = i + 1; j < kb::KEY_COUNT; ++j) { const kb::Key b = kb::keyAt(j);
      if (a.line == b.line && (a.pages & b.pages)) CHECK(a.x + a.w <= b.x || b.x + b.w <= a.x); }
  }
  // SYM line 3: the four cursor keys 1 px apart, 3 px from shift and from backspace (owner's spacing, V63cc).
  {
    const kb::Key sh = kb::keyAt((uint8_t)SHIFT), h = kb::keyAt((uint8_t)HOME), l = kb::keyAt((uint8_t)LEFT), r = kb::keyAt((uint8_t)RIGHT),
                  e = kb::keyAt((uint8_t)END), bs = kb::keyAt((uint8_t)DEL), cl = kb::keyAt((uint8_t)CLR);
    CHECK(h.x - (sh.x + sh.w) == 3 && l.x - (h.x + h.w) == 1 && r.x - (l.x + l.w) == 1 && e.x - (r.x + r.w) == 1 && bs.x - (e.x + e.w) == 3);
    CHECK(cl.x == e.x && cl.w == e.w);   // CLR sits right above ->|
  }
  // Every printable ASCII character can be typed, once (SPACE key for ' ').
  {
    int count[128] = {};
    for (int p = 0; p < 3; ++p) for (uint8_t i = 0; i < kb::KEY_COUNT; ++i) { const char c = kb::charOf(kb::keyAt(i), (uint8_t)p, false); if (c) ++count[(int)c]; }
    for (int c = 'a'; c <= 'z'; ++c) ++count[c - 'a' + 'A'];   // capitals via shift
    int missing = 0, dup = 0;
    for (int c = 33; c < 127; ++c) { if (!count[c]) { ++missing; std::printf("  '%c' cannot be typed\n", c); } if (count[c] > 1) ++dup; }
    std::printf("[KB] printable ASCII: %d missing, %d typed from two keys\n", missing, dup);
    CHECK(missing == 0 && dup == 0);
  }

  // 4. Every character key types what the TFT draws on it; action keys act as labelled.
  for (int p = 0; p < 3; ++p) {
    int bad = 0;
    for (uint8_t i = 0; i < kb::KEY_COUNT; ++i) {
      setPage(p); const kb::Key k = kb::keyAt(i);
      if (k.kind != kb::CHAR || !kb::present(k, (uint8_t)p)) continue;
      renderTft(i); const std::string label = tftLabel(k);
      g_wifi_session.password_input[0] = 0; g_wifi_ui.keyboard_key = i; wifiManagerKeyboardAction();
      if (label != g_wifi_session.password_input) { ++bad; std::printf("  %s %s shows \"%s\" types \"%s\"\n", PAGE_NAME[p], keyName(i).c_str(), label.c_str(), g_wifi_session.password_input); }
    }
    std::printf("[KB] %s: labels match typed characters: %s\n", PAGE_NAME[p], bad ? "NO" : "yes");
    CHECK(bad == 0);
  }
  {
    setPage(kb::PAGE_ABC); strcpy(g_wifi_session.password_input, "ab"); g_wifi_ui.password_cursor = 2;
    auto press = [](int i) { g_wifi_ui.keyboard_key = (uint8_t)i; wifiManagerKeyboardAction(); };
    renderTft(DEL); CHECK(tftLabel(kb::keyAt(DEL)).empty());   // backspace is an icon
    press(DEL); CHECK(strcmp(g_wifi_session.password_input, "a") == 0);
    const bool vis = g_wifi_ui.password_visible; press(SHOW); CHECK(g_wifi_ui.password_visible != vis); press(SHOW);
    renderTft(MODE); CHECK(tftLabel(kb::keyAt(MODE)) == "?123");
    press(MODE); CHECK(g_wifi_ui.keyboard_numbers);
    renderTft(MODE); CHECK(tftLabel(kb::keyAt(MODE)) == "abc");
    press(MODE); CHECK(!g_wifi_ui.keyboard_numbers);
    press(SHIFT); press(ch('q')); CHECK(strcmp(g_wifi_session.password_input, "aQ") == 0);   // one-shot shift
    press(ch('q')); CHECK(strcmp(g_wifi_session.password_input, "aQq") == 0);
    press(SPACE); CHECK(strcmp(g_wifi_session.password_input, "aQq ") == 0);
    renderTft(BACK); CHECK(tftLabel(kb::keyAt(BACK)) == "BACK");
    press(BACK); CHECK(g_wifi_session.ui_page == 1 && g_wifi_session.password_input[0] == 0 && g_wifi_ui.keyboard_key == 0);
    g_wifi_session.ui_page = 2;
  }
  // 5. The shift icon differs for off / on / locked on both displays.
  {
    setPage(kb::PAGE_ABC); std::vector<std::string> sig;
    for (int s = 0; s < 3; ++s) {
      g_wifi_ui.keyboard_upper = s >= 1; g_wifi_ui.keyboard_lock = s == 2;
      renderTft(0xFF); std::string t;
      const kb::Key k = kb::keyAt(SHIFT);
      for (const Fill& f : fills) if (f.h == 1 && f.x >= k.x && f.x < k.x + k.w) t += std::to_string(f.x) + "," + std::to_string(f.y) + "," + std::to_string(f.w) + "," + std::to_string(f.c) + ";";
      renderOled(0xFF, img); for (int y = kb::OLED_LINES.y[3]; y < kb::OLED_LINES.y[3] + 9; ++y) for (int x = k.x; x < k.x + k.w; ++x) t += char('0' + img[y][x]);
      sig.push_back(t);
    }
    CHECK(sig[0] != sig[1] && sig[1] != sig[2] && sig[0] != sig[2]);
    g_wifi_ui.keyboard_upper = g_wifi_ui.keyboard_lock = false;
  }
  // 6. Page switch from a key that is not on the new page: the nearest key on the same line.
  {
    setPage(kb::PAGE_ABC); g_wifi_ui.keyboard_key = (uint8_t)ch('p');
    setPage(kb::PAGE_SYM); wifiKeyboardSnap(); CHECK(g_wifi_ui.keyboard_key == ch('p'));            // SYM row 0 is full now
    setPage(kb::PAGE_ABC); g_wifi_ui.keyboard_key = (uint8_t)ch('l');
    setPage(kb::PAGE_SYM); wifiKeyboardSnap(); CHECK(g_wifi_ui.keyboard_key == FDEL);                // l -> del (same place)
    setPage(kb::PAGE_ABC); g_wifi_ui.keyboard_key = (uint8_t)ch('k');
    setPage(kb::PAGE_SYM); wifiKeyboardSnap(); CHECK(g_wifi_ui.keyboard_key == CLR);                 // k -> CLR
    setPage(kb::PAGE_ABC); g_wifi_ui.keyboard_key = (uint8_t)ch('v');
    setPage(kb::PAGE_SYM); wifiKeyboardSnap(); CHECK(g_wifi_ui.keyboard_key == LEFT);                // v: <- and -> equally near, tie goes left
    g_wifi_ui.keyboard_key = (uint8_t)LEFT; setPage(kb::PAGE_ABC); wifiKeyboardSnap(); CHECK(g_wifi_ui.keyboard_key == ch('c'));
    g_wifi_ui.keyboard_key = (uint8_t)FDEL; setPage(kb::PAGE_NUM); wifiKeyboardSnap(); CHECK(g_wifi_ui.keyboard_key == ch(')'));
  }
  // 7. Cursor editing: <- -> move, typing inserts, backspace deletes before, del after; the caret follows.
  {
    setPage(kb::PAGE_ABC); g_wifi_session.password_input[0] = 0; g_wifi_ui.password_cursor = 0;
    auto press = [](int i) { g_wifi_ui.keyboard_key = (uint8_t)i; wifiManagerKeyboardAction(); };
    press(ch('a')); press(ch('b')); press(ch('c'));                CHECK(!strcmp(g_wifi_session.password_input, "abc") && g_wifi_ui.password_cursor == 3);
    press(LEFT); press(LEFT);                                     CHECK(g_wifi_ui.password_cursor == 1);
    press(ch('x'));                                               CHECK(!strcmp(g_wifi_session.password_input, "axbc") && g_wifi_ui.password_cursor == 2);
    press(DEL);                                                   CHECK(!strcmp(g_wifi_session.password_input, "abc") && g_wifi_ui.password_cursor == 1);
    press(FDEL);                                                  CHECK(!strcmp(g_wifi_session.password_input, "ac") && g_wifi_ui.password_cursor == 1);
    press(RIGHT); press(RIGHT);                                   CHECK(g_wifi_ui.password_cursor == 2);
    press(FDEL);                                                  CHECK(!strcmp(g_wifi_session.password_input, "ac"));   // nothing after
    press(LEFT); press(LEFT); press(LEFT); press(DEL);            CHECK(g_wifi_ui.password_cursor == 0 && !strcmp(g_wifi_session.password_input, "ac"));
    press(SPACE);                                                 CHECK(!strcmp(g_wifi_session.password_input, " ac") && g_wifi_ui.password_cursor == 1);
    press(END);                                                   CHECK(g_wifi_ui.password_cursor == 3);
    press(ch('d'));                                               CHECK(!strcmp(g_wifi_session.password_input, " acd") && g_wifi_ui.password_cursor == 4);
    press(HOME);                                                  CHECK(g_wifi_ui.password_cursor == 0);
    press(FDEL);                                                  CHECK(!strcmp(g_wifi_session.password_input, "acd") && g_wifi_ui.password_cursor == 0);
    press(HOME);                                                  CHECK(g_wifi_ui.password_cursor == 0);   // already there
    strcpy(g_wifi_session.password_input, " ac"); g_wifi_ui.password_cursor = 1;
    strcpy(g_wifi_session.password_input, "zz"); g_wifi_ui.password_cursor = 9; press(DEL);   // cleared elsewhere: cursor clamps
    CHECK(!strcmp(g_wifi_session.password_input, "z") && g_wifi_ui.password_cursor == 1);
    // TFT caret: white, in the gap before the character at the cursor (test font: 6 px per character); text not split.
    g_wifi_ui.password_visible = true; strcpy(g_wifi_session.password_input, "abcdef"); g_wifi_ui.password_cursor = 2;
    deviceUiKeyboard::State st = {false, false, false, true, 0xFF, "Net", g_wifi_session.password_input, false, g_wifi_ui.password_cursor};
    fills.clear(); texts.clear(); deviceUiKeyboard::render(rec, st);
    bool caret = false; for (const Fill& f : fills) if (f.w == 1 && f.h == 9 && f.x == 7 + 12 - 1 && f.c == deviceUiKeyboard::WHITE) caret = true;
    CHECK(caret);
    { int texts33 = 0; for (const Text& t : texts) if (t.y == 33 && t.x < kb::keyAt((uint8_t)SHOW).x) ++texts33; CHECK(texts33 == 1); }   // characters stay in place
    st.caretOn = false; fills.clear(); texts.clear(); deviceUiKeyboard::render(rec, st);
    bool caretOff = true; for (const Fill& f : fills) if (f.w == 1 && f.h == 9 && f.c == deviceUiKeyboard::WHITE) caretOff = false;
    CHECK(caretOff);
    st.caretOn = true;
    // Long password, cursor at the start: the start is shown; cursor at the end: the tail is shown.
    strcpy(g_wifi_session.password_input, "0123456789abcdefghijklmnop"); st.password = g_wifi_session.password_input;
    st.cursor = 0; fills.clear(); texts.clear(); deviceUiKeyboard::render(rec, st);
    bool head = false; for (const Text& t : texts) if (t.y == 33 && t.s.rfind("0123", 0) == 0) head = true;
    st.cursor = 26; fills.clear(); texts.clear(); deviceUiKeyboard::render(rec, st);
    bool tail = false; for (const Text& t : texts) if (t.y == 33 && t.s.size() > 3 && t.s.compare(t.s.size() - 3, 3, "nop") == 0) tail = true;
    CHECK(head && tail);
    // OLED: the caret column moves with the cursor.
    deviceOledScreens::KeyboardView kv{false, false, false, true, 0xFF, "Net", "abcdef", false, 0};
    deviceOledScreens::renderKeyboard(oled_menu_canvas, kv); for (int y = 0; y < 64; ++y) for (int x = 0; x < 128; ++x) base[y][x] = oled_menu_canvas.pixel(x, y);
    kv.cursor = 6; deviceOledScreens::renderKeyboard(oled_menu_canvas, kv);
    int changed = 0; for (int y = 16; y < 26; ++y) for (int x = 0; x < 128; ++x) changed += oled_menu_canvas.pixel(x, y) != base[y][x];
    CHECK(changed >= 10);
    // OLED caret: 9 px tall, starting 2 px above the text (rows 16..24), and absent in the off phase.
    kv.cursor = 3; deviceOledScreens::renderKeyboard(oled_menu_canvas, kv);
    const int cxo = 1 + OledMenuCanvas::textWidth("abc", 3);
    int col = 0; for (int y = 16; y < 26; ++y) col += oled_menu_canvas.pixel(cxo, y);
    CHECK(col == 9 && oled_menu_canvas.pixel(cxo, 16) && oled_menu_canvas.pixel(cxo, 24));
    kv.caretOn = false; deviceOledScreens::renderKeyboard(oled_menu_canvas, kv);
    col = 0; for (int y = 16; y < 26; ++y) col += oled_menu_canvas.pixel(cxo, y);
    CHECK(col == 0);   // the caret column is a gap: nothing of the text is there
    g_wifi_ui.password_visible = false;
  }
  // 9. CLR: the first press arms it ("OK?"), the second clears; another key, a move or 3 s disarm it.
  {
    setPage(kb::PAGE_SYM); g_wifi_session.ui_page = 2; app_state = STATE_MENU_WIFI;
    auto press = [](int i) { g_wifi_ui.keyboard_key = (uint8_t)i; wifiManagerKeyboardAction(); };
    strcpy(g_wifi_session.password_input, "secret"); g_wifi_ui.password_cursor = 6;
    press(CLR); CHECK(g_wifi_ui.clear_armed && !strcmp(g_wifi_session.password_input, "secret"));
    { deviceUiKeyboard::State st = {false, false, true, false, (uint8_t)CLR, "Net", g_wifi_session.password_input, false, 6, true, true};
      fills.clear(); texts.clear(); deviceUiKeyboard::render(rec, st); CHECK(tftLabel(kb::keyAt(CLR)) == "OK?");
      bool red = false; for (const Fill& f : fills) if (f.c == deviceUiKeyboard::DANGER && f.x == kb::keyAt(CLR).x) red = true;
      CHECK(red);
      st.clearArmed = false; fills.clear(); texts.clear(); deviceUiKeyboard::render(rec, st); CHECK(tftLabel(kb::keyAt(CLR)) == "CLR"); }
    press(CLR); CHECK(!g_wifi_ui.clear_armed && g_wifi_session.password_input[0] == 0 && g_wifi_ui.password_cursor == 0);
    strcpy(g_wifi_session.password_input, "secret"); g_wifi_ui.password_cursor = 6;
    press(CLR); press(LEFT); CHECK(!g_wifi_ui.clear_armed); press(CLR); CHECK(g_wifi_ui.clear_armed);   // another key disarms
    press(LEFT); press(CLR); CHECK(!strcmp(g_wifi_session.password_input, "secret"));                  // so this press only arms
    g_wifi_ui.keyboard_key = (uint8_t)CLR; wifiKeyboardNavigate(1, 0); CHECK(!g_wifi_ui.clear_armed);   // moving away disarms
    press(CLR); g_mock_millis += 2999; menu_dirty = false; wifiCaretBlinkTick(); CHECK(g_wifi_ui.clear_armed);
    g_mock_millis += 2; wifiCaretBlinkTick(); CHECK(!g_wifi_ui.clear_armed && menu_dirty);           // 3 s timeout, redrawn
    press(CLR); CHECK(g_wifi_ui.clear_armed);                                                       // after a timeout: arms again
    CHECK(!strcmp(g_wifi_session.password_input, "secret"));
    g_wifi_ui.clear_armed = false;
  }

  // 8. Blink: 500 ms on, 500 ms off; any key press restarts it in the on phase.
  {
    setPage(kb::PAGE_ABC); g_mock_millis = 100000; wifiCaretRestart();
    CHECK(wifiCaretOn(g_mock_millis)); CHECK(wifiCaretOn(g_mock_millis + 499)); CHECK(!wifiCaretOn(g_mock_millis + 500));
    CHECK(!wifiCaretOn(g_mock_millis + 999)); CHECK(wifiCaretOn(g_mock_millis + 1000));
    g_mock_millis += 700; CHECK(!wifiCaretOn(g_mock_millis));
    g_wifi_ui.keyboard_key = (uint8_t)kb::find(kb::LEFT); wifiManagerKeyboardAction();   // any key, even one that changes nothing
    CHECK(wifiCaretOn(g_mock_millis)); CHECK(wifiCaretOn(g_mock_millis + 499));
    // The tick redraws only when the phase changes (TFT: the caret column alone).
    g_wifi_session.ui_page = 2; app_state = STATE_MENU_WIFI; menu_dirty = false; g_wifi_ui.caret_shown = 1;
    lcd.bus_ops = 0; wifiCaretBlinkTick(); CHECK(lcd.bus_ops == 0);                 // still on: nothing drawn
    g_mock_millis += 600; wifiCaretBlinkTick(); CHECK(g_wifi_ui.caret_shown == 0);
    CHECK(lcd.bus_ops > 0 && lcd.bus_ops < 40);                                       // a 1x9 column, not the screen
  }
  // 10. V63ce: Wi-Fi pages redraw only on a page change; log lines and status updates do not repaint them (they
  //     show neither), and on the OLED a log line redraws only while the live log is shown.
  {
    app_state = STATE_MENU_WIFI; g_menu.show_log = false;
    for (int page : {1, 2}) {
      g_wifi_session.ui_page = (uint8_t)page; g_wifi_ui.scan_state = 2;
      menu_dirty = true; lcd.bus_ops = 0; renderMenuScreen(); CHECK(lcd.bus_ops > 0);
      g_mock_millis += 1;   // same caret phase on page 2
      g_wifi_ui.caret_shown = (int8_t)wifiCaretOn(g_mock_millis);
      g_menu.console_dirty = true; g_menu.status_dirty = true; lcd.bus_ops = 0; renderMenuScreen();
      std::printf("[KB] Wi-Fi page %d: TFT calls after a log line + status update: %ld\n", page, lcd.bus_ops);
      CHECK(lcd.bus_ops == 0 && !g_menu.console_dirty && !g_menu.status_dirty);
    }
    const uint8_t savedMode = g_display.mode; g_display.mode = DISPLAY_OLED;
    menu_dirty = false; platformLog("[WIFI] test line\n");
    CHECK(g_menu.console_dirty && !menu_dirty);
    g_menu.show_log = true; platformLog("[WIFI] test line\n"); CHECK(menu_dirty);
    g_menu.show_log = false; menu_dirty = false; g_display.mode = savedMode;
  }
  std::printf(fails ? "[KB] %d failed checks\n" : "[KB] ok\n", fails);
  return fails ? 1 : 0;
}
