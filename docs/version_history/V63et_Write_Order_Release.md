# V63et — Write order (reversed, page by page) and Park+write "Release at page x"
**Timestamp:** 2026-12-11 17:44 WITA (UTC+08:00)
Hardware: the owner confirmed on the panel that V63es Park+write removes the plane bleed, but it is slow because of the waiting. They asked for a bottom-to-top flush order (natively if possible, otherwise page by page) and, with paging, a "release the low mux at page x" option.
- **Natively?** No. All three SSD1306 addressing modes (horizontal, vertical, page) only increment the page or column, so a reversed order needs one transaction per page (`22 p p`). The cost is 8 short command transactions per plane, a few % of the stream.
  - Note: with both Beam settings the native order already runs with the beam, from the end where the beam starts after a release. Beam Down: RAM page 0 is at the top and the beam runs top to bottom. Beam Up: RAM page 0 is at the bottom and the beam runs bottom to top.
- New tuning-demo row **Write order**: **Normal** (RAM page 0 first) or **Reversed** (page 7 first, page by page).
- New row **Release at** (Park+write only): **page 0..7** or **end** (default).
  - Unpark (`81 c A8 3F [40]`) after that many pages of the plane are written, instead of after all of them. The beam then starts while the rest is still being written, so the release must be late enough that the write stays ahead of the beam.
  - Rough guide at the default ~87 Hz (≈1.4 ms per page of scan): I2C (~2.9 ms per page) needs about page 5 or later; SPI at 4 MHz or faster (≤0.9 ms per page) works from page 0 or 1.
- Page-by-page sending:
  - SPI / SPI Async: `PlaneStream::paged`. Each page is a header (`20 00 21 00 7F 22 p p`, then the data START), 128 data bytes and the tail. The plane head becomes a command-only transaction (`buildHeadCommands`), or nothing in Park+write, and the unpark goes before write slot `release_page`. The 8 page headers take 768 B of heap per SPI session.
  - I2C: one LovyanGFX `display(0, 8·p, 128, 8)` per page in the chosen order, with the unpark between pages. The band coordinates are assumed to be panel-memory pages; unverified on hardware (if LovyanGFX rotates them, the order comes out reversed the other way).
- `Settings` grows by 2 bytes (24 B): `write_rev`, `release_page`. /oled2.cfg version 6; version 2..5 files (22 B) load with the new fields at their defaults.
- Tests:
  - `oled2_stream_test`: paged streams in both orders, plain and Park+write with the release at page 0, 4 and end, decode to the exact transactions: page headers with the right `22 p p`, each page's 128 bytes from the right place, the unpark in the right slot; no I2C violations. Row texts, visibility (Release at only in Park+write), the wrap, repeat and clamping are also covered.
  - `oled2_menu_test`: I2C reversed order sends bands y = 56..0 of height 8; Park+write with release 3 unparks after exactly 3 bands. A 22-byte version 2 file loads with the new fields at their defaults; the version 6 header is 24 B.
- Validation: source + host tests (`tests/ui/run.sh` rc=0). Not yet compiled for the ESP or run on hardware (V63es Park+write itself: confirmed by the owner on the panel).
