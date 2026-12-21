#include "../../firmware/minespclone/view_distance.h"
#include <cassert>
#include <cstdio>

int main() {
  const ViewCapabilities capable = {1024, 63, 3844, 3844, 0};
  const ViewCapabilities small = {255, 12, 252, 42, 0};
  const unsigned steps[] = {32, 64, 128, 256, 512};
  const unsigned cols[] = {5, 9, 17, 33, 63};
  for (unsigned i = 0; i < 5; ++i) {
    ViewSelection s = viewFreshSelection();
    s.preset = (ViewPreset)i;
    ViewResolution r = viewResolve(s, capable);
    assert(r.effective.steps == steps[i] && r.effective.cols == cols[i]);
    assert(r.effective.order_view == (i != 0));
    r = viewResolve(s, small);
    assert(r.effective.steps <= 255 && r.effective.cols <= 12 && r.pool_slots <= 42);
    assert(r.requested.steps == steps[i] && r.requested.cols == cols[i]);
  }
  ViewSelection s = viewFreshSelection();
  s.preset = VIEW_EXTREME;
  ViewResolution r = viewResolve(s, small);
  viewSelect(s, VIEW_CUSTOM, r);
  assert(s.has_custom && s.custom.steps == 255 && s.custom.cols == 12);
  s.custom = {44, 7, 28, false, true, false};
  viewSelect(s, VIEW_SHORT, viewResolve(s, small));
  viewSelect(s, VIEW_CUSTOM, viewResolve(s, small));
  r = viewResolve(s, capable);
  assert(r.requested.steps == 44 && r.requested.cols == 7 && r.pool_slots == 28);
  assert(viewNextSteps(44, 1) == 64 && viewNextSteps(44, -1) == 32);
  assert(viewNextSteps(512, 1) == 32 && viewNextSteps(32, -1) == 512);
  r = viewResolve(s, {255, 12, 252, 8, 9});
  assert(r.saved_window && r.effective.cols == 9 && r.insufficient && r.pool_slots == 8);
  std::puts("[VIEW] resolver OK");
}
