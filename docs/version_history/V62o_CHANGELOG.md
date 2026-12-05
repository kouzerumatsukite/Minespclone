# V62o — 8 KiB ESP8266 Pool Heap Floor

- Reduce the ESP8266 emergency free-heap threshold from 10 KiB to 8 KiB so voxel-pool streaming can use more of the available DRAM before emergency eviction begins.
- Remove the additional 4 KiB allocation margin on ESP8266. The pool allocator now targets an 8,192-byte free-heap floor instead of the previous effective 14,336-byte floor.
- Add a shared pool-allocation helper that checks the floor both before and after `malloc()`. The post-allocation check accounts for allocator metadata and rejects/frees a candidate if the actual free heap would fall below 8 KiB.
- Preserve the existing 32 KiB emergency threshold and 36 KiB allocation floor on ESP32, and preserve the previous 10 KiB emergency threshold plus 4 KiB allocation margin on other non-ESP8266 targets.
- Keep the existing descending fallback sequence (24, 20, 16 slots, etc.) and fail-safe behavior. Auto mode can select a larger target from the newly available budget; an explicitly configured `max_pool_slots` remains a deliberate cap. No world format, save/compaction behavior, renderer algorithm, or pool-slot sizing changes.

## Expected ESP8266 sizing example

With 19,440 bytes free and 344 bytes per sub-chunk:

- Automatic budget: `(19,440 - 8,192) / 344 = 32` slots.
- In Auto mode, 32 slots request 11,008 bytes, nominally leaving 8,432 bytes before allocator overhead.
- The allocator accepts that candidate only if `ESP.getFreeHeap()` after `malloc()` still reports at least 8,192 bytes. Otherwise it frees the candidate and tries the next smaller pool size.
- If the saved configuration explicitly requests 24 slots (as implied by the earlier `target 24` log), 24 remains the cap until the Pool Preference is returned to Auto; the lower floor makes that 24-slot allocation feasible but does not silently override a manual preference.

Validation: source-level floor and fallback tests, allocator-helper host harness, archive integrity, and patch dry-run/application. No Xtensa cross-build or physical ESP8266 execution is claimed.
