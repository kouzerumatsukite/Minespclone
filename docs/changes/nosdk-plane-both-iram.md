---
title: Both Plane Sweep layouts in nosdk8266 IRAM; IRAM check at 32,768 B
summary: nosdk8266 tier 3 IRAM now holds both Plane Sweep SoA and AoS (default width), so the two layouts benchmark on equal terms (IRAM 29,952 B). The CI IRAM check now fails only past the full 32,768 B.
---
Before, only `renderPlaneSweepAoS<true,1>` (the device default) ran from
IRAM on nosdk8266, so an SoA benchmark also measured flash fetches. Both
instances are now listed in `iram_tier3.ld`. Arduino and nonos8266 don't read
tier 3 and are unchanged.

nosdk8266 IRAM (160 MHz CPU, 80 MHz flash, `IRAM_TIER=3`) goes from 25,648 B
to 29,952 B, which leaves 2,816 B of the 32 KB.

`tools/fw_sizes.py` used to fail on any IRAM growth over the V64ay baseline
(28,756 B). At the owner's request it now fails only when IRAM use passes the
full 32,768 B; the job summary still shows the change against the baseline
and adds an IRAM free row. `tools/fw_baseline.json` is unchanged.

## Validation

- Firmware compile: nosdk8266 builds; `nm` shows both
  `renderPlaneSweepSoA<true,1>` and `renderPlaneSweepAoS<true,1>` at
  0x4010xxxx (IRAM). `python3 tools/fw_sizes.py` passes at 29,952 B.
- `python3 -m unittest discover -s tests -p fw_sizes_test.py` passes, with
  cases at 32,768 B (passes) and 32,769 B (fails).
- Frame time in espemu or on hardware: not measured.
