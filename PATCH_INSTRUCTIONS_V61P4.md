# V61p.4 patch instructions

1. Back up the current V61p.3 project.
2. Extract this patch ZIP over the project root, preserving directory paths.
3. Rebuild the ESP8266 firmware and flash it.
4. Test the TFT menu through several pages and text labels, especially strings containing `M` and `N`.
5. If it still crashes, provide the `.elf`, `.map`, and complete serial exception dump from this exact build.

This patch changes the four glyph-offset reads from 16-bit `pgm_read_word()` accesses to two `pgm_read_byte()` accesses each. It retains the V61p.3 4-byte table alignment and V61p.2 `writePixel()` transaction fix. Host regression tests are not a substitute for ESP8266 hardware validation.
