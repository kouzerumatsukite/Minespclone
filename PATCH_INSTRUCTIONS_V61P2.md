# V61p.2 patch instructions

1. Make a backup of your current V61p.1 project.
2. Extract this patch over the project root, preserving the folder paths.
3. Rebuild the ESP8266 firmware and test the menu after the splash.

The TFT font pixel callback now uses LovyanGFX `writePixel()` while its explicit `startWrite()` transaction is active. This is a targeted fix for the reported first-text crash, not a confirmed hardware diagnosis.

If the Exception 3 remains, please provide the exact build's `.elf` and `.map` files (Arduino IDE build cache) so the stack addresses can be symbol-decoded. Do not use an ELF from a different build.
