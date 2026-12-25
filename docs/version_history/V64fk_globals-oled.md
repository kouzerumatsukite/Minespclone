# V64fk — Refactor Phase 5, oled demo globals in one struct

**Timestamp:** 2026-12-25 16:28 WITA (UTC+08:00), merge time (assigned by tools/release_bump.py)

Refactor v2 Phase 5, oled module (part 1). In `oled/grey_demo.h`, 20 file-scope variables (SPI probe
`probe`, `probe_t0`, `probe_last`, `probe_rounds`; tuning demo `demo_row`, `dialog`, `dialog_sel`, `demo_dirty`,
`demo_frame`, `demo_last_cycle`, `demo_before`; game demos `game_world`, `game_pool_owned`, `game_world_demo`,
`game_failed_demo`, `game_last_demo`, `game_yaw0`, `game_renders`, `game_rng`, `game_saved_player`) moved into
`struct DemoState` / `g_demo`. `tests/ui/oled2_menu_test.cpp` reads `oled2::g_demo.*`. The I2S/SPI transport
state, ISR and DMA flags, the I2C park state and the SSD1306 configuration are untouched; why is in
`docs/REFACTOR_V2.md`.

## Validation
- source written: yes
- host tests: `bash tests/ui/run.sh` and `bash tests/cpp/run.sh` pass
- firmware compile: Arduino ESP8266: IRAM 32,627 B unchanged, `.data` -8 B, `.bss` +16 B, flash -112 B. nosdk8266: `.text` identical, `.data` -8 B, `.bss` +8 B.
- emulator: nosdk image with the OLED-only wiring reaches gameplay. The probe, tuning demo and game demos were not run there (the host menu test covers them).
- hardware: not run.
