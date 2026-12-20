---
title: Group the Device Simulator toolbar
summary: Put Back to Menu before the Look switch, then Touch, and separate the device and screen settings. Replace the fixed zoom buttons with minus, Fit, and plus.
---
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
