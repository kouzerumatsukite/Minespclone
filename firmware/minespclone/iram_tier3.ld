/* VNEXT: IRAM tier 3 template instances (nosdk8266 only). See iram_tiers.h.
 * HDDA strips and rays with fog on and off, and the Plane Sweep SoA / AoS instances for the default plane width
 * (one 32-row mask word). Other plane widths stay in flash. nosdk8266 had about 27 KB of IRAM free at V64ag. */
    *(.literal._Z23renderStripsSpecializedILb* .text._Z23renderStripsSpecializedILb*)
    *(.literal._Z19traceRaySpecializedILb* .text._Z19traceRaySpecializedILb*)
    *(.literal._Z19renderPlaneSweepSoAILb1ELj1EE* .text._Z19renderPlaneSweepSoAILb1ELj1EE*)
    *(.literal._Z19renderPlaneSweepAoSILb1ELj1EE* .text._Z19renderPlaneSweepAoSILb1ELj1EE*)
