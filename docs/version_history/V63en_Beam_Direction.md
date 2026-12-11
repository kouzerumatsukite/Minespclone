# V63en — Beam direction: top-down scan (C8h) with mirrored planes
**Timestamp:** 2026-12-11 15:36 WITA (UTC+08:00)
With a slow divider the owner watched the beam scan from bottom to top, with the low-mux rows at the bottom rather than under the HUD, and asked to flip the beam order while keeping every pixel in place.
- New tuning-demo row **Beam** (before Reset defaults): **Down (C8)**, the new default, or **Up (C0)**, the library's own scan, as before.
  - Down sends `C8h` (COM scan reversed), which mirrors the image vertically, so each plane is mirrored before it is sent and pixels land where they were drawn.
  - The beam now runs top-to-bottom and ends at the low-mux rows, so in Park mode a frame finishes exactly where the panel parks. A mux ratio change only reverses the order within COM0..N−1, so the parked rows stay the same COM pins (bottom).
  - Toggling it applies at once (setup re-sent, planes redrawn); it does not auto-repeat.
- Sending mirrored:
  - I2C: the plane in the drawing buffer is mirrored in place before `display()` and restored after (512 byte swaps with a 16-entry bit-reverse table).
  - SPI / SPI Async: `PlaneStream::vflip` reads each data byte from its mirrored position (`mirrorByteAt`) while streaming, so no extra buffer.
- `setupCommands` now ends with `C0h`/`C8h` (7 commands). An I2C restart without panel init sends `A8 3F C0` so 1-bit drawing is back on the library's scan; a full re-init restores it anyway.
- `Settings::scan_flip` uses the former padding byte (`static_assert(sizeof(Settings) == 22)`). /oled2.cfg version 5; older files get the default, since that byte was padding.
- Tests:
  - `oled2_stream_test`: `mirrorPlane` maps every pixel (x, y) to (x, 63−y) and undoes itself; `mirrorByteAt` agrees with it; `rev8` checked for all 256 values. A `vflip` stream decodes to exactly the mirrored plane. The Beam row texts, toggle (setup + draw), `C0h`/`C8h` in the setup, no repeat and its place in the row order are covered, and the setup and session command lists are updated.
  - `oled2_menu_test`: the I2C plane is sent mirrored (and the drawing buffer restored); version 5 header; old files get the default.
- Validation: source + host tests (`tests/ui/run.sh` rc=0). Not yet compiled for the ESP or run on hardware.
