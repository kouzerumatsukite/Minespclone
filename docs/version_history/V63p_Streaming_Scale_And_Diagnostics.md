# V63p - Streaming failure handling at scale, diagnostics, heap/stack audit

Built on the V63o working copy. Renderer untouched. Baseline V63n zip untouched.

## Why
Stress testing V63o (4-entry failure table) showed it does not scale: with the 8 nearest chunks
failing, 0 of 92 healthy chunks loaded in 300 s (12,000 failed reads); the same with 16, 32, and with
the 64 chunks of one damaged 4x4 region file. Cause: nearest-first scheduling + 4 attempts per tick;
once more failing chunks than (table size + steps per tick) sit nearest the player, every step lands
on a failing chunk and the table entries displace one another. Enlarging the table only moves the cliff.

## Changes (world.h and device_platform.h, plus tests/docs)
* Failure state is now one byte per ring column (`world_fail[][]`, bits 0-3 = that sub-chunk's last
  load failed, bit 4 = last eviction save of the column failed). O(1) test in the scan, ring-shift safe
  (cleared with the column that is replaced), 36 B on ESP8266 (replaces the 96 B tables).
* Failed chunks leave the nearest-first scan. A single slow retry lane retries ONE failed chunk per
  interval, round-robin; interval doubles 1 s -> 30 s on a failed retry; a successful retry resets it
  and makes the next one due immediately (a repaired region recovers in a few seconds).
* Decode errors: re-read once inside the same attempt; if still undecodable, regenerate clean (not
  dirty; record kept on flash until an intentional save replaces it). Stateless; no table entry.
  (V63o: first failure backed off, second regenerated. Behavior change, justified by the stress data.)
* Storage errors: never regenerate; chunk waits in the retry lane.
* The retry lane may use at most 2 of a normal 4 load steps per call, so recovery of many chunks after a
  repair cannot take the whole budget from healthy loads.
* Failed eviction saves: column is skipped for victim selection; blocks expire as a group after 30 s
  (M failing columns cost at most M save attempts per 30 s).
* Diagnostics (`MINESPCLONE_STREAM_STATS`, auto-on with test hooks): aggregated counters only, no
  per-event logging. Printed as `[STREAM]` lines by `worldPoolDiagReport()` and `set chunks status`.
  Counters: load failures by result, decode re-read ok / regenerations, failed-set marked/cleared/peak,
  retry attempts/success/backoff doublings/current interval, evictions by reason, failed victim saves,
  victim skips, heap-low pauses, scheduler steps total/healthy/retry, heap-probe min-free and max
  per-load drop, and (ESP8266) minimum free cont stack. Without the flag: no counters, no code.
* Heap-low policy unchanged from V63o (pause + rate-limited warning, no eviction).

## Results (desktop, 100 ms ticks, 4 loads per tick)
| scenario | V63o | V63p |
| --- | --- | --- |
| 8 / 16 / 32 nearest chunks fail (storage) | 0 healthy loaded after 300 s, 12,000 failed reads | all healthy loaded within 5 s, ~45 failed reads in 300 s |
| 32 nearest fail (decode) | 0 healthy after 300 s | all healthy within 5 s, 32 regenerated |
| whole 64-chunk region file fails | 0 healthy after 300 s | all healthy within 5 s; 77 failed reads in 300 s |
| region repaired after 90 s outage | n/a | all 64 chunks back in 2.6 s |
| 32 / 64 failed chunks repaired at once | n/a | back in 1.6 s / 3.2 s; max 2 retries and 3 load attempts per tick; a healthy chunk requested at repair loads on the next tick |
| 4 consecutive X+Z ring shifts with failing chunks inside, on edges and in replaced columns | n/a | tracked count == failing chunks in window after every shift; no healthy chunk missing; full recovery after repair |
| 12 columns with failing flush | n/a | 12 save attempts in 10 s, clean victims still evicted |

## Heap / stack findings
* Engine's own load path: 0 allocations for a generated chunk; flash-record path 6 desktop allocations
  (std::ifstream, not LittleFS), peak 344 B, net 0. Engine statics (region cache, scratch) are allocated
  once. Desktop numbers do not transfer to LittleFS.
* Static stack frames (x86-64, -O1; ESP8266 will be smaller): loadSubChunkResult 1040 B (raw[256] +
  staged SubChunk 344), scanDetailedImpl 544, snapshotLookup 160, readStoredSubchunk 144 ->
  ~1.9 KB depth on desktop; saveOneDirtySubChunk 1184 B on the eviction path. platformLogImpl (device_ui.h)
  adds ~392 B of its own buffers. Stack, not heap, is the likelier hazard on ESP8266's ~4 KB stack.
* Log path cost per chunk line: Serial.print, optional flash append + flush (log recording), and a heap
  copy per connected WebSocket client (`ws_server.textAll`).
* Existing StorageOperationRecord diagnostics do not sample heap.
* New `[STREAM] io-probe` line (device_platform.h, only with MINESPCLONE_STREAM_STATS): free heap sampled
  immediately after each `LittleFS.open` and after each read, while the File object is still alive:
  opens, minimum sampled free heap, max net drop per open, max net drop per read. It reports NET heap
  change at the sample point (what an open File holds), not peak transient allocation: a buffer that is
  allocated and freed inside a single call is not seen. Treat it as a lower-bound estimate of LittleFS cost.

## Not verified
* No ESP8266/ESP32 compile or flash was possible; `ESP.getFreeContStack()` probe and the device_platform.h
  io-probe are untested on hardware (device_platform.h could not be compiled natively at all).
* Corrupted-record preservation (no flash writes on regeneration, replaced only by an intentional save)
  is covered by `realCorruptRecord` against a real on-disk record, not only by hooks.
* LittleFS transient allocation per open/read is not measured; needs the on-device run below.
* Heap-low threshold policy deliberately not changed.

## On-device measurement recipe
Build with `-DMINESPCLONE_STREAM_STATS`. Spawn, walk/fly across several window shifts, run once with a
WebSocket client connected and once without, once with log recording on. After each run `set chunks
status` and compare `heap-probe min-free`, `max-load-drop`, `min-free-stack`.
