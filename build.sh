#!/bin/sh
set -eu
cd "$(dirname "$0")"
clang++ --target=wasm32 -std=c++11 -O3 -nostdlib -fno-exceptions -fno-rtti -fno-builtin -Wl,--no-entry -Wl,--allow-undefined -Wl,--export-memory -Wl,--export=labTraceRay -Wl,--export=labRayInfo -Wl,--export=labRayEvents -Wl,--export=labSeed -Wl,--export=labMapSeed -Wl,--export=labWorldSeed -Wl,--export=labActivePreset -Wl,--export=labGenerator -Wl,--export=labInit -Wl,--export=labScene -Wl,--export=labPreset -Wl,--export=labVolumeField -Wl,--export=labMapField -Wl,--export=labRiverDistance -Wl,--export=labMapPreset -Wl,--export=labRender -Wl,--export=labPixels -Wl,--export=labProfile -Wl,--export=labHistogram -Wl,--export=labChunk -Wl,--export=labStorageTest -Wl,--export=labChunkEncoded -Wl,--export=labChunkPixels simulator.cpp -o engine.wasm
