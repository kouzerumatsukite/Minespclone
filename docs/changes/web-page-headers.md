---
title: Remote and Flasher page headers match the shared theme
summary: web/remote.html and web/flasher.html headers; remote.html header used unstyled top-bar/brand classes; now uses the shared topbar/title-group markup like the other pages. Both pages also drop their max-width cap and fill the window. Checked in a headless browser screenshot only.
---
`remote.html` marked up its header with `top-bar`, `brand` and `sub`, which `theme.css` does not style, so the title, subtitle and nav links stacked unstyled. It now uses `topbar`, `title-group` and a `Remote` badge, matching `home.html`.

`flasher.html` had a very long title that pushed the nav onto its own row. It now uses the short "Minespclone" title with a Flasher badge, a shorter subtitle and the nav on the right, like the other pages. Both pages also drop their max-width cap and fill the window.

## Validation
- level 1 source edited; level 4 not applicable. Rendered in headless Chromium only; not tested against a live device.
