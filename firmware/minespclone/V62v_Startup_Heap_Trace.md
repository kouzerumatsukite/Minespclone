# V62v Startup Heap Trace

## Purpose
Identify which startup operation reduces free heap and/or the largest contiguous free block. This patch is diagnostic-only.

## Serial output
Each line has the form: `[HEAP] <checkpoint> free=<bytes> maxBlock=<bytes>`

The trace uses `Serial.printf` directly rather than `platformLog`, because `platformLog` also writes into MenuConsole and could change the allocation being measured.

## Checkpoint order
1. Serial ready
2. Before/after LittleFS
3. Before/after EEPROM.begin and EEPROM.get
4. Before/after region-cache allocation
5. After saved-world scan
6. OLED/TFT initialization (depending on build flags)
7. Before/after texture initialization
8. Wi-Fi disconnect, sleep configuration, persistence, mode, softAP, STA begin
9. WebSocket authentication/event, HTTP handler, root/bench/admin routes, server begin
10. After splash draw

## How to use
1. Flash this build.
2. Open serial monitor at 115200 baud.
3. Reset the board and capture the complete boot log.
4. Share all `[HEAP]` lines, plus the final Ready line.

Compare adjacent `free` values to find total heap consumption. Compare `maxBlock` values to detect fragmentation or loss of the largest contiguous allocation.

## Interpretation
- A drop at `EEPROM.begin` identifies the EEPROM emulation buffer cost on this core version.
- A drop at `region cache` identifies the cache allocation.
- A drop at `WiFi.mode` or `softAP` identifies Wi-Fi stack setup costs.
- A drop across server route registration identifies allocations from the async server/WebSocket setup.
- If `free` remains similar but `maxBlock` falls, fragmentation or heap block layout is implicated.

No expected byte deltas are assumed in advance.
