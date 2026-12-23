# V64dh — Remote and Flasher page headers match the shared theme

**Timestamp:** 2026-12-23 09:32 WITA (UTC+08:00), merge time (assigned by tools/release_bump.py)

`remote.html` marked up its header with `top-bar`, `brand` and `sub`, which `theme.css` does not style, so the title, subtitle and nav links stacked unstyled. It now uses `topbar`, `title-group` and a `Remote` badge, matching `home.html`.

`flasher.html` had a very long title that pushed the nav onto its own row. It now uses the short "Minespclone" title with a Flasher badge, a shorter subtitle and the nav on the right, like the other pages. Both pages also drop their max-width cap and fill the window.

## Validation
- level 1 source edited; level 4 not applicable. Rendered in headless Chromium only; not tested against a live device.
