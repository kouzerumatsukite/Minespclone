---
title: Render Lab panels sized from their contents
summary: Render Lab measures each panel's minimum width from its controls; stacking and the splitter limits follow those widths instead of fixed 520/560/820/1100 px numbers. New renderlab_pane_min_test.js; not yet checked in a real browser.
---
Each Render Lab panel (serial console, viewport, Ray inspector, Chunk inspector) now has a minimum
width taken from its contents: the widest part that cannot wrap or shrink, such as the Ray trace
select or a range slider with its own `min-width`. The split layout script lays the panel out at
zero width for a moment, reads its overflow width (`scrollWidth`) and adds the right padding and
borders. Nested container queries apply during that measurement, and scroll areas such as the
console log do not count.

Those numbers replace the fixed widths from V64bd:

- **Stacking:** the two groups go onto separate rows when the page is narrower than both groups'
  panels side by side (sum of the measured minimums plus splitters). A group then stacks its own two
  panels only when its row is narrower than those two panels need. `#playLayout` and each group get
  `data-stacked="1"`; the `playRoot` 1100/820/560 px and `rlBranch` 520 px container queries for the
  split layout are removed (the `playRoot` container itself stays for the play toolbar).
- **Minimum widths:** while a panel shares a row it gets `min-width` from its measurement
  (`--rl-min`), and a group sharing the row with the other group gets the sum of its panels. A
  window resize with a lopsided saved ratio squeezes the other side instead of letting controls
  spill. A panel alone on its row keeps the full width with no minimum, as before.
- **Splitter limits:** each splitter stops where the panel or group on either side would drop under
  its measured minimum, still inside 15 % to 85 %. This covers the left and right splitters too, not
  only the middle one. The undo of any move that would still wrap a pair stays as a safety net.
- **When it re-measures:** when a panel is shown or hidden, when fonts finish loading, and 150 ms
  after content inside a panel changes (a `MutationObserver`; console log lines are ignored).
  Window resizes, UI scale and splitter drags only re-check stacking against the stored numbers.
  Layout writes are skipped when the value is unchanged.

A single panel in a group now also gets the stacked styling (static position, shorter console) once
the groups are stacked, so the console no longer stays a full window tall in a one-column layout.

Touch dragging and the once-per-frame inspector redraw during drags are unchanged.

## Validation
- JavaScript: `tests/javascript/renderlab_pane_min_test.js` (new) runs the page's split layout code
  against fake elements: measured minimums, style restored after measuring, groups stacking before
  panels, a panel growing a wider control moving the stacking point, hidden panels, splitter limits,
  and no writes on unchanged passes.
- Every other JavaScript test file passes with a freshly built `engine.wasm`, except
  `sim_look_controls_test.js`, which needs the Emscripten-built `web/sim.js` that this sandbox could
  not build (unrelated to this change).
- Not checked in a real browser: no browser was available in the sandbox, so the exact measured
  widths and the stacking points on screen are untested.
- No engine or firmware changes.
