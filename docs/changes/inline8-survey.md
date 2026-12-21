---
title: Survey inline cutoff storage on the host
summary: Compare 8-bit cutoff encodings and column records on the host and in standalone ESP8266 benchmarks. Game firmware remains unchanged.
---
The host survey compares direct, palette, spare-code and wide representations across both streaming windows. Direct 5+3 with two-bit tags is the initial device prototype candidate. See [the survey](../INLINE8_SURVEY.md) for measurements and limitations.

## Validation
- Host codec and saved-edit checks and both fixed-trace surveys pass.
- Standalone Xtensa builds and espemu measurements pass. Full game and hardware validation remain pending. See [the benchmark](../ESP8266_CUTOFF_BENCH.md).
