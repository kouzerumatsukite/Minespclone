---
title: Pages builds per flash clock + web flasher picker
summary: Pages workflow builds nosdk8266 and nonos8266 at flash 80/40/20 MHz for every CPU frequency; manifest gets flash_mhz and the web flasher has a Flash MHz row. Workflow YAML and manifest generation checked locally, never run on Actions.
---
Pages now ships `minespclone_<ver>_{nosdk,nonos}_<cpu>mhz_f<flash>.bin` for flash 80 (APB/1, default), 40 (APB/2) and 20 (ROM default, APB/4).
`manifest.json` entries carry `flash_mhz`; the flasher shows a "Flash MHz" row for targets that have it and keeps the chosen CPU MHz when switching.
Handy for finding the fastest flash clock a given board boots at.

## Validation
- level 1 source; YAML parses, shell and manifest snippets run locally with dummy files (41 builds), flasher JS syntax-checked. Not run on Actions or in a browser.
