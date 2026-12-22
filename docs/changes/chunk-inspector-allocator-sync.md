---
title: Sync chunk inspector allocator switches
summary: The Render Lab Chunk inspector exposes opt-in binary-pool and inline-slab switches and always reports all live allocation format counts.
---
The Chunk inspector's loading feature mask now carries the binary pool and inline slab allocator switches in bits 10 and 11. Flipping either button in Render Lab updates the live WASM engine state and reads the state back on the next draw.

The pool RAM details now show inline slab, binary, compact and extended resident counts consistently, including zero counts and a 120-byte binary-record fallback for older WASM snapshots.

## Validation
- source written: Render Lab simulator allocation controls and WASM feature-mask synchronization.
- host tests: `bash tests/ui/run.sh` and `bash tests/cpp/run.sh` passed.
- native build: `bash desktop/build.sh` passed.
- WASM build: CI handles the Pages WASM build.
- firmware compile: not run for this Render Lab-only patch.
