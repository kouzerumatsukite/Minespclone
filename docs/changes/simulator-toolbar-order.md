---
title: Group the Device Simulator toolbar
summary: Put Back to Menu before the Look switch, then Touch, and separate the device and screen settings.
---
The toolbar has three left-aligned groups: RAM and NoSDK, Display and Zoom,
then Back to Menu, Look (Mouse lock or Drag to look), and Touch. Groups wrap
in that order on narrower screens. The status now only shows display and RAM.

## Validation
- Toolbar order and input regression tests pass with the existing simulator WASM in a simulated DOM.
- Packaged simulator booted in headless Chromium at 320, 375, 784, and 1280 px.
  The toolbar stayed within its bounds, and the Look switch and Touch button worked.
- No engine, WASM, or firmware source changes.
