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
