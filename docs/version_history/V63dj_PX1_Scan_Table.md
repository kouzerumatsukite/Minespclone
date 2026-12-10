# V63dj — PX1 Scan Table
**Timestamp:** 2026-12-10 16:42 WITA (UTC+08:00)
The owner asked how a hash-table-less encoder would do, especially at small windows, and then to add it ("flash write is slow anyway, so cpu use better trade"). Bench on the 21 captures with `px1.h`, findMatch trying every distance in the window (nearest first), round trips exact, % of the text:

| Window | Scan (0 B) | 64×2 | 128×2 | 128×4 | Scan compares per byte (logs / random) | Worst 256 B block (steps) |
|---|---|---|---|---|---|---|
| 256 | **30.15** | 31.54 | 30.84 | 30.24 | 71 / 253 | 59,421 |
| 512 | **17.56** | 20.23 | 18.60 | 17.88 | 76 / 506 | 118,297 |
| 1024 | **14.33** | 18.55 | 15.64 | 14.77 | 113 / 1,008 | 236,569 |
| 2048 | **12.73** | 17.85 | 14.34 | 13.35 | 181 / 2,000 | 473,113 |

Scan gives the smallest logs at every window and needs no table: 1024 B window + Scan is about 1.8 KB of writer for 14.33%, against 2.8 KB for 14.77% with the 1024 B table. Host time is 2–3.5× the hashed encoder (about 0.09–0.12 us per byte of logs); an ESP8266 estimate at about 6 cycles per compare and 160 MHz is about 1–2 ms per 256 B block for logs at 1024–2048 B, worst blocks around 9–18 ms. Not measured on the ESP yet.
- `px1.h`: `sets == 0` selects the scan in `findMatch` (3-byte check, then extend; stops early once a match reaches the end of the input); `insertUpTo` keeps no table. `tableBytes(0, 0)` is 0. Format and decoders unchanged.
- `device_log.h`: `LOG_PX1_TABLES[0]` is Scan (`LOG_PX1_TABLE_SCAN`), `LOG_PX1_PERCENT` gained its column, `logPx1TableName`. Auto still picks only hashed tables, until ESP encode times are in. The writer times each block (`encUs`, `encMaxUs`, `blocks`); the session-closed serial line now gives window, table and `encode N us/block avg, M us max (K blocks)`.
- `opts.cfg` v7: table index 0 is Scan; v5/v6 table indices are shifted by one on load.
- Menu: PX1 table cycles Scan / 256 / 512 / 1024 B / Auto; value "Scan"; the live hint adds "Scan tries every distance: no table, more CPU per block."
- Tests: `px1_codec_test` round-trips Scan (synthetic log at 1024 B: 38,802 B vs 40,204 B with 128×4); `log_limit_test` records and reads back a Scan session at 2048 B, checks writer size (no table), value, hint, v7 round trip, v6 index shift, and that Auto never picks Scan. Goldens: writer +8 B for the timing fields.
- Validation: source + host tests (`tests/ui/run.sh` rc=0). Firmware compile and hardware not run.
