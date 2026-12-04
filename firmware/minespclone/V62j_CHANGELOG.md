# V62j — Continuation-Stack Watermark

## Changes
- Added persistent continuation-stack high-water snapshots using the public ESP8266 Core 3.1.2 `ESP.getFreeContStack()` API.
- Added samples at menu/game render entry and completion, and after the `loop_end()` scheduler queues.
- Limit RTC writes to newly observed lower free-stack watermarks.
- Added previous-boot reporting and documented the cumulative high-water semantics.
- Preserved V62i renderer scheduling, SPI transaction boundaries, crash snapshots, and scheduler order.

## Validation
- Source-level validation only; no ESP8266 toolchain build or hardware test is claimed.
