# V62p — ESP8266 Pool Memory Budget

V62p experimentally lowers the ESP8266 free-heap floor to 4 KiB (4,096 bytes).

The same value is used for both:

1. Pool allocation: a new or replacement pool is accepted only when actual free heap after `malloc()` remains at least 4,096 bytes.
2. Streaming emergency pressure: farthest-first sub-chunk eviction starts when reported free heap drops below 4,096 bytes.

Keeping these thresholds aligned avoids accepting a pool allocation that immediately places the streaming loop below its emergency threshold.

Auto sizing subtracts this floor from available heap (including recoverable capacity of an old pool during resize). A nonzero manual pool preference remains a hard cap. Allocation attempts descend in four-slot steps and retain the existing 16-slot minimum. `malloc()` is still authoritative: a large allocation may fail because the largest contiguous free block is smaller than the total free heap suggests.

This is an aggressive experimental budget, not a guarantee that all future transient allocations fit. Wi-Fi, TCP/IP, WebSocket, LittleFS and application code still need headroom. Compare minimum free heap and maximum free block during real gameplay and save operations before treating 4 KiB as a stable setting.

ESP32 and other non-ESP8266 thresholds are unchanged.
