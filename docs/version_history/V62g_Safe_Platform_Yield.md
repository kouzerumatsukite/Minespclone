# V62g — SYS-Safe Platform Yield

- Continues from V62f Compaction Map Scan Isolation.
- Changes the shared `platformYield()` adapter on ESP8266 from `yield()` to
  `esp_yield()`.
- Includes `<coredecls.h>` explicitly for the ESP8266 `esp_yield()` declaration.
- Retains ordinary `yield()` on ESP32 and other supported non-ESP8266 targets.
- Keeps V62f's skipped compaction progress-map scan and diagnostic contexts.
- Does not replace direct `yield()` calls in the main Arduino loop or TFT font
  rendering; this patch is deliberately scoped to the shared cooperative-yield
  callback used by storage, region indexing, codecs, and renderer helpers.
- `esp_yield()` schedules the Arduino continuation in SYS context and only
  suspends when the core says continuation suspension is allowed. This avoids
  the `__yield()` panic, but does not make long synchronous SYS work
  asynchronous or guarantee that every watchdog risk is solved.

Test with the same V62f save/continue/new-world workload. Compare panic records,
watchdog resets, storage breadcrumbs, and whether the world save completes.

No firmware compilation or physical ESP8266 test is claimed from this
workspace.
