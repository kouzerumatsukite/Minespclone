# V63gj — `sram_report.py --csv`: every DRAM item
**Timestamp:** 2026-12-12 18:05 WITA (UTC+08:00)
Owner's request: list all SRAM usage.
- `tools/sram_report.py --csv FILE` writes every static DRAM item of a build, one row each: size, owner (sketch, an SDK library such as `sdk pp` / `sdk lwip2`, Arduino core, libc/libm/gcc, other library), kind (bss, data, rodata, string, noinit), name, object, the text of DRAM string literals, address and section.
- Owner's V63gh map: 1,078 items, 44,424 B, plus 308 B of alignment = 44,732 B static. By owner: SDK pp 18,613 B (Wi-Fi buffers), sketch 11,987 B (bss 7,960, strings 2,092, rodata 1,005, data 930), other libraries 3,184, SDK net80211 3,135, libc/libm/gcc 1,848, Arduino core 1,597, SDK lwip2 1,458, SDK main 1,217, SDK wpa 746, SDK phy 639. IRAM 32,439 B (329 B free).
- Shared as a Claude Sheet (Summary + DRAM items, sortable and filterable).
- Validation: tool run on the owner's V63gh map; host tests `tests/ui/run.sh` rc=0.
