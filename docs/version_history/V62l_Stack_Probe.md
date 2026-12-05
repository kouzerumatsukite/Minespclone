# V62l — Save and Compaction Stack Isolation

## Purpose
V62k measured `serviceAdmin()` reaching a zero painted continuation-stack high-water mark during the save/stop path. V62l adds nested probes to locate the phase and call chain without changing save, compaction, rendering, or scheduling behavior.

## Probe boundaries
- `STOP_WORLD_SAVE`: `saveFullWorldStateToFlash(true)` invoked by `stopWorldFromMenu()`.
- Save phases: discovery scan, progress-map build, dirty-column flush, voxel/renderer pool release, map refresh, atomic metadata write, dirty-region count, and full `compactWorld()`.
- Compaction scheduler: dirty-region counting, collection, sorting, and each `compactOneRegion()` transaction.
- Region transaction: scan/decode loop, write loop, finish/flush, verification loop, commit/rename/remove phase, and each progress/cancel/UI callback invoked while compaction buffers are live.

Each probe saves the current RTC stage, sets its own breadcrumb before repainting the unused continuation-stack region, then records the baseline and post-call high-water. On normal return it restores the parent stage; if the measured operation exits early or crashes, the active nested probe breadcrumb remains. The probe's scratch counters are static so they do not add automatic local variables to the constrained continuation stack. The persisted snapshot format remains 32 bytes at the existing RTC offset, but its magic changes to reject V62k snapshots.

The scan/write/verify/commit and progress-callback measurements are nested within `regionstore::compact()`. Their `baseline` values already include that function's local frame (including its table, `Record`, and raw decode buffer); compare `baseline` and `after` together. `COMPACT_ONE_REGION` captures the whole region compaction call from its caller.

## Interpretation limits
A zero `after` value means no painted words remained in the measured region; it does not quantify use beyond that point. A crash before a probe returns leaves the RTC breadcrumb identifying the active phase, but cannot produce a completed after-sample.

## Non-goals
- No changes to region file format, transaction ordering, cache policy, or save cancellation semantics.
- No renderer or scheduler changes.
- No stack-size modification.

## Validation
ZIP integrity, patch application, enum/index coverage, RTC layout, and source-structure checks. No ESP8266 cross-toolchain build or physical-device execution is claimed.
