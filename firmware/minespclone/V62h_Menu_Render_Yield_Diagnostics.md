# V62h — Menu Render Yield Diagnostics

## Changes
- Route the TFT font transaction boundary through `platformYield()` after `lcd.endWrite()`, removing the remaining direct `yield()` bypass in `menuFontEndTft()`.
- Add RTC-backed menu-render phase checkpoints: prepare, clear, header, title, log, items, description, and console.
- Emit throttled timing diagnostics after completed renders, including current and maximum render duration and free heap; unusually slow renders are reported immediately.
- Preserve V62g's safe platform-yield adapter, V62f compaction map-scan isolation, and existing storage diagnostics.

## Diagnostic interpretation
- A reset breadcrumb ending in one of the `MENU_RENDER_*` phases identifies the last phase entered, not necessarily the exact instruction that failed.
- `[MENU-RENDER]` timing lines are emitted only after a render completes. A reset during rendering will therefore have a phase breadcrumb but no timing line for that incomplete render.
- No renderer algorithm, font rasterizer, SPI transaction ordering, storage format, or memory allocation strategy is changed.

## Validation
- Source archive and incremental patch generated from V62g.
- Hardware build and physical ESP8266 validation remain pending.
