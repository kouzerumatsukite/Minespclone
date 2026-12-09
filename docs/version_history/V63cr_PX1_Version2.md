# V63cr — PX1 format version 2 (PX1-K) replaces version 1

- **Timestamp:** 2026-12-10 07:03 WITA (UTC+08:00)
- **Changed:** `firmware/minespclone/px1.h` (v2 encoder/decoder), `device_files.h` (page JS encoder/decoder), `device_ui.h` (v1 log line in the viewer), `tools/px1log.py` (self-contained v2 decoder); removed `tools/px1_decoder.py`.
- **Lab:** `tools/px_lab/px1_v1.h` frozen v1 base for the generators; `px1_k_gen.py` gains `K_REL_SEARCH`.
- **Spec:** `docs/PX1_SPEC.md` rewritten for version 2.
- **Tests:** `run.sh` now runs `px1_codec_test` (ASan), the `/files` handler test and `page_test.js`; `sample_cpp.px1` regenerated.
- **Result:** logs 14.77% of the text (v1 20.01%); log writer 2,743 B, decoder 1,232 B.
- **Validation:** source ✅ · host tests ✅ · firmware compile ⬜ · hardware ⬜.
