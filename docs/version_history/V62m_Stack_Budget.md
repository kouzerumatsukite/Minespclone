# V62m — Stack Budget Notes

## Evidence from the V62l capture

- `STACK_PROBE_REGION_COMPACT_COMMIT` completed with `baseline=1364 B`, `after=48 B` (1,316 B additional depth). A later `Stack smashing detected` was raised by `cont_check()`.
- Two separate runs faulted during `STACK_PROBE_REGION_COMPACT_SCAN`, while the storage journal showed `IN-FLIGHT | op=EXISTS` for a dirty-region path.
- The scan faults were `Exception (2)` with `EPC1`/`EXCVADDR` at `0x3fff4d4c` and `0x3fffdab0`, addresses in ESP8266 data RAM, not executable instruction memory. Xtensa EXCCAUSE 2 is an instruction-fetch error. This is consistent with invalid control-flow state, potentially from stack corruption, but does not by itself prove the filesystem caused it.
- `SAVE_MAP_BUILD` also reached as little as 384 B after its isolated probe, but that phase returned; it is a separate high-water risk.

## Changes

1. Only the outermost probe repaints the stack. Nested scopes write/restore RTC phase breadcrumbs without resetting the painted region, so the outer sample remains valid.
2. Region compaction's path/table/record/decode buffers move to guarded static workspace: 3 x 64 + 260 + 276 + 256 = 984 bytes moved off the continuation stack.
3. Dirty-index and snapshot-map scans share a separate guarded workspace: 260 + 276 = 536 bytes moved off the continuation stack.
4. The two workspaces refuse nested use while active. This is defensive against re-entry during cooperative yields; it does not alter the serialized transaction sequence.

## Interpretation for the next capture

The most useful result is the root probe (`ADMIN_SERVICE` for web admin commands or `MENU_INPUT` for the on-device stop action) together with the last RTC breadcrumb. A fault during scan should leave `STACK_PROBE_REGION_COMPACT_SCAN`; a guard failure after commit should leave the commit breadcrumb or its parent if commit returned normally. The exact function still requires a matching ELF/map or a more specific subphase breadcrumb.

## RAM trade-off

The two file-scope workspaces occupy 984 + 536 = 1,520 bytes of static RAM on the ESP8266 ABI (guarded by `static_assert`). This is intentionally traded for substantially less continuation-stack usage.
