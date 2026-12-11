# V63fq — Grey lab HUD: free heap
**Timestamp:** 2026-12-12 06:36 WITA (UTC+08:00)
Owner's request: free heap visible in the OLED grey lab (gameplay already shows it).
- `device_oled_2bit_impl.h` (`demoDrawInto`): the HUD status line ends with the free heap in KB, e.g. `SPI 2b 120pl/s 24fps 23K`; if wider than 114 px the units shorten to `120p 24f`.
- Validation: source; host tests `tests/ui/run.sh` `tests/ui/run.sh` rc=0; firmware compile and hardware run: not done.
