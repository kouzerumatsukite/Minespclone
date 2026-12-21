@echo off
rem V63gn: web\simulator.html - the firmware UI in the browser (web\sim_main.cpp over desktop\device_host.h).
rem Needs Emscripten: run emsdk_env.bat first so em++ is on PATH. Output: web\sim.js + web\sim.wasm.
cd /d "%~dp0.."
where em++ >nul 2>nul
if errorlevel 1 (
  echo em++ not found: install emsdk and run emsdk_env.bat first.
  exit /b 1
)
call em++ -std=gnu++17 -O2 -w -Itests/ui/mock -I. web/sim_main.cpp -o web/sim.js ^
 -sMODULARIZE=1 -sEXPORT_NAME=createSim -sENVIRONMENT=web ^
 -sALLOW_MEMORY_GROWTH=1 -sINITIAL_MEMORY=33554432 -sSTACK_SIZE=1048576 ^
 -sFORCE_FILESYSTEM=1 -lidbfs.js ^
 -sEXPORTED_FUNCTIONS=_sim_set_ram_profile,_sim_boot,_sim_step,_sim_need_restart,_sim_frame,_sim_width,_sim_height,_sim_keys,_sim_look,_sim_mine,_sim_place,_sim_pick,_sim_menu,_sim_block,_sim_serial,_sim_take_log ^
 -sEXPORTED_RUNTIME_METHODS=FS,IDBFS,ccall,UTF8ToString,HEAPU8
if errorlevel 1 exit /b %errorlevel%
echo Built web\sim.js + web\sim.wasm. Open web/simulator.html through scripts/run-webserver.bat.
