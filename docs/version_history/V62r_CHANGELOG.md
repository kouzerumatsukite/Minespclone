# V62r — Restore Compaction Map Fill and 8 KiB Heap Floor

- Restore progressive green map filling after each region compaction commits. The completed region's 16-bit occupied-column mask is derived from the snapshot offset table already present in `CompactWorkspace`; the UI callback paints only columns that actually contain records.
- Extend the compaction progress callback with the completed-region column mask. Intermediate scan/write/verify callbacks pass an empty mask; the completion callback receives the mask only after transaction commit succeeds.
- Keep `MINESPCLONE_DIAG_SKIP_COMPACTION_MAP_SCAN=1`. Green painting no longer calls `mapFileStatuses()` or opens the just-committed snapshot, so the old progress-only LittleFS scan remains disabled. Optional yellow in-progress overlay painting remains behind the existing diagnostic opt-in.
- Restore the ESP8266 emergency free-heap threshold and pool-allocation floor from 4,096 bytes to 8,192 bytes. The two thresholds remain aligned; ESP32 and generic platform values are unchanged.
- No change to the region file format, append/repair behavior, compaction transaction order, heap-scoped compaction workspace, or renderer/scheduler behavior.

## Validation scope

Source checks verify all compaction callback call sites use the extended signature, the completed-column mask is derived from the committed snapshot table, the default progress-map filesystem scan remains disabled, and both ESP8266 heap constants equal 8,192 bytes. Host-side callback/mask logic tests and archive/patch integrity checks are included. No Xtensa cross-build or physical ESP8266 execution is claimed.
