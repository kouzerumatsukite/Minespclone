---
title: Remote page header uses shared theme
summary: web/remote.html header used unstyled top-bar/brand classes; now uses the shared topbar/title-group markup like the other pages. Checked in a headless browser screenshot only.
---
`remote.html` marked up its header with `top-bar`, `brand` and `sub`, which `theme.css` does not style, so the title, subtitle and nav links stacked unstyled. It now uses `topbar`, `title-group` and a `Remote` badge, matching `home.html`.

## Validation
- level 1 source edited; level 4 not applicable. Rendered in headless Chromium only; not tested against a live device.
