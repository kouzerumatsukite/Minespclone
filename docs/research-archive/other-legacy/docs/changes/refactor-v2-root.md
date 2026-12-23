---
title: Refactor v2 Phase 2 root layout and generated output
summary: Build scripts and firmware ports have stable homes. Generated browser binaries and Windows executables are produced by Actions.
---
Phase 2 keeps the owner's photo assets in `assets/`. Root build scripts move to `scripts/`, the three firmware ports move together under `platforms/`, and the PX1 benchmark moves to `tools/bench/`. Committed runtime binaries, desktop executables, old saves, archives and result dumps are removed from the working tree. GitHub Pages uploads a staged `web/`, `docs/` and `index.html` tree. The desktop workflow builds and uploads Windows executables as an Actions artifact.

The desktop artifact workflow runs on Linux and Windows-compatible build scripts retain their platform-specific flags.
