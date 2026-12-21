---
title: Default Plane AoS renderer back in IRAM on nosdk8266
summary: nosdk8266 tier 3 IRAM now holds the default Plane AoS instance instead of SoA (IRAM 26,008 to 25,640 B); View Distance docs corrected.
---
PR 93 moved `renderPlaneSweepAoS<true,1>` out of `iram_tier3.ld` to bring
nosdk8266 IRAM back under the baseline, keeping the SoA instance instead.
Plane AoS is `DEVICE_DEFAULT_RENDERER`, so the default renderer ran from
flash. This swaps the two: AoS runs from IRAM and SoA from flash. IRAM use
drops further. Arduino and nonos8266 builds do not read tier 3 and are
unchanged.

`docs/VIEW_DISTANCE_PRESETS.md` now names AoS as the default and says the
window width is editable only in Custom.

## Validation

- nosdk8266 160 MHz / 80 MHz flash, `IRAM_TIER=3`: IRAM 26,008 B before,
  25,640 B after. `nm` shows `renderPlaneSweepAoS<true,1>` in IRAM
  (0x4010xxxx) and `renderPlaneSweepSoA<true,1>` in flash.
- Host tests: `bash tests/ui/run.sh`, `bash tests/cpp/run.sh`.
- Frame time on hardware or espemu: not measured.
