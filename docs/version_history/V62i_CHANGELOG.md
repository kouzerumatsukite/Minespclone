# V62i — Cooperative Render Boundaries

## Changes
- Route all main-loop scheduler calls through `platformYield()` instead of calling `yield()` directly.
- Add post-yield menu/game checkpoints and renderer-mode RTC breadcrumbs.
- Close LovyanGFX write transactions before yielding in the classic scanline, vertical sweep, and both plane-sweep renderers.
- Add bounded cooperative checkpoints during vertical-sweep slab traversal and plane-sweep major-axis traversal.
- Preserve V62f compaction map-scan isolation, V62g safe platform-yield adapter, and V62h menu-render diagnostics.

## Validation
- Source-level patch validation only. No ESP8266 toolchain build or physical-device test is claimed.

## Diagnostic interpretation
- `LOOP_MENU_YIELD` followed by `LOOP_MENU_RESUMED` confirms the menu scheduler call returned.
- `GAME_RENDER_HDDA`, `GAME_RENDER_VERTICAL_SWEEP`, or `GAME_RENDER_PLANE_SWEEP` identifies the active renderer branch if a reset occurs during rendering.
- `GAME_RENDER_DONE` confirms `renderFrame()` returned.
- A storage `IN-FLIGHT` record remains independent evidence and should be correlated with the stage and EPC, not treated as proof by itself.
