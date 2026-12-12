# V63ge — PX1 window "Off": plain text logs, no compressor heap
**Timestamp:** 2026-12-12 15:24 WITA (UTC+08:00)
Owner's request (step 2 of 3): make logs plain .txt to free the compressor's heap.
- Log storage > PX1 window now cycles 256 / 512 / 1024 / 2048 B, Auto, **Off**. Off: every new session is `/logs/session_NNNNNN.txt`, no PX1 writer is allocated (`logPx1Choose` returns false; the serial log says "PX1 window Off: this session is plain text").
- The live hint on the row says so with the free heap; the static description mentions Off. Memory view > Log shows the window setting.
- `/logs/opts.cfg` version 8 can store Off (index count + 1); v3–v7 files load as before and cannot carry Off.
- Next: V63gf log compress / recompress / uncompress with the progress screen.
- Tests: `log_limit_test` saves and reloads Off, checks a session is .txt with no writer and its text, and that a v7 file with the Off index falls back to Auto; menu snapshot updated for the new description.
- Validation: source; host tests `tests/ui/run.sh` rc=0; firmware compile and hardware run: not done.
