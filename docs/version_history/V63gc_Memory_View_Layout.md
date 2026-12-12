# V63gc — Memory view layout (owner's tweaks)
**Timestamp:** 2026-12-12 14:46 WITA (UTC+08:00)
- Title "MEMORY VIEW" on both displays.
- OLED rows use the TFT's names (Free heap, Largest block, Lowest free): name left, value right-aligned before the %, % at the right edge; bottom line "Stack N B" left, "Frag N%" right (was "Stk").
- TFT: "Peak free:" left with its value right-aligned; "Stack N B" left, "Frag N%" right-aligned.
- Host preview: `memory_view_preview_V63gc.png`.
- Validation: source; host tests `tests/ui/run.sh` rc=0; firmware compile and hardware run: not done.
