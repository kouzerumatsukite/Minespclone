# V63gl — Memory view OLED: body in line with the title
**Timestamp:** 2026-12-12 18:22 WITA (UTC+08:00)
Owner's request: on the OLED, move the left-hand contents right so they line up with the title, as on the TFT.
- OLED Memory view labels and bars now start at x 4, the same x as the title in the yellow band (`titleBand` draws at 4). They started at x 1 before. New constant `MEM_OLED_LEFT = 4` in device_mem_view.h.
- Measured on the rendered preview: the title's first lit column and each label's first lit column are both x 4. That is 3 px further right than before, not 2, because the label text has no blank column on its left.
- Values, percentages and the scrollbar stay right-aligned where they were. Bars still end at the same right edge, so they are 3 px shorter.
- Validation: host tests `tests/ui/run.sh` rc=0; OLED preview rendered for all six pages. Not compiled for or run on hardware.
