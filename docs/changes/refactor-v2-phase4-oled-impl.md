---
title: Refactor v2 Phase 4 - split device_oled_2bit_impl.h
summary: Pure move. device_oled_2bit_impl.h (1,427 lines) is cut into grey_spi.h, grey_i2s.h, grey_session.h and grey_demo.h in src/oled/; no code changed. nosdk8266 ELF byte-identical to the base build, OLED preview and gameplay pictures unchanged.
---
`device_oled_2bit_impl.h` keeps the macro preamble and includes four pieces in the original order:
`grey_spi.h` (wiring, session globals, SPI FIFO / Timer1 and ESP32 DMA transports), `grey_i2s.h`
(I2S + SLC DMA), `grey_session.h` (transport dispatch, panel commands, streams, start/stop, present,
`/oled2.cfg`) and `grey_demo.h` (SPI probe, gameplay body, tuning demo and lab). Each piece reopens
`namespace oled2`. Functions, variables and attributes are unchanged and in the same order.
`tools/gen_code_map.py` lists the new files (version VNEXT).

## Validation
- source: moved only; the concatenated pieces match the old file line for line (three blank separators added).
- host tests: tests/cpp and tests/ui run results in the PR.
- OLED pictures: `tools/oled_screens_preview.sh` and `tools/oled_gameplay_check.sh` output identical to the base commit (diff -r).
- firmware compile: nosdk8266 (160 MHz, flash 80, IRAM tier 3, same SOURCE_DATE_EPOCH) ELF SHA-256 identical to the base build.
- Arduino ESP8266/ESP32, WASM: not built here. Hardware: not flashed.
