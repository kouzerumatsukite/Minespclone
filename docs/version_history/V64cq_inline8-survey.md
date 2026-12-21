# V64cq — Survey inline cutoff storage on the host

**Timestamp:** 2026-12-22 03:49 WITA (UTC+08:00), merge time (assigned by tools/release_bump.py)

The host survey compares direct, palette, spare-code and wide representations across both streaming windows. Direct 5+3 with two-bit tags is the initial device prototype candidate. See [the survey](../INLINE8_SURVEY.md) for measurements and limitations.

## Validation
- Host codec and saved-edit checks and both fixed-trace surveys pass.
- Standalone Xtensa builds and espemu measurements pass. Full game and hardware validation remain pending. See [the benchmark](../ESP8266_CUTOFF_BENCH.md).
