# V64ey — Render Lab shows step and loading time next to render time

**Timestamp:** 2026-12-25 08:25 WITA (UTC+08:00), merge time (assigned by tools/release_bump.py)

The viewport header reads `HDDA · 128×112 · 43.1 ms · step+loading 0.17 ms`. The first number is
unchanged (one `lab.render` call). The new number is a 10 % smoothed average of one `lab.step` /
`lab.stepAnalog` call, which runs physics and the per-tick chunk loading, eviction and residency work.
It was added to find out whether world loading or ray tracing takes the time.

On a headless Chromium build of the lab, step+loading took 0.02 to 0.2 ms while render took 8 to 14 ms.

## Validation
- web: loaded renderlab.html in headless Chromium, header shows both numbers.
- host tests / firmware: not affected (renderlab.html only).
