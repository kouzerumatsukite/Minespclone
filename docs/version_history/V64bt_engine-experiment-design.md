# V64bt — Explore adaptive subchunk storage and renderer experiments

**Timestamp:** 2026-12-21 21:03 WITA (UTC+08:00), merge time (assigned by tools/release_bump.py)

The proposed terrain survey measures which visible subchunks can use a lossless half slot. The draft also covers flash cache admission, symbol placement, scanline visibility and safe changes between representations.

## Validation
- Checked the proposed record sizes and indexing assumptions against the current pool layout.
- Documentation only. Implementation and device measurements remain open.
