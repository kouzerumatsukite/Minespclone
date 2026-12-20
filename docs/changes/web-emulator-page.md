---
title: ESP8266 emulator web page
summary: Added an Emulator page that loads real ESP8266 firmware binaries through espemu, with displays, UART, debugger, profiler, GPIO, and local-file controls.
---
The Minespclone web hub now includes a dedicated Hardware Emulator page for real ESP8266 Xtensa firmware execution.

The page supports prebuilt firmware selection, local `.bin`/`.flash` file opening and drag-and-drop, TFT/OLED display modes, runtime speed and JIT controls, reset/power actions, UART console input, debugger snapshot views, breakpoint and memory controls, CPU/iCache profiling views, and a live GPIO pin matrix.

## Validation
- source written: navigation, emulator page, emulator styles, and changelog fragment
- host tests: pending
- native build: not applicable
- WASM build: existing browser WASM builds not affected
- firmware compile: not applicable
- runs on hardware: not applicable
- validated on hardware: not applicable
