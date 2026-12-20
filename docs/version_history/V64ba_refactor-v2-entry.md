# V64ba — Refactor v2 Phase 1 shared application header

**Timestamp:** 2026-12-21 07:00 WITA (UTC+08:00), merge time (assigned by tools/release_bump.py)

The application still builds as one translation unit. `minespclone_app.h` loads the six firmware headers in the original order, after each entry point sets its platform and streaming options. The desktop and browser simulator drive the loop themselves and skip the Arduino scheduler callback.

The code map, include and function listings, release script and version checks now use the firmware paths in `tools/paths.py`. No firmware files moved. Compare binaries using the same embedded version and timestamp on both sides. Hardware validation remains pending.
