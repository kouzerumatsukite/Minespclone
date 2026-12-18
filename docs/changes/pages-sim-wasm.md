---
title: Pages builds sim.wasm and sim-nosdk.wasm
summary: static.yml now builds the browser simulator (Emscripten sim.js + sim.wasm, WASI sim-nosdk.wasm) and deploys fresh copies to web/ on Pages. Both builds checked locally (emsdk 3.1.74, wasi-sdk 24).
---
The Pages workflow only shipped firmware. The simulator wasm files were whatever was last committed (sim.wasm) or missing entirely (sim-nosdk.wasm, so `simulator.html?nosdk=1` failed on Pages).

Two new jobs, `build-sim-wasm` (mymindstorm/setup-emsdk, emsdk 3.1.74, `build-sim.sh`) and `build-sim-nosdk-wasm` (wasi-sdk 24, `build_sim_nosdk.sh`), upload artifacts that the `deploy` job downloads into `web/` before the Pages upload. The deployed `sim.js` + `sim.wasm` are always built from the same commit, and `sim-nosdk.wasm` is now served. Committed `web/sim.*` files are unchanged (overwritten only in the deployed site).

## Validation
- level 4 (WASM builds): both scripts run locally, sim.wasm 672906 bytes, sim-nosdk.wasm 1592561 bytes
- not yet run in GitHub Actions; first run happens after merge
