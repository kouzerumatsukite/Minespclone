#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../../firmware/minespclone/src/oled/device_oled_menu.h"

int main() {
  // --- overflow / scroll argument math ---
  assert(oledMarqueeOverflowPx(0) == 0);
  assert(oledMarqueeOverflowPx(OLED_MARQUEE_VIEW_PX) == 0);
  assert(oledMarqueeOverflowPx(OLED_MARQUEE_VIEW_PX + 7) == 7);
  assert(oledMarqueeScrollPx(0, 50) == OLED_MARQUEE_HOME_PX);           // fits: never moves
  assert(oledMarqueeScrollPx(99, 50) == OLED_MARQUEE_HOME_PX);
  assert(oledMarqueeScrollPx(0, OLED_MARQUEE_VIEW_PX + 20) == OLED_MARQUEE_HOME_PX);
  assert(oledMarqueeScrollPx(20, OLED_MARQUEE_VIEW_PX + 20) == OLED_MARQUEE_HOME_PX + 20);
  assert(oledMarqueeScrollPx(99, OLED_MARQUEE_VIEW_PX + 20) == OLED_MARQUEE_HOME_PX + 20);   // clamps at its own overflow

  // --- state machine ---
  OledMarqueeState s; uint32_t now = 1000;
  oledMarqueeReset(s, now, 0);
  for (int i = 0; i < 100; ++i) { now += 50; assert(!oledMarqueeTick(s, now)); assert(s.t == 0); }   // nothing to scroll
  oledMarqueeReset(s, now, 40);
  const uint32_t t0 = now; int redraws = 0;
  bool sawEnd = false, sawRestart = false;
  for (uint32_t dt = 0; dt <= 6000; dt += 5) {
    now = t0 + dt; const bool r = oledMarqueeTick(s, now); redraws += r;
    if (dt < OLED_MARQUEE_HOLD_START_MS) assert(s.t == 0 && !r);           // initial hold: text readable at its start
    if (s.phase == 2) { sawEnd = true; assert(s.t == 40); }
    if (sawEnd && s.phase == 0) { sawRestart = true; assert(s.t == 0); break; }
  }
  assert(sawEnd && sawRestart);
  assert(redraws >= 2);
  // scroll speed: 1 px per 30 ms
  oledMarqueeReset(s, now, 1000);
  const uint32_t a = now; while (s.phase == 0) { now += 5; oledMarqueeTick(s, now); }
  const uint32_t startScroll = now; int tStart = s.t; now = startScroll + 300; oledMarqueeTick(s, now);
  assert(s.t - tStart == 10); (void)a;
  // a long idle gap catches up without overshoot
  oledMarqueeReset(s, now, 25); now += 5000;
  oledMarqueeTick(s, now); now += 5000; oledMarqueeTick(s, now);
  assert(s.t <= 25);

  // --- two-row split ---
  char r1[96], r2[96];
  oledMenuSplitDescription("Short text.", r1, sizeof r1, r2, sizeof r2);
  assert(!strcmp(r1, "Short text.") && r2[0] == 0);                         // fits one row
  const char* longText = "Maximum resident sub-chunk slots. Auto uses full free heap; manual cap wins.";
  oledMenuSplitDescription(longText, r1, sizeof r1, r2, sizeof r2);
  assert(r1[0] && r2[0]);
  char joined[200]; snprintf(joined, sizeof joined, "%s %s", r1, r2);
  assert(!strcmp(joined, longText));                                         // split loses nothing
  const int w1 = OledMenuCanvas::textWidthSmall(r1), w2 = OledMenuCanvas::textWidthSmall(r2);
  assert(w1 - w2 < 40 && w2 - w1 < 40);                                      // roughly balanced
  oledMenuSplitDescription("Unbreakable_word_without_any_space_that_is_much_longer_than_one_row_of_text_here", r1, sizeof r1, r2, sizeof r2);
  assert(r1[0] && !r2[0]);                                                   // one long word stays on row 1
  oledMenuSplitDescription("", r1, sizeof r1, r2, sizeof r2);
  assert(!r1[0] && !r2[0]);
  oledMenuSplitDescription(nullptr, r1, sizeof r1, r2, sizeof r2);
  assert(!r1[0] && !r2[0]);
  printf("oled marquee state/split tests passed\n");
  return 0;
}
