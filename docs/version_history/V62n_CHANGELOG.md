# V62n — Heap-Scoped Quit-Only Compaction

- Move the dedicated 984-byte `CompactWorkspace` from permanent static DRAM to a guarded `malloc` allocation owned by each active `regionstore::compact()` call. The workspace is released on every normal/early return; allocation failure exits before compaction touches any files.
- Keep `RegionReadScratch` as the existing 536-byte shared static workspace. It serves normal dirty-index construction and snapshot map reads as well as compaction's lookups, so it is not a compaction-exclusive buffer.
- Restrict world snapshot compaction to the quit-save path (`release_world_memory_after_flush == true`). Initial world saves and ordinary admin Save now append durable dirty-overlay records and commit metadata without compacting. Quit still flushes RAM-dirty columns, releases voxel/renderer working memory, commits metadata, then compacts.
- Decouple record append from full compaction. `regionstore::append()` no longer calls `compact()` when a dirty overlay ends in a truncated record. It trims only the incomplete suffix back to the last fully validated record, then appends normally. A complete but invalid/corrupt record remains a hard failure; it is never silently discarded.
- Add `platformFileTruncate()` and diagnostics for `STORAGE_OP_TRUNCATE` / `STORAGE_CTX_REGION_APPEND_REPAIR`.
- ESP8266 Core 3.1.2 supports `File::truncate(uint32_t)`, used for torn-tail repair. The ESP32 Arduino `File` API currently has no equivalent, so that target fails closed on a torn tail instead of attempting an unsafe fallback. The ESP8266 target is the intended validation target for this change.
- Preserve the R55 record format, append encoding, snapshot transaction (temp/write/verify/backup/rename), cancellation boundaries, cache policy, and renderer/scheduler behavior.

Validation: archive integrity, patch dry-run/application, host C++ syntax and behavior harness for append-tail repair (including refusal to discard a complete invalid record), compile-time workspace-size assertions, and source checks that ordinary save paths skip compaction. No Xtensa cross-build or physical ESP8266 run is claimed.
