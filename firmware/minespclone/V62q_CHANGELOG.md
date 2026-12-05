# V62q — Restore Saving World Progress UI

- Restore the normal TFT progress text and progress bar during region compaction by changing the default `MINESPCLONE_DIAG_QUIET_COMPACTION_LCD` setting from `1` to `0`.
- Compaction callbacks again display `Saving world... N%` as the operation advances.
- Keep `MINESPCLONE_DIAG_SKIP_COMPACTION_MAP_SCAN=1`, so the optional progress-only LittleFS `mapFileStatuses()` reads and map-cell painting remain disabled. This restores UI feedback without reintroducing the extra filesystem scan that V62f isolated.
- Preserve the quiet-display experiment as an opt-in override by building with `MINESPCLONE_DIAG_QUIET_COMPACTION_LCD=1`.
- No changes to record append/repair, quit-only compaction policy, heap-scoped compaction workspace, heap floor, transaction order, cancellation checks, or scheduler behavior.

## Validation scope

Source/preprocessor checks confirm that the progress text/bar branch is enabled by default and the progress-map scan branch remains excluded by default. Archive integrity and patch application are checked. No Xtensa cross-build or physical ESP8266 test is claimed.
