# V63fj — Grey gameplay follows the output mode's dither; 8x8 Bayer removed; bigger Apply choices; ▲▼ hint in the lab HUD
**Timestamp:** 2026-12-11 23:06 WITA (UTC+08:00)
Owner's requests.
- **Grey (OLED Special Mode) uses each output mode's own dither between neighbouring grey levels.** Before, every mode was dithered with the 4x4 Bayer.
  - A tone falls between two of the 2^N levels, and the fraction past the lower level is compared with the mode's threshold at (x, y) (`deviceOledScreens::greyLevelMode`).
  - **Threshold:** plain bands, 4 at 2 bits.
  - **2x2 Bayer:** 4 thresholds between each pair of levels. **4x4 Bayer:** 16.
  - **4x2 / 2x4 Bayer** (transposed while V-Sweep renders, as on 1-bit): 4, at ranks 1, 3, 5, 7 eighths.
  - **Blue Noise:** 256.
  - **FS Dither:** Floyd–Steinberg to the nearest of the 2^N levels (`greyDiffuseRow`, same carry rules as the 1-bit rows).
  - Threshold compares the raw luma, the others the mild gamma, both as on 1-bit. Brightness and Invert apply.
  - The style modes (Block ID, Shade, Grid, Silhouette, Vox Bounds/Edges, Distance) use their dither the same way.
- **8x8 Bayer removed** from the OLED output modes (13 now):
  - Blue Noise, 4x4 Bayer, 2x2 Bayer, Threshold, Block ID, Shade, Grid, Silhouette, Vox Bounds, Vox Edges, FS Dither, Distance, 4x2 Bayer. The default stays 4x4 Bayer (index 1).
  - Block ID, Shade and Distance used the 8x8 and now use the 4x4.
  - Saved settings: EEPROM display marker 0x5E for the new list. A 0x5D (old list) index is converted on load: 8x8 → 4x4, later modes one down.
  - `tools/oled_modes_sheet.py` and `output_modes_sheet.py` name lists updated.
- **Apply settings? dialog:** Yes / No / Cancel in the KouzuNx7 font (was Nx6), centred as one row with 8 px between the boxes; the selected box is 11 px tall.
- **Tuning HUD:** a small ▲ ▼ at the right end of the second line, under the value, hints that Up/Down change it (the status text is clipped 14 px earlier). The Apply dialog's HUD has none.
- SRAM: the V63fi build (owner's map) measures 44,576 B static DRAM (+4 against V63fh: the Show plane byte in the four Settings copies).
- Tests:
  - `bayer42_test`: for 1..4 bits and every mode, a tile only mixes two neighbouring levels and never steps back as the grey rises, black/white are solid, and threshold makes exactly 2^N plain bands. At 1..2 bits the partial tiles per step are 2x2: 3, 4x4: 15, 4x2/2x4: 3.
  - `oled2_menu_test`: grey FS rows average to their tone (±6 of 255) at 4 greys.
  - `display_detect_test`: every old (0x5D) index converts, names and count are checked, saves write 0x5E.
- Validation: source + host tests (`tests/ui/run.sh` rc=0); dialog and HUD checked on a host render; not compiled for the ESP here.
