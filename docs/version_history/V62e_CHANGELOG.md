# V62e — Quiet Compaction LCD Experiment

- Continues from V62d LittleFS operation diagnostics.
- Adds `MINESPCLONE_DIAG_QUIET_COMPACTION_LCD`, enabled by default.
- During compaction progress callbacks, the normal region map-status reads are
  retained, but TFT map painting and progress-bar/text drawing are suppressed.
  This makes the primary experiment specifically about LCD/SPI activity while
  preserving the callback's extra LittleFS read workload.
- Adds `MINESPCLONE_DIAG_SKIP_COMPACTION_MAP_SCAN`, disabled by default, as a
  second-stage switch to remove the progress-only map-status reads as well.
- Cancellation polling, progress percentage tracking, and `platformYield()` are
  retained. The screen is refreshed after `compactWorld()` returns.
- Does not modify LittleFS, ESP.flashRead, the SPI flash driver, or renderer
  memory management.

Primary A/B test: build with the default quiet-LCD setting and repeat the same
save workload. Set `MINESPCLONE_DIAG_QUIET_COMPACTION_LCD` to `0` to restore the
normal TFT behavior. If the reset persists, set
`MINESPCLONE_DIAG_SKIP_COMPACTION_MAP_SCAN` to `1` for a second test that also
removes the extra map-status reads.

No ESP8266 hardware build or physical test is claimed from this workspace.
