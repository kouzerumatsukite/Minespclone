/* V64ap: IRAM tier 3 template instances (nosdk8266 only). See iram_tiers.h.
 * HDDA strips and rays with fog on and off, and the Plane Sweep AoS instance for the default plane width
 * (one 32-row mask word). AoS is the device default renderer (DEVICE_DEFAULT_RENDERER = 3), so it keeps the IRAM
 * slot; SoA stays in flash to retain IRAM headroom for wide coordinates. */
    *(.literal._Z23renderStripsSpecializedILb* .text._Z23renderStripsSpecializedILb*)
    *(.literal._Z19traceRaySpecializedILb* .text._Z19traceRaySpecializedILb*)
    *(.literal._Z19renderPlaneSweepAoSILb1ELj1EE* .text._Z19renderPlaneSweepAoSILb1ELj1EE*)
