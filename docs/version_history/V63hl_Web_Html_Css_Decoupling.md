# V63hl — Web HTML/CSS decoupling cleanup

**Timestamp:** 2026-12-16 02:30 WITA (UTC+08:00)

## Summary
Extracted inline `<style>` blocks out of the four web pages (`web/doc.html`, `web/map.html`, `web/renderlab.html`, `web/simulator.html`) into a shared `web/theme.css` plus per-page stylesheets (`web/doc.css`, `web/map.css`, `web/renderlab.css`, `web/simulator.css`), removing ~1,900 lines of inline CSS from the HTML files without changing page layout or visual behaviour.

## Files
- Added: `web/theme.css`, `web/doc.css`, `web/map.css`, `web/renderlab.css`, `web/simulator.css`
- Updated: `web/doc.html`, `web/map.html`, `web/renderlab.html`, `web/simulator.html`

## Verification Status
- **Source written & browser-checked:** Web pages load their decoupled stylesheets cleanly; firmware and engine unchanged.
