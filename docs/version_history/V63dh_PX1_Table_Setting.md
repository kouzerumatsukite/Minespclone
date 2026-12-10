# V63dh — PX1 Table Setting
**Timestamp:** 2026-12-10 16:15 WITA (UTC+08:00)
The owner asked where the rest of the PX1 writer's heap goes (512 B window: table 1,024 B, window 512 B, block buffer 263 B, input chunk 256 B, pair slots 130 B, the rest under 70 B) and then for the table size as a setting. Bench on the 21 captures (2,873,283 B of text, `px1.h`, round trips exact), % of the text:

| Table | Bytes | 256 B | 512 B | 1024 B | 2048 B window |
|---|---|---|---|---|---|
| 32×4 | 256 | 31.74 | 22.04 | 21.36 | 21.23 |
| 64×2 | 256 | 31.54 | 20.23 | 18.55 | 17.85 |
| 64×4 | 512 | 30.51 | 18.45 | 15.79 | 14.96 |
| 128×2 | 512 | 30.84 | 18.60 | 15.64 | 14.34 |
| 128×4 | 1,024 | 30.24 | 17.88 | 14.77 | 13.35 |
| 64×8 | 1,024 | 30.19 | 17.79 | 14.68 | 13.34 |
| 256×4 | 2,048 | 30.18 | 17.77 | 14.61 | 13.10 |

Offered: 64×2 (256 B), 128×2 (512 B), 128×4 (1,024 B, default, as before). At equal heap a bigger window beats a bigger table; 32 sets is too few for any window; 256×4 buys 0.2% for another 1 KB.
- `px1.h`: `EncoderCore` takes the table at runtime: `attach(storage, window, sets, ways)` puts the table first in the storage, `storageBytes(window, sets, ways)`, `tableBytes`. The set index is `& (sets - 1)` (sets must be a power of two, same result as the old `%`). The fixed `Encoder` keeps a `PX1_HASH_SETS × PX1_HASH_WAYS` table inside, so `/files` output and the JS port are unchanged.
- `device_log.h`: `LOG_PX1_TABLES`, `log_px1_table_index`, `logPx1WriterBytesFor(window, table)`; the writer records its table for the release message. `opts.cfg` v5 (8 B) adds the table index; v3 and v4 files keep the default table.
- Menu: Log storage > **PX1 table** (`MENU_ITEM_LOG_PX1_TABLE`, id 84), cycles 256 / 512 / 1024 B, saves options and starts a new session while recording. The PX1 window description now says its heap figures are for the 1024 B table.
- Writer heap (host build, 64-bit pointers; the ESP is a little smaller), windows 256 / 512 / 1024 / 2048 B: 256 B table 1,256 / 1,512 / 2,024 / 3,048 B; 512 B table 1,512 / 1,768 / 2,280 / 3,304 B; 1024 B table 2,024 / 2,280 / 2,792 / 3,816 B.
- Tests: `px1_codec_test` checks the default table on an `EncoderCore` gives the same bytes as `Encoder`, and that all three tables round-trip (synthetic log at 1024 B: 49,351 / 42,902 / 40,204 B); `log_limit_test` records a session with each table, reads it back, checks the writer size, the saved option and the v4 fallback. Goldens: Log storage has one more row.
- Validation: source + host tests (`tests/ui/run.sh` rc=0). Firmware compile and hardware not run.
