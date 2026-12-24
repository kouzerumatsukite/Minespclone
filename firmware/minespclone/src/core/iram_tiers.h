#pragma once
// V64ap: IRAM tiers. Code runs from IRAM without flash iCache misses (a miss stalls the CPU 1.9 us at an 80 MHz
// flash clock, 3.8 us at 40 MHz). Each ESP8266 build has a different amount of IRAM left, so hot code is marked with
// the lowest tier whose builds have room for it:
//
//   tier 1  IRAM_ATTR / ENGINE_IRAM  every ESP8266 build (Arduino ESP8266: about 50 B left at V64ag, so add nothing)
//   tier 2  IRAM_TIER2               nonos8266 and nosdk8266 (nonos8266: about 3.7 KB left at V64ag)
//   tier 3  IRAM_TIER3               nosdk8266 only (about 27 KB left at V64ag)
//
// A tier above the build's level expands to nothing, so the function stays in flash there.
// GCC drops section attributes on function templates (traceRaySpecialized<> and renderStripsSpecialized<> were
// marked ENGINE_IRAM but sat in flash on every build), so template instances are listed by their mangled section
// names in iram_tier2.ld / iram_tier3.ld instead; nosdk8266/build-nosdk.sh and nonos8266/build-nonos.sh include the
// files up to the build's tier inside the IRAM .text output section.
//
// MINESPCLONE_IRAM_TIER overrides the level (build scripts: IRAM_TIER=1|2|3), e.g. IRAM_TIER=1 for an A/B run.
#ifndef MINESPCLONE_IRAM_TIER
#if defined(MINESPCLONE_NOSDK)
#define MINESPCLONE_IRAM_TIER 3
#elif defined(MINESPCLONE_NONOS)
#define MINESPCLONE_IRAM_TIER 2
#else
#define MINESPCLONE_IRAM_TIER 1
#endif
#endif

#if defined(ESP8266) && defined(IRAM_ATTR) && MINESPCLONE_IRAM_TIER >= 2
#define IRAM_TIER2 IRAM_ATTR
#else
#define IRAM_TIER2
#endif
#if defined(ESP8266) && defined(IRAM_ATTR) && MINESPCLONE_IRAM_TIER >= 3
#define IRAM_TIER3 IRAM_ATTR
#else
#define IRAM_TIER3
#endif
