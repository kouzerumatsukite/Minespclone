---
title: Refactor v2 Phase 1 shared application header
summary: The sketch, ports, simulator and full application tests share one include order. Release tools and workflows read firmware paths from tools/paths.py.
---
The application still builds as one translation unit. `minespclone_app.h` loads the six firmware headers in the original order, after each entry point sets its platform and streaming options. The desktop and browser simulator drive the loop themselves and skip the Arduino scheduler callback.

The code map, include and function listings, release script and version checks now use the firmware paths in `tools/paths.py`. No firmware files moved. Compare binaries using the same embedded version and timestamp on both sides. Hardware validation remains pending.
