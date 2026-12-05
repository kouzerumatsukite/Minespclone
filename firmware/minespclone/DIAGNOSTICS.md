# ESP8266 crash diagnostics (V62c)

## Serial output

At boot, the firmware prints the previous reset reason and the last valid RTC stage:

```text
[BOOT] Reset reason: Hardware Watchdog
[BOOT] Reset info: ...
[CRASH] Previous boot 4 stopped during MENU_RENDER (12)
[CRASH] No matching software postmortem snapshot; use reset reason + last stage
[TRACE] Stage: BOOT
```

Stage messages are emitted only when the stored stage changes. The main loop does not print continuously.

## RTC storage

The diagnostics use ESP8266 RTC user memory through `ESP.rtcUserMemoryRead/Write`:

- RTC user-memory offset 32 (byte 128): 124-byte compact crash record.
- RTC user-memory offset 64 (byte 256): 16-byte stage breadcrumb.
- The first 128 bytes of user RTC memory are intentionally avoided because the ESP8266 Arduino OTA bootloader may use them.

The breadcrumb stores a boot sequence, stage ID, and checksum. It is updated only at setup milestones, application-state changes, and actual menu redraws.

## Software postmortem

`custom_crash_callback()` overrides the weak callback in ESP8266 Arduino Core 3.1.2. The core has already emitted its normal exception/software-WDT stack report before this callback runs. The callback does not call Serial, allocate memory, use Wi-Fi, touch the display, or yield.

It stores exception registers, the active stage, and up to 16 words from the supplied stack range. On the next boot, the snapshot is printed if its boot sequence matches the previous breadcrumb.

## Hardware watchdog limitation

A hard hardware-WDT reset can restart the chip without running the Arduino postmortem callback. In that case, no reliable stack snapshot is available; the reset reason and last RTC stage breadcrumb are the forensic clues. The RTC contents may also be lost after a full power cycle.


## V61z finer-grained checkpoints

Wi-Fi startup now records separate RTC stages around disconnect, sleep-mode setup,
persistence configuration, radio mode selection, SoftAP startup/IP lookup, STA
startup, WebSocket setup, HTTP route registration, and `http_server.begin()`. A
separate `WIFI_SERVER_READY` marker confirms that the HTTP begin call returned.

The early main loop also records quiet checkpoints around WebSocket client cleanup,
STA status polling, admin servicing, camera-command handling, splash waiting, and
menu service/input, and the splash/menu yield points. These frequent checkpoints update RTC user memory without
printing each transition to Serial, so repeated loop iterations do not flood the log.

The next boot's `[CRASH] Previous boot ... stopped during ...` line should identify
the last checkpoint reached before a hardware watchdog reset. It identifies the
last boundary, not necessarily the exact instruction within that function.


## V62a splash yield return + heap snapshots

The splash branch now writes `LOOP_SPLASH_YIELD` immediately before `yield()` and
`LOOP_SPLASH_RESUMED` immediately after it returns. A reset reported at the first
stage means the post-yield marker was not reached; a reset reported at the second
means control returned from `yield()` and the reset happened later in that path.

A compact checksummed heap snapshot is stored in RTC user memory at word offset 68
(byte offset 272), separate from the existing crash and stage records. Samples are
taken on both sides of the yield boundary, throttled independently to at most once
per second per side. On the next boot, the firmware prints the most recent matching
sample with free heap, largest free block, and derived fragmentation percentage.
Fragmentation is calculated as `100 - (largest_free_block * 100 / free_heap)`; it
is an estimate from those two measurements, not a separate allocator counter.

## V62b scheduler hand-off diagnostics

The splash branch now records `SPLASH_SNAPSHOT_DONE` after its post-yield RTC
heap snapshot function returns. The sketch also provides a strong `loop_end()`
override for ESP8266. Core 3.1.2 declares its own `loop_end()` as a weak alias
to `__loop_end()`, whose default body runs these calls in order:

1. `run_scheduled_functions()`
2. `run_scheduled_recurrent_functions()`

V62b preserves that exact order while recording the following quiet RTC stages:

- `APP_LOOP_RETURNED`: entry to `loop_end()`, proving the sketch's `loop()`
  function returned.
- `LOOP_END_SCHEDULED`: immediately before the one-shot scheduled-function queue.
- `LOOP_END_SCHEDULED_DONE`: the one-shot queue returned.
- `LOOP_END_RECURRENT`: immediately before the recurrent scheduled-function queue.
- `LOOP_END_DONE`: both queues returned.

Interpret the last RTC stage as the last boundary reached, not as a guaranteed
faulting instruction. If the last stage is `LOOP_END_DONE`, the remaining core
wrapper after `loop_end()` (continuation guard, serial-event processing, or the
final scheduling call) becomes the next area to isolate.

These additional breadcrumbs perform RTC writes at scheduler boundaries on
each loop return. They are intended as temporary diagnostics and can add some
runtime overhead; remove or reduce them after the watchdog location is found.


## V62c admin-service diagnostics

The main loop now records `LOOP_ADMIN_RETURNED` immediately after `serviceAdmin()`
returns. Inside `serviceAdmin()`, quiet checkpoints bracket the mailbox read,
pending-command dispatch (with separate stage IDs for world start/save/stop,
engine configuration, Wi-Fi configuration, and world toggle), the status-update
throttle, status formatting, and status publication.

The diagnostics also retain two additional checksummed RTC heap snapshots: one
near the start of `serviceAdmin()` and one immediately after it returns. These
are stored separately from the splash snapshots and printed at boot as
`[MEM-ADMIN] Before` and `[MEM-ADMIN] After`. Each side is throttled independently
to at most one sample per second. If a reset occurs inside the service, the
pre-service sample remains available while the post-service sample reflects
the last successful return.

The stage identifies the last persisted boundary, not necessarily the exact
instruction that caused a reset. The diagnostic RTC writes add temporary runtime
overhead; remove the extra stages and heap samples after the fault is isolated.


## V62d — LittleFS operation diagnostics

V62d preserves V62c's RTC reset breadcrumbs, heap snapshots, admin snapshots, and
ESP8266 scheduler hook. It adds one checksummed RTC record at byte offset 368
for the most recent LittleFS operation. The record is written immediately before
and immediately after each instrumented operation, so a reset during an API call
leaves a `phase=IN-FLIGHT` record. A completed call leaves `phase=COMPLETED` with
its result and elapsed microseconds.

Instrumented operations include file open, read, write, size, seek, flush, close,
exists, mkdir, remove, rmdir, rename, and region-directory open/next. Directory removal and dirty-file discovery are instrumented too. The record includes
the active save context, requested byte count (where applicable), result, a short
path prefix, path hash, and a secondary path hash for rename.

Save contexts distinguish metadata preparation/write/flush/read-back/commit,
region append scan/write/finish, and region compaction scan/write/finish/verify/
commit. `File::flush()` and `File::close()` on this ESP8266 core do not return a
status value; V62d records their entry, completion, and duration, but cannot infer
a success code from those void APIs.

On the next boot, look for `[STORAGE] Last op:`. `IN-FLIGHT` means the last
operation entered but did not record its return. `COMPLETED` means the operation
returned; the subsequent reset may have happened later. This is a diagnostic
record, not proof that the operation itself caused the reset.

The additional RTC writes add diagnostic overhead. Use V62d to localize the
problem, then remove or disable this instrumentation for a normal release.

## V62e — quiet compaction LCD experiment

`MINESPCLONE_DIAG_QUIET_COMPACTION_LCD` defaults to `1`. During
`regionstore::compactWorld()` progress callbacks, V62e retains the same
`mapFileStatuses()` LittleFS reads but skips map painting and progress-bar/text
updates to the TFT. Cancellation polling, progress tracking, and `platformYield()`
remain active. The display is refreshed after compaction returns.

This is the primary isolation experiment: it removes the progress callback's
TFT SPI transactions while preserving its additional LittleFS map-status reads.
Set the macro to `0` for the original behavior and an A/B comparison.

A second switch, `MINESPCLONE_DIAG_SKIP_COMPACTION_MAP_SCAN`, defaults to `0`.
Set it to `1` only for a second-stage test that also skips those progress-only
LittleFS map-status reads. This distinguishes LCD/SPI interaction from the
extra filesystem reads. Neither setting changes LittleFS's own flash read path.

This is an experiment, not a claimed fix for instruction-cache corruption.
Keep the V62d RTC crash and storage-operation records so the failing operation
can still be compared. The sketch archive does not include the installed
ESP8266 Arduino core, so no instrumentation was added inside `flash_hal_read()`
or `ESP.flashRead()`.


## V62f — compaction progress-map isolation

`MINESPCLONE_DIAG_SKIP_COMPACTION_MAP_SCAN` now defaults to `1`. This skips
the progress callback's optional `mapFileStatuses()` reads while preserving
cancellation polling, progress accounting, and yielding.

If the scan is re-enabled (`0`), its storage operations use the separate
`REGION_COMPACT_PROGRESS_MAP` context. The previous compaction context is
restored after the callback's map work, including when callbacks occur during
compaction write or verification.


## V62j — continuation-stack high-water snapshots

V62j samples `ESP.getFreeContStack()` at menu-render entry/completion, game-render
entry/completion, and after the ESP8266 `loop_end()` scheduler queues. The
deepest checksummed observation is stored at RTC user-memory word offset 109 (byte
offset 436), immediately after the 68-byte storage-operation record. This
leaves the OTA-reserved first 128 bytes untouched and keeps the new record
inside the 512-byte RTC user-memory area.

At the next boot, `[STACK] Deepest observed:` reports the phase, sample time, and
free high-water bytes. The record is updated only when a sample observes a
smaller free value, avoiding an extra RTC write on every unchanged frame. The
`loop_end()` checkpoint is still evaluated on each return even when it does
not replace the persisted deepest observation. Core 3.1.2 implements this API by scanning the painted
continuation stack from its base until the first word that is no longer the
stack-fill marker. It therefore reports the deepest stack usage observed
since continuation-stack initialization (or since an explicit repaint), not
the instantaneous free space at the moment of the call. Do not interpret it
as a precise per-function stack frame size. V62j does not call
`ESP.resetFreeContStack()`, because preserving the whole-boot high-water mark
is more useful for this investigation.

The samples are boundary measurements. A failure inside a render routine
will leave the pre-render sample as the most recent one unless execution
returns far enough to store the post-render sample. A `[STACK]` value near
zero is strong evidence of near-exhaustion, but a comfortable value does not
exclude non-stack memory corruption or a write that bypasses the painted
region. The final `LOOP_END_DONE` sample is the closest sketch-side sample
before the core's continuation guard check; it does not instrument the core
check itself.


## V62m — outermost continuation-stack measurement

V62l attempted nested `ESP.resetFreeContStack()` probes. Repainting the stack in a
nested scope invalidates the enclosing scope's paint baseline, so nested
`baseline` and parent `after` values must not be compared as independent
measurements. V62m allows only the outermost active probe to repaint and record
an isolated sample. Inner scopes update the RTC stage breadcrumb only; a fault
therefore retains the most specific phase name while the root probe measures
the complete caller path.

V62m also moves the region-index scratch record/table and compaction transaction
buffers out of the continuation stack into guarded static workspaces. This
reduces automatic stack use without changing the region-file layout or the
scan/write/verify/commit operation order. The workspaces reject re-entry while
in use; the current firmware executes these storage operations serially.

## V62q — restore the "Saving world..." progress display

`MINESPCLONE_DIAG_QUIET_COMPACTION_LCD` now defaults to `0`, restoring the
normal TFT progress text and bar during `regionstore::compactWorld()` callbacks.
The label continues to show `Saving world... N%` as compaction advances.

`MINESPCLONE_DIAG_SKIP_COMPACTION_MAP_SCAN` remains at `1`, so the callback
still avoids the optional `mapFileStatuses()` LittleFS reads and map-cell
painting. Only the progress text/bar is restored; no extra progress-map scan is
reintroduced. Set `MINESPCLONE_DIAG_QUIET_COMPACTION_LCD` to `1` for the prior
quiet-display experiment.

This changes UI feedback only. Record append behavior, quit-only compaction,
heap-scoped compaction workspace, cancellation polling, storage transaction
ordering, and yielding are unchanged.


## V62r — restore green compaction-map filling without a filesystem scan

After a region's snapshot transaction commits, `regionstore::compact()` derives a
16-bit occupied-column mask from the snapshot offset table already in its heap
workspace. The completion callback paints those occupied XZ columns green. Empty
columns remain black. This avoids the old progress callback's `mapFileStatuses()`
read of the committed snapshot. `MINESPCLONE_DIAG_SKIP_COMPACTION_MAP_SCAN` stays
at `1` by default; optional yellow in-progress overlay painting remains behind
that diagnostic opt-in.

V62r also restores both ESP8266 `EMERGENCY_FREE_HEAP_BYTES` and
`POOL_ALLOCATION_FREE_HEAP_FLOOR_BYTES` to 8,192 bytes. ESP32 and generic
platform thresholds are unchanged.

## V63d — spawn safety preload and residency-aware collision

World startup now resolves a 3×3 horizontal spawn area before entering gameplay.
Look for `[WORLD] Spawn preload begin`, `[WORLD] Spawn preload READY`, or
`[WORLD] Spawn preload FAILED`. A failed preload includes the global chunk
coordinates, residency state, and available pool slots; the menu remains active
so Start/Create can be retried. The normal player-centered streamer fills the
wider view after gameplay starts.

Voxel reads are collision-safe by residency: only `RESIDENT_DATA` exposes voxel
contents. `UNLOADED`, `LOADING`, and `RESIDENT_EMPTY` return air, so unknown
terrain cannot behave as an invisible wall. This also means an unloaded floor
cannot support the player; the spawn preload is the startup safety measure, and
runtime streaming remains responsible for keeping the nearby working set ready.
