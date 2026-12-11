# V63fa — Fix: SPI transports corrupted by SCL floating high between FIFO chunks (found in the owner's capture)
**Timestamp:** 2026-12-11 19:55 WITA (UTC+08:00)
Hardware: the owner's logic-analyzer export (`digital.csv`, 8 MS/s, SDA/SCL/SCK, 3.59 s), decoded here.
- **I2C transport part (0–1.5 s): clean.**
  - 1615 transactions decode correctly. It ran Park with Release at page 4: per page `21 00 7F 22 p p` + 128 B (LovyanGFX's band writes, pages 0..7 in order, so `display(0, 8·p, 128, 8)` does address memory pages as assumed), the release `81 c A8 3F` after page 3, and the park `A8 0F`.
  - Contrast cycle FF/80/40/20 (4-bit); 16.0 ms per plane.
  - LovyanGFX's I2C changes SDA within one sample (≤125 ns) of SCL falling, below the datasheet's 0.3 µs hold, but it decodes and the panel accepts it.
- **SPI transport part (1.5–3.6 s, 400 kHz): 378 of 515 transactions arrived corrupted.** Examples: `21→20`, `7F→7E`, `81→80`, `3F→3E`, `0F→0E`, 129-byte data transactions.
  - Cause: between two FIFO transfers the ESP8266 stops driving MISO (= SCL), and the pull-up takes it **high about 2.75 µs after the last clock**, until the next transfer drives it again (~8.8 µs). The capture has such an SCL rise in nearly every gap.
  - Chunks used to end on an ACK phase with SCL low, so every gap added a clock pulse: bit slips and flipped low bits. The earlier V63ee probe bursts all ended high, so it did not show there.
- **Fix:** every point where a FIFO transfer can end now has SCL high, so the float-high only stretches a clock-high phase (valid I2C). MOSI (= SDA) keeps its level between transfers.
  - Command transactions (PhaseWriter): each bit is one 4-phase group — (SDA unchanged, SCL low), (bit, low), (bit, high), (bit, high) — and so is the ACK slot. START, STOP and the bus-free time are padded to whole groups with SCL high. Command bits are 4 phases instead of 3 (commands are ~1 % of the stream).
  - Data bytes (`expandByte`, still 7 stream bytes = 28 phases): (0,low), 8 × [(b,low),(b,high),(b,low)], (0,low), (0,high), (0,high). They start and end in the ACK-high state; chunks split data only between bytes. Tables: `data_head[2]`, `nibA[16][3]`, `nibB[8][3]` (74 B).
  - The SDA hold after every SCL fall is still at least one phase; START/STOP/bus-free still meet the datasheet minimums (V63em timing test, all clocks).
  - SPI buffers grew for the longer command transactions (heap, SPI sessions only): head 160 → 256 B per plane, page header 128 → 160, unpark 72 → 112, pulse 64 → 96, start line 48 → 80, setup 320 → 480.
- Tests: `oled2_stream_test` checks, at several clocks and both line orders, that every command builder's bytes and every data unit end with SCL high. It also runs a plain, a pulse/start-line and a paged park/release stream with **a simulated SCL-high gap after every 64-byte chunk**: they decode to exactly the same transactions with no I2C violations. All earlier stream, decode and timing tests pass with the new encoding.
- Validation: source + host tests (`tests/ui/run.sh` rc=0). The cause is confirmed from the hardware capture; the fix is not yet compiled for the ESP or run on hardware. A new capture of the SPI transport should decode cleanly.
