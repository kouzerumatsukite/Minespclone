# V61p.5 — Directional menu navigation and incremental diagnostics

## Menu navigation

- TFT menu scrolling keeps the selected row at the third visible row while moving down and the second visible row while moving up. The viewport clamps at either end, including when cursor navigation wraps.
- OLED menu scrolling keeps the selected row at the lower menu row while moving down and the upper menu row while moving up. The 128×64 OLED geometry remains unchanged: 16-pixel HUD, separator, two menu rows, separator, and two information rows.

## TFT refresh behavior

- The two pinned network rows and two rolling ANSI console rows remain separate regions.
- Changes to pinned status refresh only the status rows; new log output refreshes only the two console rows. The TFT menu body is not cleared for these updates.
- Menu navigation and configuration changes still redraw the menu screen; this release does not claim per-row selection redraws.

## Configuration and memory diagnostics

- Changing Slab Pool logs the previous/new mode, the requested slot cap and estimated memory cost, and current free heap.
- The configuration log explicitly says the new cap applies on the next world initialization; it does not imply that the live pool has already resized.
- Actual pool initialization reports active/capacity slots, bytes per slot, total allocated bytes, and free heap.

## Metadata transaction scheduling

- Add cooperative yields after the temporary metadata write has been finished/closed, after verification has closed its read handle, and after the atomic rename/rollback decision is complete.
- No yield is inserted between the backup and final rename operations. Existing verification, backup, rollback, and cleanup behavior is retained.

## Validation

- All native C++ tests in `tests/cpp/` pass with `g++ -std=c++11 -O2`.
- OLED tests include both downward and upward viewport focus behavior.
- Host tests do not validate the physical TFT partial-refresh appearance, ESP8266 filesystem scheduling, target compilation, or hardware runtime. Build and flash on the target before deployment.
