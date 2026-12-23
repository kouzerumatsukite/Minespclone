---
title: R64 append-only checkpoint candidate R6C1
summary: Host-only R6C1 prototype for #168. Append-only checkpoints with trailer-walk recovery, no in-place locator rewrite, compared with R55, R6B1 and R6T1.
---
Adds `tools/sol_r64_ckpt.h` and `tools/sol_r64_ckpt.cpp` (continuing Sol's R6T1 work for #168). One sync per edit, no in-place writes, bounded cold open of at most 2P frames, linear scan fallback after a damaged tail. Production defaults and R55 are unchanged.

## Validation

- Native Linux host suite: 11,664 cases pass, 8 of 8 planted faults caught.
- espemu, LittleFS block counts and physical hardware remain untested.
