/* V64ap: IRAM tier 2 template instances (nonos8266 and nosdk8266). See iram_tiers.h.
 * Function templates are listed here by section name because GCC drops section attributes on them; non-template
 * functions use IRAM_TIER2 in the source. Patterns match both the int (nonos) and long (nosdk) manglings.
 * Plane Sweep's per-voxel lambda (81 B), called per pixel. */
    *(.literal._ZZ19renderPlaneSweepSoAILb1E* .text._ZZ19renderPlaneSweepSoAILb1E*)
