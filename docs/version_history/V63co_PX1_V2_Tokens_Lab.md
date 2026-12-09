# V63co — PX1 v2 token candidates (lab)

- **Timestamp:** 2026-12-10 02:04 WITA (UTC+08:00)
- **Scope:** tools and docs only; firmware unchanged except `MINESPCLONE_VERSION`.
- **Added:** `tools/px_lab/px1_v2_gen.py`, `tools/px_lab/px1v2lab.h` (generated), `tools/px_lab/px1_v2_bench.cpp`; `docs/PX1_SPEC.md` section 11; px_lab README section.
- **Result:** short LZ + two repeat-distance slots: PX1 logs 20.01% → 15.62% of the text (−22%), size-only. Sequence tokens: no gain on top of two slots.
- **Not done:** decoders (`px1.h`, /files JS, `px1log.py`), round-trip tests, format version 2.
- **Validation:** source ✅ · host tests: run.sh ✅ (unchanged firmware) · firmware compile ⬜ · hardware ⬜ (owner last flashed V63ce).
