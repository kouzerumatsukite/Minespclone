# V63fe — Hardware: V63fd's SPI transport confirmed by capture (100 % of transactions intact); decoder snapshot fix
**Timestamp:** 2026-12-11 21:41 WITA (UTC+08:00)
Hardware: the owner's fourth capture (V63fd, 5.6 s: I2C, then SPI async at 400 kHz), decoded with `tools/analyzer_decode.py`.
- **The SPI transport works.** The panel's own decode matches what the ESP sent: **961 of 961** transactions arrive intact.
  - 426 page writes of 128 B, pages 7→0, release, park `A8 0F`, contrasts FF/80/40/20.
  - Only 2 empty START/STOPs, both from idle-boundary gaps, which the panel ignores.
  - The rebuilt panel RAM shows the same test screen as the I2C transport, plane by plane.
- Gap behaviour unchanged and handled:
  - 6818 chunks (6806 of 252 clocks); 6706 end at "SDA 0, SCL low" and 110 at idle.
  - SCL floats high in every gap, about 4 µs after the last clock.
- Speed at a 400 kHz SPI clock: the HUD shows 12 planes/s on SPI against 59 on I2C. Faster SPI clocks are the next thing to try.
- `tools/analyzer_decode.py`: the "panel got" pictures snapshot the panel RAM only at the end of complete (8-page) sent planes. A plane cut off at the end of the capture had mixed two planes into one picture.
- Validation: V63fd's SPI transport on hardware (this capture, 400 kHz, Park + Release at page 4, pages reversed); other SPI clocks and modes not yet captured. V63fe itself: source + host tests (`tests/ui/run.sh` rc=0); firmware unchanged apart from the version string.
