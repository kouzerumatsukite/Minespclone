# V62j — Continuation-Stack Watermark

## Changes
- Use the ESP8266 Arduino Core 3.1.2 public `ESP.getFreeContStack()` API; do not call undocumented continuation internals.
- Sample menu/game render entry and completion, plus the final `loop_end()` scheduler boundary; persist only newly lower high-water values.
- Rewrite the RTC record only when a sample observes a new lower free-stack watermark.
- Print the deepest matching previous-boot observation during startup.
- Keep the existing crash callback, stage breadcrumbs, storage record, and scheduler callback order unchanged.
- Leave `ESP.resetFreeContStack()` unused so measurements remain cumulative for the whole continuation lifetime.

## Interpretation
- `free high-water` is the untouched stack region remaining at the time sampled, based on the core's painted-stack scan. It is a cumulative high-water measurement, not instantaneous stack-pointer distance. Smaller values mean deeper observed stack use.
- If a crash occurs inside rendering, the recorded minimum remains the previous boundary; a post-render sample only exists if that code returns.
- `LOOP_END_DONE` is evaluated immediately after the recurrent scheduler queue returns and just before `loop_end()` exits toward the core's continuation guard check; it replaces the stored record only if the watermark is lower.

## Validation
- Source-level consistency checks and patch application checks only. No ESP8266 toolchain build or physical-device test is claimed.
