# V63fo — Docs: ESP32 (Lolin32) roadmap
**Timestamp:** 2026-12-12 01:18 WITA (UTC+08:00)
Owner's request: the ESP32 future plans in the roadmap and DEVELOPMENT.md.
- `docs/DEVELOPMENT.md` §7 Roadmap: new "ESP32 (Lolin32)" table with status per step.
  - E0: first build and boot (the ESP32 build has not been compiled in this series).
  - E1: grey SPI by DMA (V63fm). E2: terrain generation on core 0 (V63fn).
  - E3: per-core timing. E4: more streaming work on core 0 (record decode, pyramid, save encoding).
  - E5: bigger worlds on the ESP32's RAM. E6: rendering on both cores.
  - E7: SPI Probe port. E8: S3/C3.
- §5 Next up gets "ESP32 step E0" (compile and boot V63fn on the Lolin32).
- `docs/ROADMAP.md`: an "ESP32 track" section with the same milestones and the rules carried over: block framing + STOP fix for every SPI grey transport, worker results committed by the render core, ESP8266 paths unchanged.
- No firmware change apart from the version string. Validation: `tests/ui/run.sh` rc=0.
