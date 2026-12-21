# V64bi — Refactor v2 Phase 2 root layout and generated output

**Timestamp:** 2026-12-21 16:17 WITA (UTC+08:00), merge time (assigned by tools/release_bump.py)

Phase 2 keeps the owner's photo assets in `assets/`. Root build scripts move to `scripts/`, the three firmware ports move together under `platforms/`, and the PX1 benchmark moves to `tools/bench/`. Committed runtime binaries, desktop executables, old saves, archives and result dumps are removed from the working tree. GitHub Pages uploads a staged `web/`, `docs/` and `index.html` tree. The desktop workflow builds and uploads Windows executables as an Actions artifact.
