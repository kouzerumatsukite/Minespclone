# V61p.3 patch instructions

1. Back up the V61p.2 project.
2. Extract this patch over the project root, preserving folder paths.
3. Rebuild the ESP8266 firmware.
4. Inspect the new build's `.map` (and matching `.elf`) to verify `font_kouzuNx7_pos` is located at an address divisible by four.
5. Flash that exact build and test the TFT menu, especially the first text render and strings containing `M`.

This release is an alignment-only diagnostic experiment. It does not change the `pgm_read_word()` accesses or the V61p.2 TFT `writePixel()` transaction behavior. Do not treat the host-side alignment test as proof of ESP8266 placement or runtime success.
