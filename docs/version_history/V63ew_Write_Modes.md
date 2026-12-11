# V63ew — Write order: native, pages forward, pages reversed
**Timestamp:** 2026-12-11 18:36 WITA (UTC+08:00)
The owner saw no difference between the two write orders and asked for three: the native write, page by page in the same direction, and page by page reversed. That way paging itself can be compared separately from the direction.
- **Write order** now cycles through three modes, each named by where the write starts on the glass:
  - **native**: one transaction, RAM page 0..7, as before;
  - **pages** forward: page by page, 0..7 (same direction as native, but with a command transaction per page);
  - **pages** reversed: page by page, 7..0.
  - With Beam Down, RAM page 0 is at the top, so the rows read "Top native", "Top pages", "Bottom pages". With Beam Up the start flips: "Bottom native", "Bottom pages", "Top pages".
- Encoding kept: `Settings::write_rev` 0 = native, 1 = pages reversed (V63et's "Reversed"), 2 = pages forward (`WriteMode`). Saved files keep their meaning; no format change.
- I2C (one `display()` band per page) and SPI (`PlaneStream::paged`, `page_rev`) both handle the forward page mode.
- Why the two orders could look alike: when the write is slower than the scan (I2C: ~2.9 ms per page vs ~1.4 ms of scan per page), the beam crosses the write front in either direction, so the bleed pattern moves but does not go away. Only a write faster than the scan, or Park+write, removes it.
- Tests: `oled2_stream_test` checks the three row texts for both beams, the cycle and reverse cycle, and the clamp. `oled2_menu_test` checks that I2C forward pages are sent as bands y = 0..56, and the ASan sweep covers all three modes.
- Validation: source + host tests (`tests/ui/run.sh` rc=0). Not yet compiled for the ESP or run on hardware.
