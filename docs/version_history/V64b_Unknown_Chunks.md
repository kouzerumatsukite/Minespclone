# V64b — V64 R1: unknown is not air (Unknown chunks Air / Fog)
**Timestamp:** 2026-12-13 14:25 WITA (UTC+08:00)
Second milestone of V64 (ROADMAP §8, R1). The renderers now recognise unloaded space. Nothing loads differently:
asking for what the rays found is R3.

## What changed
- **Setting:** Settings > Engine > **Unknown chunks: Air / Fog** (below Load order; it was under Render > Fog until the V63hn merge made Render 9 rows, one over the 8-row page limit). Air is the default and draws exactly as
  V64a (host OLED gameplay pictures identical, 13 of 13). Saved at EEPROM +21 (it sat at +22 while V63hn kept clouds at +21; V63hr moved clouds to +23) as `0x90 | value`; an erased or
  unknown byte reads as Air. `CONFIG_EEPROM_BYTES` grows by one byte.
- **Fog:** a ray that reaches a subchunk whose residency is not `RESIDENT_*` stops there and draws the sky colour for
  its slope (`renderSky`, the same colour distance fog blends into), so a half-loaded window never looks hollow:
  - HDDA (`traceRaySpecialized`): jumps to the sky exit at the first unloaded subchunk. The crosshair ray is not
    stopped, so mining and placing are unchanged.
  - V-Sweep: the unloaded subchunk rows are OR-ed into the column's coarse and fine occupancy, so they act as solid;
    a ray that lands on one draws the sky colour and is done.
  - Plane SoA / AoS: a lane that jumps through an unloaded empty region is cleared there; `strip_buf` already holds
    the sky colour.
  - Layers above the world height are never unknown (V64a fix), so a free-fly camera above the world sees sky as before.
- **First-unknown bitmap:** every frame, each ray (HDDA, Plane lane) or V-Sweep column records the first unloaded
  subchunk it meets in an 18 B bitmap (6×6×4 on the ESP8266), in Air and in Fog. The subchunks behind it on the same
  ray are not recorded. R3 turns this into load requests. Count shown as `first-unknown=` on the first
  `[RESIDENCY]` line, as Memory view > World pool > First unknown, and in the render lab Chunk inspector as a white
  outline ("Rays met it first", cell bit 8). `unknown-fog=` on the same line is the setting.
- Physics is unchanged (unknown is still non-solid; the spawn and collision protection keep the player's envelope
  loaded).

## Cost (xtensa probe build, V64a against V64b)
Same method as V64a (`xtensa-lx106-elf-g++ 13.2 -Os`, engine translation unit with the ESP8266 pool limits):
- DRAM (.bss): **+18 B** (plan: 18 B) — the bitmap, its count and the setting byte, with the alignment V64a left.
- IRAM: **+76 B** across the six `traceRaySpecialized` instances (8–16 B each).
- Flash code: about +0.4 KB (V-Sweep +60 B, Plane +13..28 B per instance, `engineRenderViewport` +56 B, shift / reset).
- Per frame: V-Sweep and Plane read the residency byte of each column they enter, which they already loaded for the
  slot index; fps before / after still to be measured on the board.

## Host tests
`tests/cpp/residency_path_test.cpp` (in `tests/ui/run.sh`), new `unknownFog()` for each of HDDA, V-Sweep, Plane SoA
and Plane AoS: with everything loaded Fog and Air draw the same frame; with two unloaded subchunks in a row ahead of
the eye, Fog changes the frame (7,208–7,307 of 16,384 pixels) and both modes record the first subchunk and not the
one behind it. The same test writes `unknown_r<mode>_air.ppm` / `_fog.ppm` pictures. Air-mode walk / turn / dig
benchmark numbers are identical to V64a's. UI goldens updated for the new row (and `unk=` on the config dump lines).

## Hardware
Not yet flashed. To check on the board: Settings > Engine > Unknown chunks, switch to Fog, walk across a ring
shift and turn 180° on a small pool (holes become sky-coloured fog rather than see-through); compare
`[RENDER-SPLIT]` / Benchmark fps with Air.
