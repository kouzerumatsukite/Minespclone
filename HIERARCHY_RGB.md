# Hierarchy RGB (V59 final UI polish follow-up)
Output mode 25, HDDA only. Uses the existing shaded occupancy colors (including their sky/fog behavior). One HDDA trace per pixel; four occupancy lookups reuse its events. Decode RGB565 channels by bit replication, average the 1³ RGB channels, then compute R=(gray+2*R2)/3, G=(gray+2*G4)/3, B=(gray+2*B8)/3 using integer division, and repack RGB565. Crosshair is drawn after compositing. Cube representative cache keys include cube size. The metric histogram is hidden. Existing output IDs are unchanged.

Apply after V59 final UI polish. Replace all included files together. No firmware changes required. Run `sh build.sh`, `node hierarchy_rgb_test.js`, `node playground_test.js`, `node native_diagnostic_test.js` and `node test_diagnostics.js`.

Validated 86,016 pixel comparisons across Plains, Riverlands, Mixed, fog on/off; crosshair and renderer guards; mock DOM selection/fallback; native renderer metric tests. Real browser visuals not tested. Existing HDDA occupancy approximation and starting-cube exclusion retained; misses use the existing sky color, not black.
