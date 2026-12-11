# V63fb — Fix: SPI chunks cut only between 7-byte blocks that survive the ESP8266's end-of-transfer glitch
**Timestamp:** 2026-12-11 21:03 WITA (UTC+08:00)
Hardware: the owner's second capture (V63fa, SPI async, 400 kHz, 1.76 s), decoded here. V63fa did **not** fix the SPI transport: the panel still received mostly garbage. That capture shows the whole end-of-transfer behaviour; V63fa had a wrong model of it.
- **What the ESP8266 does after every FIFO transfer** (1910 of 1911 gaps):
  - On the trailing SCK fall both MOSI and MISO go **low**.
  - About 3 µs later MISO (= SCL) is released and the pull-up takes it high.
  - The next transfer drives it again.
- So every gap is: SDA → 0, SCL low, SCL high. V63fa ended chunks with SCL high, so the gap still added a full extra clock (low, then high again). The slips now hit other bits: the panel's late ACKs pull SDA low inside the next byte (`21`'s last bit, STOP seen after `20 00`), and the panel decoded 1556 empty transactions.
- **Fix: the stream is built from 7-byte blocks (28 phases), and chunks end only between blocks (63 B).** Every block boundary is one of two kinds:
  - **Inside an ACK:** the stream is at "SDA 0, SCL low" and the next phase is "SDA 0, SCL high". The gap's own SCL rise is then the intended clock (and if a gap is too short to float, the next chunk makes the same rise). Its SDA 0 is the ACK, which the panel also pulls low.
  - **Bus idle** (after a STOP): a stray START and STOP with no byte, which the panel ignores.
- **Block layout:**
  - Byte unit, for every I2C byte (address, control, command, data): (0,H)(0,H) = the previous ACK's clock-high, or (1,H)(0,H) = idle + START for the first byte; then 8 × [(prev,L)(b,L)(b,H)]; then (b0,L)(0,L).
  - STOP block: (0,H) × STOP setup, then (1,H) to the block end, plus idle blocks if the bus-free time needs them.
  - `expandByte` uses 7 small tables (24 B, indexed by bit pairs) that equal the writer's byte unit for all 256 values.
- **FIFO load:** the bits after the chunk are written as 0, so the trailing-edge state is the same whatever the FIFO held before. `spiSendRaw` sends 63-byte pieces and the bus-idle preamble is one block.
- **Timing:**
  - The START hold is one phase (inside the first unit) and SCL high is one phase per bit: within the datasheet up to a 1.6 MHz SPI clock, beyond it as fast as the bits themselves (as before).
  - STOP setup and bus-free time still follow the clock (V63em). The 3-phase data bits make one plane 7280 stream bytes, as before.
- **Tests (`oled2_stream_test`):**
  - Every builder's output is whole blocks with only safe boundaries, at several clocks and both line orders. The tables match the writer.
  - Plain, pulse/start-line and paged park/release streams are decoded with the **measured gap after every chunk**, modelled 4 ways (both edge orders, with and without the float). They decode to exactly the same transactions. Line changes at the same instant happen only at idle boundaries without the float, where they are harmless.
  - The V63em timing test now allows the one-phase START hold above 1.6 MHz.
- The capture's SPI part decodes, as sent (sampled before each SCK rise), to the same test screen as its I2C part, apart from the panel's ACK pull-downs. What the panel stored is still torn, as in the first capture (`capture2_decoded.png`).
- Validation: source + host tests (`tests/ui/run.sh` rc=0). The gap behaviour is taken from the hardware capture; the fix is not compiled for the ESP and not run on hardware yet.
