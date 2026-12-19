# V64ae — Pages builds per flash clock + web flasher picker

**Timestamp:** 2026-12-19 11:21 WITA (UTC+08:00), merge time (assigned by tools/release_bump.py)

Pages now ships `minespclone_<ver>_{nosdk,nonos}_<cpu>mhz_f<flash>.bin` for flash 80 (APB/1, default), 40 (APB/2) and 20 (ROM default, APB/4).
`manifest.json` entries carry `flash_mhz`; the flasher shows a "Flash MHz" row for targets that have it and keeps the chosen CPU MHz when switching.
Handy for finding the fastest flash clock a given board boots at.

## Validation
- level 1 source; YAML parses, shell and manifest snippets run locally with dummy files (41 builds), flasher JS syntax-checked. Not run on Actions or in a browser.
