# V63gp — Tuning demo: Checker (gamma / linearity chart)
**Timestamp:** 2026-12-12 21:43 WITA (UTC+08:00)
Owner's request: a checkerboard in the OLED tuning demo, for careful gamma tuning.

## What changed
- New demo `D_CHECKER` ("Checker"), number 10, the last in the list (Demo row, Left/Right).
  - The saved demo numbers 0..9 are unchanged, so /oled2.cfg files stay valid.
- **At 2..4 bits:** one column per inner level L (1 .. 2^N−2):
  - a 1-px checkerboard of levels L−1 and L+1, whose light is exactly halfway between them;
  - a solid box of level L in the middle.
  - Tune the plane contrasts until every box disappears into its checkerboard. Then each level sits halfway between
    its neighbours, so the steps are even in light (linear). This works around the precharge / VCOMH floor that makes
    the contrast-to-light curve hard to measure directly.
  - 2 bits: two columns (boxes 1 and 2); 3 bits: six; 4 bits: fourteen.
- **At 1 bit:** a plain 0/1 checkerboard (a 50 % reference).
- Look from a distance, or slightly out of focus, so the checkerboard blends.
- The desktop / browser simulator shows it too (it mixes the planes by contrast, gamma-correct).

## Validation
- Source.
- Host tests: `tests/ui/run.sh` rc=0. `oled2_menu_test` now expects Checker after Screenshot. `oled2_stream_test` checks the Checker demo at 1..4 bits: box level per column,
  and the L−1 / L+1 checkerboard around it.
- Rendered through desktop/device_host.h at 2 and 4 bits.
- Not compiled for or run on hardware.
