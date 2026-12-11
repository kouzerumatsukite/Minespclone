# V63fc — Tools: logic-analyzer decoder and picture rebuild (`tools/analyzer_decode.py`, `tools/un7z.py`)
**Timestamp:** 2026-12-11 21:14 WITA (UTC+08:00)
The scripts used to read the owner's two captures (V63fa, V63fb) are now in the repo, so the next capture doesn't need them rewritten. Standard library only (no numpy/OpenCV/Pillow).
- `python3 tools/analyzer_decode.py digital.7z [-o out.png] [--rot180] [--scale 3] [--list N]`
  - Input: the analyzer's CSV export (Saleae "Export Raw Data": SDA, SCL, optional SCK; absolute ISO or relative-seconds timestamps), plain or inside a `.zip` / `.7z`.
  - Splits the capture into SPI segments (SCK toggling) and I2C segments (SCK idle).
  - Decodes I2C two ways in SPI segments: **panel got** (SDA/SCL as on the wire) and **sent** (SDA/SCL sampled just before each SCK rise = the stream as the ESP clocked it out, without the gap glitches).
  - Rebuilds the pictures:
    - replays the transactions into a simulated SSD1306 RAM;
    - groups the data writes into planes (pages from the `22 p p` headers, inferred from the page order where a header is corrupt);
    - labels each plane by its `81` contrast, repairing lost labels from the contrast cycle;
    - stacks the last complete set into a grey picture.
  - "Panel got" is the panel RAM, snapshotted at the end of each sent plane.
  - Report:
    - the transaction mix per segment;
    - SPI clock and chunk lengths;
    - gap lengths, the (SDA, SCL) state after each chunk's trailing SCK fall and whether SCL floats high in the gap;
    - how many sent transactions reached the panel intact;
    - empty START/STOPs and line changes at the same instant.
  - Writes one PNG: a row per segment (grey + each plane; for SPI both "sent" and "panel got"). `--rot180` turns the pictures upright for the lab's C8h/mirrored writes.
- `python3 tools/un7z.py archive.7z out_dir`: minimal 7z extractor (LZMA, LZMA2, copy; no BCJ, no encryption), also used by the decoder for `.7z` input.
- Checked on both captures:
  - V63ez capture: I2C clean; SPI 112 of 449 sent transactions intact (25 %), 9 empty START/STOPs.
  - V63fa capture: I2C clean; SPI 10 of 270 intact (4 %), 1556 empty START/STOPs, SCL rising in 1912 of 1912 gaps about 4.0 µs after the last clock.
  - The rebuilt pictures match the earlier hand-made ones.
- No firmware change apart from the version string. Validation: source + host tests (`tests/ui/run.sh` rc=0) + the tool run on both captures here. V63fb is still not compiled for the ESP or run on hardware.
