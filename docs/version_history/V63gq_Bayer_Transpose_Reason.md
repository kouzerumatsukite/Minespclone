# V63gq — Why the 4x2 Bayer is transposed under V-Sweep, documented
**Timestamp:** 2026-12-12 22:19 WITA (UTC+08:00)
Owner's question: is the reason the 4x2 dither turns 2x4 under V-Sweep written down anywhere? It was not: V63dx /
V63dy only said that it is transposed.

## What was added
- `device_oled_screens.h` (comment by `bayer42Value`) and DEVELOPMENT.md (design decisions) now say why. The renderers
  interlace in different directions: HDDA and plane by row, V-Sweep by column.
- In `1 5 7 3 / 7 3 1 5`, every row holds all four thresholds, so each row field is a complete dither by itself.
- Read by columns, the same matrix splits into {1, 7} and {5, 3}, so mid tones would comb between fields while
  moving.
- Rule: the pattern's 2-long side runs along the interlace direction.

## Validation
- Comments and docs only (no code change). Host tests: `tests/ui/run.sh` rc=0.
