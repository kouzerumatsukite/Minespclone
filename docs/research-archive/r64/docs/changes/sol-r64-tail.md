---
title: R64 write amplification prototype
summary: Isolated R6T1 prototype with delta frames, bank index frames and a periodic locator, compared with R6B1 (#151) and R55 on the host.
---
The standalone harness adds `tools/sol_r64_tail.h` and `tools/sol_r64_tail.cpp`. It halves bytes per durable edit against the #151 prototype, uses one sync per edit and passes 10,034 injected fault, byte-prefix and stale-locator cases. Production defaults and R55 are unchanged.

## Validation

- Native Linux host benchmark and fault suite passed.
- espemu, LittleFS block counts and physical hardware remain untested.
