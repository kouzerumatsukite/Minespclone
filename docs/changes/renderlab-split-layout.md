---
title: Render Lab split panels and zoom buttons
summary: Render Lab lays the console, viewport, Ray inspector and Chunk inspector out as two resizable groups with three drag splitters, and the Screen size slider becomes zoom buttons (1×..8× and Fit). Web page only; JavaScript tests pass with the existing WASM.
---
Render Lab's play area is now two groups side by side: serial console and viewport on the left,
Ray inspector and Chunk inspector on the right. Three splitters set the widths (left pair, the two
groups, right pair) by pointer drag or the arrow keys, kept between 15 % and 85 % and saved in
`localStorage` (`minespclone:renderlab:splits`). A group with one visible panel hides its splitter,
and an empty group hides itself. A splitter only drags while the panels on its two sides sit
in the same row; when they wrap onto separate rows it turns invisible and ignores pointer and keys.
A drag never causes that wrap: the middle splitter stops where a group with two visible panels
would drop under 520 px (where the group stacks its panels), and any move that would still wrap a
pair is undone. While a splitter moves, the inspectors redraw at most once per animation frame. Container queries stack the panels when the page gets narrow.

The Screen size slider and number box are replaced by Zoom buttons: −, the current factor, and +.
The viewport is shown at a whole multiple of 128 px (1× to 8×, default 2×), or Fit to the panel
width when the factor button is pressed. The choice is saved in `localStorage`
(`minespclone:renderlab:zoom`). Saved scenes no longer restore a screen size; older scenes that carry
`screenSize` still load.

The old console splitter, console wrap check and sticky-viewport `ResizeObserver` are removed.
Layout from a patch the owner supplied; the nav-bar part of that patch was left out because main
already links the emulator page.

## Validation
- JavaScript: `bash tests/javascript/run.sh origin/main`, 48 of 48 test files pass with the committed `engine.wasm` (no WASM rebuild needed).
- Inline scripts in `web/renderlab.html` pass `node --check`.
- Not yet looked at in a real browser.
- No engine or firmware changes.
