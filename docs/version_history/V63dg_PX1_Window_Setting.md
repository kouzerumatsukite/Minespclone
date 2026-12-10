# V63dg — PX1 Window Setting
**Timestamp:** 2026-12-10 16:01 WITA (UTC+08:00)
The owner asked for the PX1 window to be settable (256, 512, 1024, 2048 B) after a benchmark. Benchmark on the 21 captured logs (all round trips exact):

| Window | Log size (of text) | Writer heap while recording | Decoder |
|---|---|---|---|
| 256 B | 30.24% | 1,975 B | 1,232 B (old ring) |
| 512 B | 17.88% | 2,231 B | 1,232 B |
| 1024 B | 14.77% | 2,743 B | 1,232 B |
| 2048 B | 13.35% | 3,767 B | 2,256 B |

Encode speed is about the same for all four. 1024 B stays the default.
- `px1.h`: `MIN_WINDOW` 256, `MAX_WINDOW` 2048. `EncoderCore` takes its history buffer and window at runtime (`attach`); `Encoder` keeps the fixed 1024 B store for `/files`. Header byte 5 is log2(window), 8..11; the decoder reads it, checks LZ distances against it and keeps a 2048 B ring (now 2,256 B, allocated only while reading a log or an upload).
- `device_log.h`: `LogPx1Writer` is one malloc of struct + window + CHUNK. `opts.cfg` v4 (7 B) stores the window index; v3 files load with the default. The pool-release message sizes the writer before the session restarts.
- Menu: Log storage > **PX1 window** (`MENU_ITEM_LOG_PX1_WINDOW`, id 83), cycles 256 / 512 / 1024 / 2048 B, saves options and starts a new log session when recording.
- `/files` JS decoder and `tools/px1log.py` read the window from the header (8..11).
- Tests: `px1_codec_test` round-trips all four windows, checks header byte and size order, refuses a forged header and window 4096; Python and `tests/files/px1_window_js_test.js` decode the 2048 B stream byte-exact; `log_limit_test` records a session at every window, reads it back through `LogReader`, checks the saved option and v3 fallback. OLED/TFT goldens: Log storage has one more row.
- Validation: source + host tests (`tests/ui/run.sh` rc=0). Firmware compile and hardware not run.
