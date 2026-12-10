# V63dq — Scan Word and Auto
**Timestamp:** 2026-12-10 21:51 WITA (UTC+08:00)
The owner flashed V63dp (first ESP8266 build since V63co: compiled and ran) and sent Benchmark PX1-K. CPU 160 MHz, free heap 18,952 B; input 32,768 B, but only 210 B from saved logs (the rest built-in filler lines, which compress worse than real logs: 33–49% here vs 12–30% on the host corpus), so the timings matter more than the sizes. Every read-back ok; scan-w ran stable.
- Encode per 256 B block: hash tables 2.1–3.4 ms; Scan 5.6 / 6.2 / 9.0 / 13.5 ms at 256 / 512 / 1024 / 2048 B; **scan-w 4.3 / 4.2 / 5.4 / 7.1 ms** (23 / 32 / 40 / 47% less, same output; the ~40% estimate held).
- Flash write: plain text 3.7 ms per 256 B on average; PX1 blocks (about 80–120 B) 1.4–2.2 ms; LittleFS spikes of 30–74 ms in every row, close 12–20 ms (one 165 ms). A hashed PX1 session costs about the same time per byte of text as plain text (≈2.6 ms encode + 1.7 ms write vs 3.7 ms) and puts 2–3× less on flash; 2048 + scan-w is about 9 ms per 256 B (≈35 µs per text byte).
- Read-back (decode + flash read): 122–154 ms for 32 KB, about 4 µs per byte.
- Writer heap on the ESP: 1,124 B (256 + Scan) to 3,940 B (2048 + 1024 B table).
- Changes:
  - `LOG_PX1_TABLES[0]` (Scan) is now sets 0, ways 1: the word scan. Benchmark rows keep both: "scan" forces the byte scan, "scan-w" the word scan.
  - Auto may pick Scan (the V63dj exclusion is gone). Scan has the smallest writer and the smallest logs at each window, so Auto now chooses Scan with the biggest window that fits free heap / 12: on host 15 KB → 256 B, 20 KB → 512 B, 30 KB → 1024 B, 40 KB+ → 2048 B; still plain text when even 256 + Scan does not fit. At the owner's boot heap (18,952 B, budget ≈1,580 B) that is 512 + Scan (≈1,380 B) instead of 256 + 256 B table (1,380 B, the worst row of the benchmark).
- Tests: `log_limit_test` expects Auto to pick Scan, checks the menu's Scan writer uses the word scan; goldens: the Auto hints at 20,000 B free now read "window 512 B auto, table scan auto", 1,392 B, 17.2%.
- Validation: V63dp on hardware (above); V63dq source + host tests (`tests/ui/run.sh` rc=0), not yet flashed.
