#!/bin/sh
# V63gn: web/simulator.html — the firmware UI in the browser (web/sim_main.cpp over desktop/device_host.h).
# Needs Emscripten (emsdk: em++ on PATH). Output: web/sim.js + web/sim.wasm. The render lab keeps scripts/build-wasm.sh.
set -eu
cd "$(dirname "$0")/.."
if ! command -v em++ >/dev/null 2>&1; then
  echo "em++ not found: install emsdk (https://emscripten.org) and run 'source ./emsdk_env.sh' first." >&2
  exit 1
fi
em++ -std=gnu++17 -O2 -w \
  -Itests/ui/mock -I. \
  web/sim_main.cpp \
  -o web/sim.js \
  -sMODULARIZE=1 -sEXPORT_NAME=createSim -sENVIRONMENT=web \
  -sALLOW_MEMORY_GROWTH=1 -sINITIAL_MEMORY=33554432 -sSTACK_SIZE=1048576 \
  -sFORCE_FILESYSTEM=1 -lidbfs.js \
  -sEXPORTED_FUNCTIONS=_sim_set_ram_profile,_sim_boot,_sim_step,_sim_need_restart,_sim_frame,_sim_width,_sim_height,_sim_keys,_sim_look,_sim_mine,_sim_place,_sim_pick,_sim_menu,_sim_block,_sim_serial,_sim_take_log \
  -sEXPORTED_RUNTIME_METHODS=FS,IDBFS,ccall,UTF8ToString,HEAPU8
echo "Built web/sim.js + web/sim.wasm. Serve the folder (scripts/run-webserver.bat or python -m http.server) and open web/simulator.html"
