# V62f — Skip Compaction Progress Map Scan

- Continues from V62e Quiet Compaction LCD Experiment.
- Enables `MINESPCLONE_DIAG_SKIP_COMPACTION_MAP_SCAN` by default, removing the
  progress callback's extra `mapFileStatuses()` LittleFS reads.
- Keeps `MINESPCLONE_DIAG_QUIET_COMPACTION_LCD` enabled by default.
- Adds `REGION_COMPACT_PROGRESS_MAP` as a distinct storage diagnostic context
  for builds that explicitly re-enable the progress map scan.
- Saves and restores the caller's storage context around progress-map work, so
  callbacks during compaction scan, write, and verify retain the correct phase.
- Keeps cancellation polling, progress percentage tracking, and
  `platformYield()` active. The final screen refresh after compaction remains.
- Does not modify LittleFS, ESP.flashRead, the SPI flash driver, region record
  format, or renderer memory management.

This is a diagnostic isolation experiment, not a claimed fix. Repeat the same
save workload using this build. If failures persist with the progress map scan
removed, investigate the core `latest()` / `dirtyLookup()` / `indexDirty()` path
rather than the progress-only map callback. To restore the map scan for a
comparison, set `MINESPCLONE_DIAG_SKIP_COMPACTION_MAP_SCAN` to `0`; any resulting
filesystem operations will be tagged `REGION_COMPACT_PROGRESS_MAP`.

No ESP8266 hardware build or physical test is claimed from this workspace.
