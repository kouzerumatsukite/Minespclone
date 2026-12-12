# V63gt — Roadmap brought up to date; V64 chunk residency plan (docs only)
**Timestamp:** 2026-12-13 00:01 WITA (UTC+08:00)
Owner's request: bring the roadmap up to date and make V64 the next plan. No code changed; the version moves
because every delivered change bumps it.

## Roadmap status parts, checked against the source and DEVELOPMENT.md
- **V62:** what the source shows today (residency states per subchunk, 344 B slab pool, ring window), with a pointer to section 8.
- **V63:** active line, main at V63gs; the live state lives in DEVELOPMENT.md. V63n is now called the last archive baseline.
- **V63o–q:** compiled for the ESP8266 and running since the V63o–q merge (the roadmap still said "candidate");
  the retry lane and stream stats have not been seen on hardware yet. ESP32 compile pending.
- **ESP32 track:** state on V63gs (nothing compiled; E1 syntax-checked, E2 host tests) and how V64 relates to it.
- **D / W series:** the device simulator (V63gn, V63gr) recorded outside the D and W numbering; an open question
  about the W2 numbering clash, left for the owner.
- **SSD1306 / input:** display detection, OLED-only gameplay, grey OLED pointer to 11b; new input devices list
  (Wi-Fi keyboard, web controller, USB host V63gm host only).
- **/files:** Stage 1 verified on hardware (V63r), Stage 2 host-tested (V63bm, V63bo), Stages 3–4 planned.
- **Section 11:** status table and priorities redone; **11b:** grey OLED now in the firmware, with what the owner
  confirmed (Park+write, SPI transport up to 11.43 MHz) and what is not confirmed yet (Mux high, grey gameplay
  after the RAM changes).
- V67 and V70 notes: overlap with /files Stage 3, and the PX2 Python prototype.

## V64 plan (ROADMAP section 8)
Milestones, each with what it touches, its RAM cost on the ESP8266 and how it is validated:
- **R0** residency metrics and a hardware baseline (flashed before anything changes behaviour).
- **R1** unknown is not air: not-yet-loaded subchunks no longer render as air (setting Air / Fog, Air by default).
- **R2** column summaries and empty prediction (exhaustive host test against the generator).
- **R3** view- and demand-aware load order.
- **R4** visibility-aware eviction.
- **R5** ring-shift coordination (outgoing edge saved ahead of the shift).
- **R6** shared uniform slabs and **R7** a hierarchy above the subchunk, both as measure-first experiments.

## Validation
- Docs only. `sh tests/ui/run.sh` (header version check) run on this commit.
