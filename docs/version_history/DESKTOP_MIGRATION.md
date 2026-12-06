# Native desktop migration — D0 through D5

This migration is tracked independently of firmware release numbering. The concise milestone status is maintained in [`../CHANGELOG.md`](../CHANGELOG.md#native-desktop-migration-d0d5).

## D0 — Native engine adapter

Verified native Windows/UCRT64 C++17 build without Arduino or SDL2. World initialization and spawn preload succeeded; framebuffer hash `f0855823` was recorded; persistence save/reload restored voxel `(20,12,20)` as block `7`.

## D1 — SDL2 presentation frontend

SDL2 presents the shared engine RGB565 framebuffer using nearest-neighbor scaling and preserved aspect ratio. User testing confirmed resizing/presentation behavior and console output after explicitly selecting the Windows console subsystem with `-mconsole`. The milestone is mostly verified.

## D2 — Desktop input

WASD movement and mouse look have been reported working. Mining and placement requests are wired through the engine input/physics interface but still need validation. Escape does not yet transition to `device_ui`; it currently exits or releases capture. The intended behavior is to enter the shared main menu and suspend gameplay, with resume returning to the existing world.

## D3 — Desktop runtime

The SDL2 frontend has initialization, an update/render loop, and resource cleanup. Full lifecycle validation and scheduling across gameplay/menu states remain outstanding.

## D4 — World persistence

Integrate native save/load with the desktop runtime, including new-world creation, continuation, and safe save on quit. D0 proves the adapter's persistence round-trip, but desktop integration is not yet verified.

## D5 — Desktop UI

Bring the remote-control/browser UI concepts into the native desktop interface, reusing shared UI logic rather than duplicating menu behavior.

## Status discipline

A milestone is not considered verified merely because code is present. User-observed behavior, build results, and automated tests should be recorded separately where applicable.
