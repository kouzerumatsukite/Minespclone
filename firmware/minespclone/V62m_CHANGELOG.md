# V62m — Compaction Stack Budget and Probe Nesting Fix

- Fix V62l's nested repaint measurement: only the outermost active stack probe calls `ESP.resetFreeContStack()` and records the isolated high-water sample.
- Preserve nested save/compaction phase names as RTC breadcrumbs; restore the parent stage only on normal completion, leaving the deepest active phase on early return or fault.
- Move the 260-byte snapshot table, 276-byte record, 256-byte decode buffer, and three 64-byte compaction paths into one guarded static workspace (984 bytes moved off the continuation stack).
- Share a guarded static `Record`/snapshot-table workspace between dirty-index scans and snapshot map scans, moving another 536-byte local working set off the continuation stack.
- Preserve the region format, record encoding, file paths, cache policy, write/verify/commit order, save cancellation behavior, renderer algorithms, and scheduler behavior.
- Bump the RTC continuation-stack snapshot magic so V62l nested-probe values are not presented as V62m measurements.

Validation: ZIP integrity, source-structure checks, patch dry-run/application, workspace-size calculation, and host-side mocked C++ syntax check. No ESP8266 cross-compiler or physical hardware test is claimed.
