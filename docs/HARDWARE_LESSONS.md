# Hardware lessons

Faults seen on a real board (or in a hardware capture) that a host test cannot show. Code comments that point to one start with `Hardware fault V63xx:` or name the version; this list says why each rule exists. Add a line here when you add such a comment. Other version tags are dropped from comments (see `AGENTS.md`).

| Fault | Version | Where | Rule |
| --- | --- | --- | --- |
| `pgm_read_word` on a 16-bit flash table faulted: boot loop, Exception 9 drawing the backspace icon and the OLED splash, Exception 3 (LoadStoreError) on a menu table read | V63aq, V63ak..V63ap, V63bq, V63bx, V63cd | `ui/keyboard_layout.h`, `ui/menu_database.h`, `oled/device_oled_screens.h` | Read 16-bit flash values as two `pgm_read_byte` calls (`kb::readU16`, `menuDatabaseReadU16`). `tests/ui/run.sh` greps for any other use. |
| A RAM string literal in the grey-row code faulted (Exception 9) | V63ey | `oled/grey_rows.h` | Copy the literal from flash (`textCopy`), not by pointer. |
| A string literal merged into the tail of a longer one sat at an odd address; GCC expanded a literal copy into 16/32-bit loads: LoadStoreAlignment, Exception 9 | V63ew | `core/text_copy.h` | Use `textCopy` / `textAppend` for literal copies. |
| Drawing code reads text from RAM; a flash string handed straight to it is a byte read from flash: Exception 3 in the Memory diag | V63ga | `tests/ui/run.sh` check | Copy first (`platformFlashCopy`, `OLED_P`). |
| `SPI.begin()` inside the TFT init sets GPIO12 to HSPI MISO; on the dual wiring that is the OLED's SCL, so the bit-banged I2C could not move it and the OLED stayed on its first frame | V63hx | `app/device_platform.h` (`displayReclaimOledPins`), `app/device_app.h` | Give the OLED pins back to GPIO after the TFT init. |

Not a fault tag, but worth knowing: the old I2S word packing in `oled/oled_2bit_i2s.h` froze the OLED on the board.
