# V64au — Group the Device Simulator toolbar

**Timestamp:** 2026-12-21 01:25 WITA (UTC+08:00), merge time (assigned by tools/release_bump.py)

The toolbar has three centered groups: RAM and NoSDK, Display and Zoom,
then Back to Menu, Look (Mouse lock or Drag to look), and Touch. Groups wrap
in that order on narrower screens. The display and RAM status appears above the toolbar buttons. Zoom uses minus, Fit, and plus;
minus and plus step through integer scales from 1× to 5×. The middle button displays the current scale and restores Fit
when clicked. Fit follows the available width, and saved zoom settings are kept.
The Controls guide lists M and Backspace for the same menu action; Backspace
still deletes text in the serial console.

## Validation
- Toolbar order and input regression tests pass with the existing simulator WASM in a simulated DOM.
- Packaged simulator booted in headless Chromium at 320, 375, 784, and 1280 px.
  The toolbar stayed within its bounds, and Zoom, Look and Touch worked.
- No engine, WASM, or firmware source changes.
