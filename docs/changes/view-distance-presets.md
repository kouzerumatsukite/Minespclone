---
title: Device View Distance presets
summary: Add shared View Distance selection, Custom settings and legacy EEPROM migration, with runtime capability and pool estimates.
---
The device menus share Tiny, Short, Normal, Far, Extreme and Custom.
Requested settings survive temporary capability limits. Named profiles
control ray steps, window width, pool choice and the relevant loading
switches. Existing settings migrate to Custom and world save formats stay
unchanged.

The selector uses the merged engine's runtime metadata planner and supports
512-step requests and wide windows. Manual pool requests use 16-bit storage.
Continue preserves the saved world width. Startup logs actual allocation.

## Validation

- Host resolver and device configuration/menu regression tests.
- TFT and OLED snapshots reviewed for the added rows and locked settings.
- Render Lab and device simulator WebAssembly builds completed.
- Native save round-trip passed. Host residency benchmark matched the original baseline
  across 24 cases, including framebuffer hashes and streaming counters.
  Integrated host median frame-time ratio was 1.063 in one run.
- Both WebAssembly builds passed. Native Plane trace and profiler checks cover interlaced rendering and persistent cache behavior.
- TFT, OLED and dual-display device-host smoke tests passed.
- NoSDK8266 CI build passed the IRAM gate at 26,008 B versus 28,756 B baseline. Physical device validation remains pending.
