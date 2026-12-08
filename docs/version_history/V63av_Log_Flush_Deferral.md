# V63av — gameplay log flush deferral

**Timestamp:** 2026-12-08 21:40 WITA (UTC+08:00)

See docs/CHANGELOG.md. Hypothesis: ~320 ms evictions are the LittleFS log flush charged to the eviction's `[slot] released` line. Verify with `[LOG-TIME]` (file max ms, flushes). Also prints CPU and flash MHz.
