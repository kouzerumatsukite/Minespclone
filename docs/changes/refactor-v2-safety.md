---
title: Refactor v2 Phase 0 safety checks
summary: Run the host and JavaScript suites on pull requests and reject nosdk8266 IRAM growth. Record six firmware baselines and check that the UI harness detects a changed snapshot.
---
The new workflow builds Render Lab from source and runs the JavaScript tests in a scratch tree. Parity tests use the PR base engine. The cross-version test can still run against extracted historical builds. The C++ runner isolates tests that overwrite saves and leaves special build flags to the UI suite.

Host adapters now match the current storage and display interfaces. Menu ID validation covers the entries added since Wi-Fi Portal. The menu snapshots are unchanged.

The firmware job publishes a section table and fails above the V64ay nosdk8266 IRAM baseline. See `docs/REFACTOR_V2.md` for the build settings and the origin of all six reference measurements.

## Local validation

- The native desktop smoke test initialized a world and reloaded its save. The host runners cover all 36 C++ programs.
- All 48 JavaScript tests passed on Node 22 and 24. The Render Lab WASM rebuilt with Clang 19 matches the committed module.
- The nosdk8266 image built with the reference timestamp matched the published SHA-256. The size check reported 28,756 bytes of IRAM and rejected a simulated one-byte increase.
- A one-line TFT snapshot change failed the UI check on a local throwaway branch. Both unmodified snapshots matched.
- No board was flashed or tested.
