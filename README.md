# Minespclone V59c — Global seed and versioned generation

Generator version 1. Fixed height 32 blocks, 8×8×8 subchunks. Firmware entry: `main/main.ino`. Browser laboratory uses the prebuilt `engine.wasm` from this archive. Do not mix JS and WASM across versions.

## Run

`python3 -m http.server 8000` (Windows: `py -m http.server 8000`) in the extracted folder. Open `http://localhost:8000/map.html` or `/simulator.html`. Select the terrain and decimal uint32 seed; randomization chooses the latest generator. Simulator reset replaces the browser laboratory save. Map inspection is procedural, not a view of player edits. The firmware `/admin` accepts a decimal seed for new slots; continuing restores the saved seed/preset/version. LCD new-world menu seed is hexadecimal; adjustment changes it by one and Select randomizes it. Use the admin page for exact arbitrary decimal entry. The pending seed is not an EEPROM preference; it persists in world metadata after creation/save.

## Generation and compatibility

Stable tagged seed derivation uses an unsigned 32-bit integer avalanche hash. Generator 0 reproduces V59/V59b and ignores the seed (normalized to zero in the laboratory). New world metadata stores generator and seed, and reads legacy 40-byte metadata; region files and 4-bit codec are unchanged. Previous releases cannot necessarily read newer metadata; back up the world and do not downgrade. V58b and earlier world saves remain unsupported. The LCD explicit New World command is destructive to the selected slot. Camera tokens now include seed and generator; old tokens are rejected.

## Validation

`sh build.sh`, `node generation_test.js`, `node terrain_test.js`, `node river_test.js`, `node test.js`, `node map_stats_test.js`. Native: `g++ -std=c++11 -O2 native_test.cpp -o native_test && ./native_test` (also with `-DENGINE_SMALL_POOL`). The new generation test checks 1,024 subchunks per available preset, repeats samples in reverse order, tests seed changes and uint32 max, material rules, exact HDDA/Plane 4/8/16/32 pixels and saved seed/version restoration. `generation_results.json` records measurements for seed 123456789 over X/Z -64..63. Reported low/high are the highest non-air voxel per column including water/trees. Tests do not establish universal geographical proportions.

Physical ESP8266/ESP32 compilation and deployment not verified. Interactive Chromium was blocked by the environment; browser JavaScript syntax is checked, not GUI behavior. Terrain is still generated synchronously and unmodified generated chunks are not persisted. The pool can run out and leave nonresident geometry absent; fresh vs reloaded frames can differ if camera height changes the working set. Sparse residency, persistent generated chunks, cooperative loading, visibility priority, and the 3D editor remain future milestones.

Earlier changes: `HISTORY_through_v59b.md`.
