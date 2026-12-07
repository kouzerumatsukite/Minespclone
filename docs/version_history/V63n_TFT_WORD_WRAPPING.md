# V63n — TFT description word wrapping

## Scope

Corrects the TFT variable-length description renderer so ordinary words are kept intact when wrapping to the next line.

## Behavior

- Before drawing a space, the renderer measures the following visible word.
- If that word fits on a full line but not in the remaining space, it starts the word on the next line.
- Spaces at a wrap boundary are discarded, avoiding indentation at the start of the new line.
- ANSI CSI/SGR sequences are ignored during measurement and continue to be parsed by the normal rendering pass.
- A word wider than the entire description area retains the previous character-level fallback, preventing an infinite line overflow.
- Explicit newlines remain supported; OLED rendering and console/HUD layout are unchanged.

## Validation

- `menu_database_test`: PASS.
- `menu_tft_descriptors_test`: PASS after updating its expectation to match the current compact single-paragraph descriptions (the test no longer requires explicit newline characters).
- Source comparison confirms `device_oled_menu.h` is unchanged from the supplied V63m baseline.
- ESP hardware compilation and on-device visual validation remain pending.
