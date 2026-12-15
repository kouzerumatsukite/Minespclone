# V63hi — Diagnostic outputs in the Chunk inspector's block colours

**Timestamp:** 2026-12-15 21:04 WITA (UTC+08:00)

## Why

The owner found the solid block colours in the Chunk inspector's Blocks view prettier than the viewport's N×N×N shaded occupancy output, and asked for those colours there.

## Change

- `engine/simulator.cpp`: `diagnosticColors` is now the Chunk inspector's `BLOCK_COLORS` (map.html's palette), 16 entries, one per 4-bit block id (it had 14, so ids 14 and 15 read past the table; indexes are masked with `&15` now).
- Face shades as in the inspector: top 1, X side .78, Z side .9, bottom .55 (were 1, .82, .68, .53). `diagnosticShade` rounds per channel, so a face has exactly the inspector's colour; the wireframe colour uses the same factors.
- Outputs that change: 1×1×1, 2×2×2, 4×4×4, 8×8×8 shaded occupancy, Flat block ID (unshaded palette), Hierarchy RGB (its grey part), Voxel boundaries, Voxel edges, Face wireframe; on the lab renderer and the native ones.
- Firmware (`render_output.h`, owner's yes on 2026-12-15 21:11 WITA): `style_block_rgb` is the same palette (first 14 entries) and the new `style_block_mul` {255, 199, 230, 140} gives the inspector's face shades. The TFT styles Block ID, 1×1×1 Shaded, Grid lines and the voxel boundary / edge fallbacks change. Axis keeps `style_face_mul` {255, 210, 174, 134}; Steps, Depth, Block gray and the OLED Shade levels are unchanged.
- Unchanged: Normal (RGB565) frames (checked pixel for pixel against the previous `engine.wasm` on presets 0, 4 and 8, fog on and off), textures and heatmaps.

## Validation

- New `tests/javascript/diagnostic_palette_test.js`: reads the palette and the shades from `chunk_inspector.js`, then checks that Flat block ID shows only those colours besides sky, and that every block pixel in modes 3 to 6 (and mode 3 on the native renderers 1 to 3) is one of the shaded inspector colours. It fails on the previous `engine.wasm`.
- `tests/javascript/diagnostic_rgb888_test.js`: its palette list updated (the test already failed on main before this change, at that same final check).
- `tests/ui/shade_mode_test.cpp`: TFT Shaded now expects the X side at 199/255, and checks grass top, Z side and bottom and Block ID water against the inspector colours.
- `bash tests/ui/run.sh`: passes.
- JS suite: 29 pass, with the new test; the same 15 fail as on main.
- Not run in a real browser or on the device here.
