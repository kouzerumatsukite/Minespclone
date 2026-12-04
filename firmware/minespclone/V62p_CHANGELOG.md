# V62p — Experimental 4 KiB ESP8266 Heap Floor

- Lower the ESP8266 emergency free-heap threshold and pool-allocation free-heap floor from 8,192 bytes to 4,096 bytes.
- Keep both thresholds aligned. The pool allocator therefore does not accept a pool that immediately leaves the streamer below its own emergency-eviction threshold.
- Preserve the pre-allocation budget check, post-`malloc()` free-heap check, and descending four-slot fallback down to the existing 16-slot minimum. A failed or oversized allocation is still rejected; existing pool state is not discarded to make room for a replacement.
- Leave ESP32 and generic/non-ESP8266 thresholds unchanged. No pool-slot size, world format, storage/compaction behavior, renderer algorithm, or scheduler behavior changes.

## Expected ESP8266 sizing example

With 19,440 bytes free and 344 bytes per sub-chunk:

- Auto budget: `(19,440 - 4,096) / 344 = 44` slots.
- 44 slots request 15,136 bytes, nominally leaving 4,304 bytes before allocator metadata.
- The allocator accepts that candidate only if `malloc()` succeeds and the measured free heap after allocation remains at least 4,096 bytes. Otherwise it frees the candidate and tries 40, then 36, and so on, down to 16 slots.
- A nonzero saved `max_pool_slots` remains a manual cap. For example, a configured value of 24 still requests 24 slots; select Pool Preference Auto to let the new 4 KiB budget determine a larger target.

This is an intentionally aggressive experiment. A 4 KiB floor is not a universal ESP8266 minimum and does not guarantee that later Wi-Fi, WebSocket, filesystem, or other transient allocations will succeed. Runtime heap telemetry and the post-`malloc()` check remain important. Fragmentation can still make a large allocation fail even when total free heap is sufficient.

Validation: source-level constant and sizing checks, host-side allocator-policy harness, archive integrity, and patch dry-run/application. No Xtensa cross-build or physical ESP8266 execution is claimed.
