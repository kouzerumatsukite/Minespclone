# V63gu — V64 plan revised: Spatially Aware Chunk Residency, ray-driven demand (docs only)
**Timestamp:** 2026-12-13 00:11 WITA (UTC+08:00)
Owner's request: combine the R0–R7 plan from V63gt with the ray-driven loading rule, so that ray demand is an explicit part of R3 rather than a separate feature. No code changed.

## What changed in ROADMAP.md section 8
- V64 is now called **Spatially Aware Chunk Residency**. The renderer becomes a source of demand, not only a consumer of loaded data.
- Milestone table in the owner's words, with the owner's RAM figures: R0 ~60 B, R1 18 B, R2 72 B, R4 36 B; R3, R5, R6 and R7 TBD.
- **R3** has two kinds of demand. Explicit: the protection bubble and subchunks other engine systems ask for. Ray-driven: a ray that meets an unloaded subchunk requests it, but only the first one it meets in a traversal, never farther ones; later traversals reach the next one once the nearer is loaded.
- R3 priority order: 1 player protection bubble, 2 explicit and ray-driven demand, 3 camera view cone, 4 remaining subchunks; nearest first within a class.
- **R1** only recognises and draws unknown space (Air / Fog); the 18 B bitmap records where rays first met it. Turning that into loads is R3. The two stay separate, complementary milestones.
- **Validation principle:** R0 sets the hardware baseline before behaviour changes; each later milestone measures its real ESP8266 RAM cost and is validated on host or hardware as fits it; R6 and R7 are adopted only on measurements.

## Validation
- Docs only. `bash tests/ui/run.sh` run on this commit.
