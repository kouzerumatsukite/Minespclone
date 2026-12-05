# V63k — Remote console visibility and width splitter

## Changes

- Made the remote-controller console toggle visually explicit in the page header (`▤ Console` / `▤ Hide console`).
- Kept the ESP remote console panel hideable without stopping WebSocket log reception.
- Added a draggable vertical splitter on the panel's right edge to resize its width.
- Added keyboard resizing with Left/Right arrows when the splitter has focus.
- Added responsive width bounds and an accessible separator label/value.
- Routed the existing `/` keyboard shortcut through the same console-open helper so the toggle state stays synchronized.

## Validation

- Static source checks confirm the toggle, splitter, pointer handlers, keyboard handler, and shared open/close helper are present.
- Inline controller JavaScript syntax check passed.
- Firmware compilation and physical-device/browser interaction remain pending; drag behavior should be checked on both mouse and touch.
