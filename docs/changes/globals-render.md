---
title: Refactor Phase 5, render config globals in structs
summary: The display and output-mode globals are now `DisplayState g_display` and `OutputState g_output`; no behaviour change. Host tests pass, nosdk8266 and Arduino IRAM unchanged, espemu gameplay frame time unchanged.
---
Refactor v2 Phase 5, render module (part 1). `display_mode`, `display_oled_addr`, `display_oled_sda/scl`,
`display_wiring` and `output_on_oled` (`render/display_mode.h`) moved into `struct DisplayState` / `g_display`
(`mode`, `oled_addr`, `oled_sda`, `oled_scl`, `wiring`, `output_on_oled`). `render_style`, `oled_dither`,
`output_mode`, `output_mode_saved_oled/tft`, `oled_brightness` and `oled_invert` (`render/render_output.h`) moved into
`struct OutputState` / `g_output`. Readers updated across render, ui, app and oled, and the host tests.

Left out on purpose, because they sit in per-pixel hot paths or are interleaved with constants the struct would
have to follow: the texel cache pointers and counters (`atlas.h`), the sky and cloud state (`sky.h`), the plane
and hsweep tables, `render_row_lo/hi`, `strip_buf` and the edge/fs_err buffers. A later PR can take them if a
measurement shows no cost.

## Validation
- source written: yes
- host tests: `bash tests/ui/run.sh` and `bash tests/cpp/run.sh` pass
- firmware compile: nosdk8266 160 MHz vs main: `.text`, `.data`, `.bss` identical (flash code -144 B). Arduino ESP8266 vs main: IRAM 32,627 B both, `.data` -4 B, flash -176 B.
- emulator: nosdk image reaches gameplay in espemu with the AGENTS.md script plus one extra down press; frame time 147.8 ms vs 147.8 ms on main.
- hardware: not run.
