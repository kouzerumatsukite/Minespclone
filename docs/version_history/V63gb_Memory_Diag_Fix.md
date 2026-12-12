# V63gb — Memory diagnostics crash fix (Exception 3) + rename
**Timestamp:** 2026-12-12 13:40 WITA (UTC+08:00)
Owner's hardware run of V63ga: opening Others > Memory diag rebooted the board with Exception (3), EPC1 0x40218bb9 in `deviceOledScreens::titleBand`, EXCVADDR 0x402b4d30 = `renderOledMemDiag()::__pstr__` (decoded with the owner's V63ga .elf).
- Cause: V63ga passed flash strings (`platformFlashP`) straight to the text drawing code (OLED `titleBand`, `drawTextClipped`; TFT `menuTftHeader`, `menuFontTextTftRaw`), which reads RAM byte by byte; a byte read from flash faults on the ESP8266. On the host flash and RAM are the same memory, so the tests passed.
- Fix: every such text is copied to a stack buffer with `platformFlashCopy` first (OLED and TFT).
- New lint in `tests/ui/run.sh`: fails on a flash string passed straight to a RAM text function, or a table of `platformFlashP` pointers. It flags all 5 V63ga lines.
- Menu item renamed "Memory diagnostics" (owner's request); screen titles are "MEMORY".
- Owner's V63ga map: DRAM static 44,564 B (−4 B vs the old build); IRAM 32,435 B of 32,768 B (+352 B: **333 B free**); flash +4,424 B.
- Validation: source; host tests `tests/ui/run.sh` rc=0 (lint passes, snapshots updated for the new name); firmware compile and hardware run: not done for V63gb.
