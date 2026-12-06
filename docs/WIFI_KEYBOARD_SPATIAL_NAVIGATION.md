# Wi-Fi Keyboard Spatial Navigation

The Wi-Fi password keyboard now uses a shared, flash-resident key-position map in `device_ui_keyboard_renderer.h`.

Each entry stores its physical rectangle, action type, and legacy logical row/column identity. Directional navigation selects the key center with the shortest Euclidean distance in the requested half-plane. The same map defines the selectable SHOW and DEL actions, so they are no longer unreachable decorative controls.

Changes:
- SHOW is selectable above the keyboard (for example, Up from the top row).
- DEL is positioned as a spatial key at the right edge of the third row; Down from `l`, Right from `m`, and Up from DONE resolve to DEL.
- Bottom-row order and action mapping are now `?123`, `SPACE`, `BACK`, `DONE`.
- Keyboard action handling recognizes SHOW and DEL at their mapped logical coordinates.
- Host preview and TFT continue using the shared keyboard renderer.

Validation performed:
- Host preview compiled and rendered all four keyboard pages.
- Navigation unit check passed for `l` Down -> DEL, `m` Right -> DEL, DONE Up -> DEL, and top-row Up -> SHOW.

Not yet validated: ESP8266/ESP32 firmware compilation or physical TFT behavior. Please test directional navigation on hardware, especially the transition from the top row to SHOW and the bottom-row action sequence.
