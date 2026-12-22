/* V64ap: IRAM tier 3 template instances (nosdk8266 only). See iram_tiers.h.
 * HDDA strips and rays with fog on and off, and both Plane Sweep instances (SoA and AoS) for the default plane
 * width (one 32-row mask word), so the two layouts benchmark on equal terms. AoS is the device default renderer
 * (DEVICE_DEFAULT_RENDERER = 3). Other plane widths stay in flash. */
    *(.literal._Z23renderStripsSpecializedILb* .text._Z23renderStripsSpecializedILb*)
    *(.literal._Z19traceRaySpecializedILb* .text._Z19traceRaySpecializedILb*)
    *(.literal._Z19renderPlaneSweepSoAILb1ELj1EE* .text._Z19renderPlaneSweepSoAILb1ELj1EE*)
    *(.literal._Z19renderPlaneSweepAoSILb1ELj1EE* .text._Z19renderPlaneSweepAoSILb1ELj1EE*)
    /* Legacy 32-row sweep is hot; 64/128-row bank variants stay in flash. */
    *(.literal._Z11sweepColumnILj1EE* .text._Z11sweepColumnILj1EE*)
