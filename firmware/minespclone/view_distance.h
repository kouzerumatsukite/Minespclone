#pragma once
#include <stdint.h>
#define MINESPCLONE_VIEW_PROFILES 1

// Pure profile resolution. Widths are chunks, steps are traversal operations,
// and a zero pool request means Auto. Limits describe the running engine.
enum ViewPreset : uint8_t {
  VIEW_TINY, VIEW_SHORT, VIEW_NORMAL, VIEW_FAR, VIEW_EXTREME, VIEW_CUSTOM, VIEW_COUNT
};
struct ViewValues {
  uint16_t steps;
  uint8_t cols;
  uint16_t pool;
  bool order_view, demand, evict_view;
};
struct ViewSelection {
  ViewPreset preset;
  bool has_custom;
  ViewValues custom;
};
struct ViewCapabilities {
  unsigned max_steps, max_cols, max_pool, heap_slots;
  unsigned saved_cols; // zero for a new world
};
struct ViewResolution {
  ViewValues requested, effective;
  unsigned pool_slots;
  bool steps_limited, cols_limited, pool_limited, saved_window, insufficient;
};
static inline const char* viewPresetName(ViewPreset p) {
  switch (p) {
    case VIEW_TINY: return "Tiny";
    case VIEW_SHORT: return "Short";
    case VIEW_NORMAL: return "Normal";
    case VIEW_FAR: return "Far";
    case VIEW_EXTREME: return "Extreme";
    default: return "Custom";
  }
}
static inline ViewValues viewNamedValues(ViewPreset p) {
  switch (p) {
    case VIEW_TINY: return {32, 5, 0, false, false, false};
    case VIEW_SHORT: return {64, 9, 0, true, true, true};
    case VIEW_NORMAL: return {128, 17, 0, true, true, true};
    case VIEW_FAR: return {256, 33, 0, true, true, true};
    case VIEW_EXTREME: return {512, 63, 0, true, true, true};
    default: return {64, 9, 0, true, true, true};
  }
}
static inline ViewSelection viewFreshSelection() {
  return {VIEW_SHORT, false, viewNamedValues(VIEW_SHORT)};
}
static inline ViewResolution viewResolve(const ViewSelection& selection, ViewCapabilities cap) {
  ViewValues requested = selection.preset == VIEW_CUSTOM && selection.has_custom
      ? selection.custom : viewNamedValues(selection.preset);
  ViewResolution r = {};
  r.requested = r.effective = requested;
  if (r.effective.steps > cap.max_steps) r.effective.steps = (uint16_t)cap.max_steps;
  if (r.effective.cols > cap.max_cols) r.effective.cols = (uint8_t)cap.max_cols;
  if (cap.saved_cols) r.effective.cols = (uint8_t)cap.saved_cols;
  r.steps_limited = r.effective.steps != requested.steps;
  r.cols_limited = r.effective.cols != requested.cols;
  r.saved_window = cap.saved_cols != 0;
  // Four subchunks per column, space for split slots and four edits.
  unsigned window_limit = (unsigned)r.effective.cols * r.effective.cols * 6U + 4U;
  unsigned slots = cap.max_pool < window_limit ? cap.max_pool : window_limit;
  if (requested.pool && slots > requested.pool) slots = requested.pool;
  if (slots > cap.heap_slots) slots = cap.heap_slots;
  r.pool_slots = slots;
  r.pool_limited = slots < (requested.pool ? requested.pool : window_limit);
  r.insufficient = slots < 16;
  return r;
}
static inline void viewSelect(ViewSelection& s, ViewPreset next, const ViewResolution& current) {
  if (next == VIEW_CUSTOM && !s.has_custom) {
    s.custom = current.effective;
    s.has_custom = true;
  }
  s.preset = next;
}
// Preserve legacy values until adjusted, including nonstandard step counts.
static inline uint16_t viewNextSteps(uint16_t current, int direction) {
  const uint16_t choices[] = {32, 64, 128, 256, 512};
  if (direction > 0) {
    for (unsigned i = 0; i < 5; ++i) if (choices[i] > current) return choices[i];
    return choices[0];
  }
  for (int i = 4; i >= 0; --i) if (choices[i] < current) return choices[i];
  return choices[4];
}
