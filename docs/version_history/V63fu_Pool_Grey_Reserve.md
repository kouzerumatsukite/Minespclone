# V63fu — Pool leaves room for grey OLED gameplay
**Timestamp:** 2026-12-12 07:21 WITA (UTC+08:00)
Owner's report: with grey gameplay on, Play Game > Continue sized the pool first (Auto: all heap minus the 9,728 B floor on the ESP8266); the grey planes and stream buffer were allocated on the first gameplay frame out of that floor, so grey failed ("ON (failed)") or pushed streaming into swap mode.
- `world.h`: `world_pool_display_reserve_hook`; `resetPoolAndGrid` asks it before sizing the pool and adds the bytes to the Auto-target reserve and to the floor `tryAllocatePoolBuffer` keeps (manual pool sizes too). Logs `[Pool] holding N B for grey OLED gameplay`.
- `device_oled_2bit_impl.h`: `gameplayHeapReserve()`: 0 unless the OLED-only display, grey gameplay on, not server mode and no grey session running (the lab's game demo already has its buffers). Otherwise (sets × bits − 1) planes of 1,024 B, + stream buffer for SPI, + hidden-plane scratch for I2C with Show plane hiding a plane, + ESP32 DMA chunks if not allocated yet; 16 B allocator overhead per block. A world start clears an earlier "ON (failed)" (fresh try).
- Examples: 2-bit I2C 1,040 B; 4-bit I2C 3,120 B.
- Test: `tests/ui/oled2_menu_test.cpp` checks the reserve per case and that an Auto pool gets fewer slots with grey gameplay on.
- Validation: source; host tests `tests/ui/run.sh` rc=0; firmware compile and hardware run: not done.
