---
title: R6E1 hardening and test suite
summary: Host-only fixes and a 17,283-case suite for Sol's R6E1 append-only checkpoint candidate (#168), no format change.
---
`tools/sol_r64_eof.h` trims a torn suffix only when the file is longer than expected, and `compact()` of a never-created file returns true. `tools/claude_r64_eof_suite.cpp` adds bit-flip, read-error, lossy-sync, unreported-fault, big-checkpoint-tear, forged-entry and bounded-open tests. Production defaults and R55 are unchanged.

## Validation

- Native Linux host suite: 17,283 cases pass, 16 of 34 planted faults caught (footer checksum included).
- espemu, LittleFS block counts and physical hardware remain untested.
