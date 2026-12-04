# V62k — Isolated Continuation-Stack Probe Notes

## Measurement sequence
Each selected call site performs this sequence directly at the caller:

1. Read `ESP.getFreeContStack()` to preserve the watermark accumulated before this probe.
2. Call `ESP.resetFreeContStack()` to repaint the unused continuation-stack region.
3. Read the post-reset baseline.
4. Run the selected routine.
5. Read `ESP.getFreeContStack()` immediately after return.

`baseline - after` is the additional stack depth observed during the routine, to the resolution permitted by the core's 64-byte repaint safety margin. This is not a compiler-derived exact frame-size measurement.

## Probe boundaries
- `STACK_PROBE_ADMIN_SERVICE`: `serviceAdmin()`
- `STACK_PROBE_PLANE_RELEASE`: menu-path `releasePlaneLanes()`
- `STACK_PROBE_MENU_STATUS`: `menuStatusSync()`
- `STACK_PROBE_MENU_INPUT`: `updateMenuInput()`
- `STACK_PROBE_MENU_RENDER`: `renderMenuScreen()`
- `STACK_PROBE_GAME_RENDER`: `renderFrame()`
- `STACK_PROBE_LOOP_END`: scheduled and recurrent callback queues in `loop_end()`

Each stage prints its first result and any later result with a smaller post-call free region while at least 512 bytes remain. Below that threshold, formatted serial output is suppressed to avoid adding more stack pressure; the numerical result is still stored in RTC and reported on the next boot. The RTC record stores only the lowest post-call free region across completed probes, so it does not write on every frame. Its magic differs from V62j to reject old record layouts.

## Interpretation
- `prior` is the painted-stack watermark just before repainting; after the first isolated probe it is no longer a whole-boot lifetime watermark.
- `baseline` is the free painted region immediately after repainting.
- `after` is the free painted region after the measured routine returns.
- `peak_extra` is `max(baseline - after, 0)`. The core deliberately leaves 64 bytes adjacent to the active SP unpainted; shallow usage within that safety margin may not change the painted watermark.
- The after-value compares the deepest stack position reached by the routine against the stack base. Different caller-local baselines can affect comparisons, so compare both `baseline` and `after`, not only `peak_extra`.
- A crash before a post-call sample is recorded leaves the last RTC stage breadcrumb as the active probe stage; no completed measurement is claimed for that routine.

## Scope
This is diagnostic-only. It does not resize the continuation stack, alter traversal, or attempt to repair the corruption.
