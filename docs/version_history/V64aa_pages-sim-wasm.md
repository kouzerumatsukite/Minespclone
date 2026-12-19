# V64aa — Pages builds sim.wasm and sim-nosdk.wasm

**Timestamp:** 2026-12-19 07:26 WITA (UTC+08:00), merge time (assigned by tools/release_bump.py)

The Pages workflow only shipped firmware. The simulator wasm files were whatever was last committed (sim.wasm) or missing entirely (sim-nosdk.wasm, so `simulator.html?nosdk=1` failed on Pages).

Two new jobs, `build-sim-wasm` (mymindstorm/setup-emsdk, emsdk 3.1.74, `build-sim.sh`) and `build-sim-nosdk-wasm` (wasi-sdk 24, `build_sim_nosdk.sh`), upload artifacts that the `deploy` job downloads into `web/` before the Pages upload. The deployed `sim.js` + `sim.wasm` are always built from the same commit, and `sim-nosdk.wasm` is now served. Committed `web/sim.*` files are unchanged (overwritten only in the deployed site).

## Validation
- level 4 (WASM builds): both scripts run locally, sim.wasm 672906 bytes, sim-nosdk.wasm 1592561 bytes
- not yet run in GitHub Actions; first run happens after merge
