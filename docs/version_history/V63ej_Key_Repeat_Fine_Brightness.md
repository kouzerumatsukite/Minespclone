# V63ej — Finer plane brightness; Left/Right auto-repeat across the menu
**Timestamp:** 2026-12-11 14:42 WITA (UTC+08:00)
The owner asked for finer plane brightness control, and for holding Left/Right to repeat everywhere in the menu UI, the log viewers included.
- **Plane brightness** (tuning demo, Plane 0..3) now steps by **1** per press (was 8). While held it speeds up: ×1 for the first 7 repeats, then ×4, then ×16 from the 20th, so 0→255 still takes about 3 s. A fresh press starts at 1 again (`contrastStep`).
- **Left/Right auto-repeat** works like Up/Down already did: the first press acts at once, then repeats start after a 500 ms hold, every 75 ms (the existing ≥90 ms gap between menu events applies). It works everywhere the menu takes keys: settings rows, the live and saved log viewers (one page per step), the Wi-Fi keyboard and the OLED tuning demo.
  - Held keys act once only where repeating would be harmful:
    - menu settings repeat only on numeric rows (`menuRowRepeats`: seed, world size, ground, water, slab pool, chunk steps, retry steps, FOV, ray steps, brightness). Toggles, mode cycles (output mode, renderer, cache size…) and actions act once;
    - in the tuning demo, repeats apply to plane brightness, plane time, mux low/hold, precharge 1/2, osc freq and divider (`rowRepeats`). Demo, bit depth, transport, SPI speed/lines, buffering, mux mode and reset act once, because they restart the panel, start the demo world, or are toggles;
    - the Apply dialog does not repeat.
  - `menu_key_repeat` (0 = press, n = n-th repeat) reaches `handleMenuAction` and `oled2::demoInput`.
- Tests:
  - `oled2_menu_test` holds keys through `updateMenuInput` with the mock clock: a press gives +1, nothing before 500 ms, 8 repeats from 500 to 1200 ms give 7×1 + 1×4, a fresh press gives 1 again, and holding Bit depth changes it once. It also checks the repeat allowlists, and the existing brightness step expects 127.
  - `oled2_stream_test` checks `contrastStep`, the clamping at both ends with fast steps, and 1 per press.
- Validation: source + host tests (`tests/ui/run.sh` rc=0). Not yet compiled for the ESP or run on hardware.
