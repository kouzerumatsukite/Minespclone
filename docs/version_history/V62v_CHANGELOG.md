# V62v — Startup Heap Trace

- Added low-overhead startup heap checkpoints using `Serial.printf` directly.
- Reports both `ESP.getFreeHeap()` and `ESP.getMaxFreeBlockSize()`.
- Added checkpoints around LittleFS, EEPROM initialization/config reads, region-cache allocation, display initialization, texture setup, Wi-Fi setup, WebSocket setup, HTTP route registration, server start, and splash drawing.
- Diagnostic-only: no allocation policy, cache sizing, renderer behavior, or network behavior was intentionally changed.
- Diagnostics deliberately bypass `platformLog()` to avoid allocating MenuConsole storage as a side effect of measurement.
- Hardware validation: not yet performed.
