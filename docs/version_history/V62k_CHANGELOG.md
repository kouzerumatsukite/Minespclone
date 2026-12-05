# V62k — Isolated Continuation-Stack Probes

## Changes
- Replace the V62j lifetime-only painted-stack sample with isolated per-call probes.
- Use the ESP8266 Core public `ESP.resetFreeContStack()` and `ESP.getFreeContStack()` APIs around selected routines.
- Probe admin service, plane-lane release, menu status synchronization, menu input, menu rendering, gameplay rendering, and the `loop_end()` scheduler queues.
- Capture the previous watermark, post-reset baseline, and post-call free region; report additional depth reached by the measured call.
- Keep RTC writes limited to a newly lower post-call free region; print each stage's first result and any deeper repeat when at least 512 B remain.
- Change the RTC magic and record shape so V62j lifetime snapshots cannot be misread as V62k probe results.
- Preserve renderer traversal algorithms, SPI transaction boundaries, storage behavior, and scheduler callback order.

## Validation
- Source-level consistency and RTC layout checks only.
- ZIP integrity and patch-application checks.
- No ESP8266 toolchain build or physical-device test is claimed.
