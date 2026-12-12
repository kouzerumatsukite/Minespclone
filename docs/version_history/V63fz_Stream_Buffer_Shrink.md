# V63fz — SPI stream buffer 2,539 B → 1,778 B
**Timestamp:** 2026-12-12 11:36 WITA (UTC+08:00)
Owner picked option 3 (shrink the grey stream buffer).
- The 480 B setup slot is gone: `sendSetup` builds the clean state + setup on the stack (133 B) and sends it as 3-5 transactions of up to 12 command bytes, cut only between commands (`ssd1306CommandLen`, `setupChunkLen`). It is sent only at session start and on setup changes.
- Every slot is now its real worst case at 80 MHz (the START/STOP/idle holds grow with the clock): head 84 B, tail 35, mux pulse 63, start line 56, unpark 84, page header 119. Caps moved to `oled_2bit_core.h`.
- Bug fixed (from V63fw): the 63 B head slot was too small at 40 and 80 MHz with the mux pulse and start line (70/84 B), so those settings were refused ("do not fit the stream buffers"). Both are above the panel's 11.43 MHz limit.
- Correction: the unpark is sent with every plane (Park/Park+write), so it stays in the buffer; I had said otherwise.
- Heap: stream buffer 1,778 B (−761 B). 4-bit SPI: 4,082 B single, 7,410 B async double (plus allocator overhead).
- Tests: every slot fits at every listed SPI clock; the setup chunks cover the list, cut at command boundaries, and reach a simulated panel as the same command bytes.
- Validation: source; host tests `tests/ui/run.sh` rc=0; OLED tests clean under ASan/UBSan; firmware compile and hardware run: not done.
