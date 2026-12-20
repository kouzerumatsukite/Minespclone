---
title: Show milliseconds in the Render Lab console
summary: Render Lab shows three-digit milliseconds in console timestamps, including clipboard and TXT exports.
---
The console uses local browser time in the format `HH:mm:ss.SSS`. The clock
toggle still hides timestamps in the view, copies and TXT downloads. Each WASM
batch shares its browser arrival time because the engine only returns plain
log text, not individual event times. No engine or firmware changes.

## Validation
- Console timestamp regression tests cover zero padding, second rollover, shared batch timestamps and timestamp-free exports.
- Render Lab command and console UI verified with the existing WASM.
