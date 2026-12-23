# V64ee — R6E1 hardening and test suite

**Timestamp:** 2026-12-24 01:27 WITA (UTC+08:00), merge time (assigned by tools/release_bump.py)

`tools/sol_r64_eof.h` trims a torn suffix only when the file is longer than expected, and `compact()` of a never-created file returns true. `tools/claude_r64_eof_suite.cpp` adds bit-flip, read-error, lossy-sync, unreported-fault, big-checkpoint-tear, forged-entry and bounded-open tests. Production defaults and R55 are unchanged.

## Validation

- Native Linux host suite: 17,283 cases pass, 16 of 34 planted faults caught (footer checksum included).
- espemu, LittleFS block counts and physical hardware remain untested.
