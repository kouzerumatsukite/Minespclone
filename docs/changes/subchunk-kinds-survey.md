---
title: Survey subchunk block kinds for the voxel pool budget
summary: Host survey of block kinds per subchunk across every preset and the R0 path (engine experiment 5, steps 1 and 2): a binary record saves about 12 % of pool units, a uniform state about 1 %, an implicit bedrock floor with binary about 26 %. Measurements only; firmware unchanged.
---
`tests/cpp/subchunk_kinds_survey.cpp` counts the distinct block IDs in each 8×8×8 subchunk, air included, for generated terrain (every preset, five seeds) and for the subchunks resident over the V64 R0 path plus a small build (5×5 / 149 slots, 9×9 / 76 slots, 12×12 / 212 slots, seeds 1 and 42), weighted by time resident and split by what the renderer read each frame. It estimates pool units in 120-byte units under today's packed / extended records, the PR 105 binary record, a 0-unit uniform state, an implicit bedrock floor and two visible-ID-only records.

At 12×12 and 212 slots, 27 % of resident data subchunks have at most two IDs, 0.8 % are uniform solid and 23 % are extended. Units per 100 resident data subchunks: today 223, binary 196, uniform state 221, implicit floor 207, floor and binary 165, visible IDs with neighbours and binary 158. The results and what they mean for the pool design are in `docs/ENGINE_EXPERIMENTS_DRAFT.md`, section 5.

## Validation
- host: `g++ -std=gnu++17 -O2 -Wall tests/cpp/subchunk_kinds_survey.cpp -o subchunk_kinds_survey -lm`, run from a scratch directory (about 1 min); no warnings
- firmware: unchanged
