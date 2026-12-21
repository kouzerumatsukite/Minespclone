# V64be — Render Lab opens at 4× and groups inspectors on the right

**Timestamp:** 2026-12-21 15:05 WITA (UTC+08:00), merge time (assigned by tools/release_bump.py)

The viewport starts at 4× when no zoom preference has been saved. Turning off Fit also returns to 4×. Saved zoom settings, the 1×–8× range, and viewport width clamping are unchanged.

Ray inspector and Chunk inspector now sit together at the right edge of the playground toolbar, including when the toolbar wraps. The inspector panels and splitters are unchanged. No engine or firmware changes.

## Validation
- Local Chromium: WASM boot, 4× start, Fit toggle, saved 3× after reload, both inspector toggles, and right alignment at 1440 px and 360 px.
- JavaScript suite: 48 scripts passed with the existing WASM.
