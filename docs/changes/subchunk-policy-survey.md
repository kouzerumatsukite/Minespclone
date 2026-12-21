---
title: Measure near full, far binary subchunk records
summary: The subchunk survey's new part 3 measures the owner's near / far rule (load full, demote far chunks to binary once neighbours confirm, promote near ones): 12×12, 212 slots, units 224 → 189 (Air) / 179 (Fog), or 155 with buried judged against generated terrain, 0.75 rebuilds/s. Measurements only; firmware unchanged.
---
`tests/cpp/subchunk_kinds_survey.cpp` gains part 3 (`./subchunk_kinds_survey policy`, about 25 s). On the V64 R0 path plus a small build, for every preset and seeds 1 and 42, every chunk loads full. A chunk more than R columns from the player whose visible IDs are at most two is demoted to a binary record, and promoted back to full when it comes near, when a visible ID it lacks appears, or, with Unknown chunks Air, when a neighbour unloads. "Visible" is judged two ways: against resident neighbours, all six of which must be loaded (the owner's "confirmed" rule), or against the generated terrain (height). The tool prints units per 100 residents, peak units with the conversion in flight, and loads, demotions and promotions per second by cause.

At 12×12 with 212 slots: today 224, binary everywhere 199, near 1 with resident neighbours 189 under Air (2.48 promotions per second, 1.79 of them from neighbour unloads) and 179 under Fog (0.72 per second), near 1 with height 155 (0.75 per second, all on approach). Exposure promotions were zero with a near ring. The table and notes are in `docs/ENGINE_EXPERIMENTS_DRAFT.md`, section 5.

## Validation
- host: `g++ -std=gnu++17 -O2 -Wall tests/cpp/subchunk_kinds_survey.cpp -o subchunk_kinds_survey -lm`, no warnings; `./subchunk_kinds_survey policy` from a scratch directory
- firmware: unchanged
