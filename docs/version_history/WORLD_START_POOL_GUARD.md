# World-start pool allocation guard

## Problem

V61k had two paths into gameplay that did not consistently treat pool allocation as a required initialization step. The New World menu action called `initNewWorld()` and entered `STATE_PLAYING` without checking whether the sub-chunk pool had been allocated. The shared Continue path checked `active_pool_slots` after initialization, but the pool reset routine freed the old allocation before attempting its replacement. A failed allocation could therefore leave a zero-capacity pool and a cleared world grid. The New World initializer also removed the selected save slot before attempting allocation.

## Changes

- `resetPoolAndGrid()` now returns `bool` and acquires a usable pool before mutating the active grid. A failed resize retains an existing usable allocation; a failed first allocation leaves the pool unavailable and reports failure.
- `initNewWorld()` now returns `bool`, requires LittleFS and a pool with at least 16 active slots, and allocates/resets the pool before deleting the selected save slot.
- New World menu handling enters `STATE_PLAYING` only after initialization and initial terrain streaming succeed. Configuration is saved after successful initialization.
- Continue restores the previous configuration and generator identity if pool allocation fails, and checks that initial streaming produced resident sub-chunks before reporting success.
- Camera-window relocation now checks pool reset failure before changing the active stream offsets.
- Native tests now assert the bool-returning lifecycle functions and verify that an allocation failure does not delete an existing world metadata file.

## Validation

- `g++ -std=c++11 -O2 tests/cpp/native_test.cpp -o native_test && ./native_test` — passed.
- `g++ -std=c++11 -O2 -DENGINE_SMALL_POOL tests/cpp/native_test.cpp -o native_test_small && ./native_test_small` — passed.
- Arduino firmware compilation and physical ESP8266 heap/fragmentation behavior still require validation on the target toolchain and device.

The save format and metadata layout are unchanged.
