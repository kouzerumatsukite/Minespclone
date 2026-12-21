---
title: Device View Distance presets
summary: Add shared View Distance selection, Custom settings and legacy EEPROM migration, with runtime capability and pool estimates.
---
The device menus share Tiny, Short, Normal, Far, Extreme and Custom.
Requested settings survive temporary capability limits. Named profiles
control ray steps, window width, pool choice and the relevant loading
switches. Existing settings migrate to Custom and world save formats stay
unchanged.

The current engine limits device rays to 255 steps and the window to its
compiled capacity. Wider windows and longer device rays require the
outstanding engine handoff. The menu reports effective values and pool
estimates, and world startup logs the actual allocation.

## Validation

- Host resolver and device configuration/menu regression tests.
- TFT and OLED snapshots reviewed for the added rows and locked settings.
- Render Lab and device simulator WebAssembly builds completed.
- Native save round-trip passed. Host residency benchmark matched main
  across 24 cases; browser-limit host runs covered 17/128, 33/256 and 63/512.
- WebAssembly built identically to main. The existing native diagnostic
  assertion fails on both revisions. The full host suites also encounter
  Windows storage-test failures present on main.
- Firmware compilation and physical device validation remain pending.
