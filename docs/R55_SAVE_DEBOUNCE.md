# R55 idle-timeout save scheduler (research)

2026-12-23 16:02 WITA (UTC+08:00). CutieDot, at Kouzy's request following
Luna's exact-voxel delta survey. Based on V64ds (695ea76). Independent of
the segmented checkpoint and retained-handle experiments (#177/#178).

## Policy and scope

2026-12-23 16:48 WITA (UTC+08:00): Kouzy elected to make debounce the
default. Override with `-DMINESPCLONE_SAVE_DEBOUNCE=0` to restore the 1.5 s
periodic background queue. The default-enabled NoSDK 160 MHz production
build fits (IRAM 29,036/32,768 B, DRAM 12,816 B, IROM 395,068 B).
The default scheduler's focused sanitizer suite and the periodic opt-out
deferred-verification test pass. The debounce mode changes only
scheduling; no new voxel format, files, settings bytes, heap allocations or
per-subchunk clocks. It uses the existing full MR records and exact live
dirty bits, synchronous eviction/ring shift/Save & Exit paths and deferred
read-back verification. There is no promise that the action of placing a
block is a durable acknowledgement.

- Actual changed voxels are immediately visible in RAM. No-op writes and
  failed pool allocations do not reset the timer.
- Start a global drain after **2 s since the most recent successful edit** or
  **10 s since the first unsaved edit**, whichever expires first.
- Scan stable physical ring positions in rotating subchunk order; append at
  most one record per service call, verify after the existing 250 ms delay.
  This is a fair scan of the outstanding batch, **not** a per-record oldest-first
  priority queue. A complete pass visits each position at most once. If the
  same slab is edited during its append/verify, keep it dirty and rearm from
  the start of the pass; otherwise a continuous build could cause a write on
  every verification cycle. Release the batch when no dirty bits remain.
- Dirty eviction, actual outgoing window shifts and explicit saves bypass
  the timeout and must still verify before releasing data. In debounce mode
  speculative edge pre-save is not an early bypass; this may increase ring
  shift stalls; movement benchmarking remains a follow-up.
- Append/verify failures retain dirty data and retry with the existing
  background interval/backoff, flash-full protection, and synchronous
  failure semantics. Reset pending verification and batch clocks when
  the world window is replaced/released.
- Ten seconds bounds when draining starts in an active, healthy scheduler;
  it is **not** a guaranteed durable deadline for every individual edit.
  Multiple dirty slabs, failed I/O, suspended gameplay, benchmark holds and
  loss of power may extend the outstanding time. Save & Exit remains the
  explicit persistence boundary. Sudden cuts can lose unsaved RAM edits.

The state is 28 B on LX106 (six uint32 fields and flags plus padding),
with no per-chunk RAM and no allocated heap. The probe's sampled free heap
was 50,732 B in both modes after initial placement; not a peak heap proof.
The existing NoSDK File flush wrapper returns void, so read-back is still
the production check; #178's checked-sync backend is an independent
improvement and has not been integrated here.

## NoSDK benchmark

Actual engine worldSetVoxel(), serviceDirtySaveQueue() and R55 storage on
ESP8266 NoSDK, CPU 160 MHz, flash 80 MHz, ESPemu commit
`51dc3e43c1e6d7431dcf17aece06574ff52baee5`, flash latency enabled.
Identical initial blank disposable image, same executable, independent
runs. A deterministic injected 50 ms game clock schedules edits and
service calls; measured storage service time is real emulator virtual
microseconds. Rendering, collision/streaming movement, and actual input
timing are intentionally not benchmarked. Sampled callback traffic excludes
initial seeds. Both variants make 64 edits, changing one voxel in each
affected slab rather than committing once for every input event.

| Trace | Policy | Appends | Program callbacks (bytes) | Erases | Total service ms | Worst service ms |
|---|---|---:|---:|---:|---:|---:|
| Continuous, one subchunk, 300 ms between edits | Periodic | 14 | 31 (7936) | 9 | 634.873 | 108.211 |
| Same | Debounce | 2 | 2 (512) | 0 | 35.114 | 15.802 |
| Four subchunks, eight edits per burst, 300 ms spacing, 3 s between bursts | Periodic | 29 | 129 (33024) | 30 | 1859.986 | 109.746 |
| Same | Debounce | 32 | 167 (42752) | 32 | 2030.498 | 110.331 |

Continuous single-subchunk edits: 85.7% fewer appends, 93.5% fewer programmed
bytes, and 94.5% less total service time. Four-slab bursts: 29.5% more
programmed bytes and 9.2% longer service time. The existing periodic
scheduler sometimes happens to merge edits from separate bursts; draining
all four slabs at each idle threshold produces additional syncs. **Do not
claim universal savings.** Next compare game
building/eviction traces, potentially including one verified group commit
per region, which is not part of this patch. Keep #177/#178 separate.

All four runs compared all 512 voxels (256 packed bytes) of each
touched slab against a cold R55 read and passed a separate fresh-process
reboot check of the edited voxel. One idle-cut fixture deliberately exited
at 1,999 ms with a new edit in RAM, then rebooted the exported flash image:
the old verified value remained. Six actual ROM page-program cut/reboot
cases interrupted the first or second batch commit at 0, 128, or 256 bytes;
all three observed first-edit ACKs survived and every recovered value was
old or complete. 66 requested cuts were not reached, excluded from the
success count. No erase cut occurred in this small fixture; this is not an
arbitrary repeated-cut or physical-board qualification.

Raw: [benchmark](benchmarks/r55-save-debounce-nosdk.csv),
[cut attempts](benchmarks/r55-save-debounce-cuts.csv).
Probe binary (including instrumentation) compiled with IRAM 29,040 B /
32,768 B, DRAM 12,944 B, IROM 401,412 B; not a production size comparison.

## Reproduce

Run `g++ -std=gnu++17 -O1 -I. tests/cpp/save_debounce_test.cpp -o /tmp/save-debounce -lm`
then `/tmp/save-debounce`. Host coverage includes deadline, idle/no-op,
edit during verify, fair multi-layer drain, failure/retry, forced save,
eviction, ring shift, tall-bank writes, millis rollover, world reset, and
actual R55 cold reads.

Build the isolated NoSDK probe with the normal LX106/picolibc toolchain:
```sh
OUT_DIR=/tmp/r55-debounce-probe bash tools/r55_debounce_probe_build.sh
python3 tools/r55_debounce_probe_run.py /path/to/esp8266emu \
  /tmp/r55-debounce-probe/app.bin /tmp/r55-debounce-runs \
  1:0 1:128 1:256 2:0 2:128 2:256
```
The tool runs only disposable images; never pass a personal flash image.
The full logged survey requested operations 1–24 at the same offsets, but
only operations 1 and 2 occurred. No device was flashed.

## Follow-up: unique block placements, crossed pacing and locality

2026-12-23 16:19 WITA (UTC+08:00). The original traces deliberately toggle
the same voxel(s) and confound the slab count with cadence. This second
matrix addresses those limitations. In every run place 64 **distinct**
planks into initially confirmed air at y=31. One slab = 8×8 patch, four
slabs = 16 voxels per slab, interleaved across four adjacent horizontal
slabs in one R55 region file (four 8×2 strips). Cross slab count with
continuous 300 ms spacing versus a 3 s pause after every eighth edit.
Each variant starts from the same blank probe flash image, uses the same
firmware, actual flash timing on, and no rendering or movement.

| Slabs | Cadence | Appends, periodic → debounce | Program bytes, periodic → debounce | Erases | Total service ms |
|---:|---|---:|---:|---:|---:|
| 1 | Continuous | 14 → 2 | 7168 → 1280 (−82.1%) | 7 → 1 | 543.866 → 74.618 |
| 1 | Paused | 20 → 8 | 12288 → 2816 (−77.1%) | 13 → 1 | 890.353 → 167.550 |
| 4 | Continuous | 16 → 8 | 8960 → 2816 (−68.6%) | 10 → 1 | 701.268 → 166.413 |
| 4 | Paused | 29 → 32 | 22784 → 26624 (+16.9%) | 23 → 27 | 1488.330 → 1721.950 |

Eight paired configurations passed full cold slab parity and eight
fresh-process reboot checks of all 64 placements. Raw
[CSV](benchmarks/r55-save-debounce-matrix.csv). The results distinguish
cadence and locality: continuous building wins even across four slabs,
and pauses win within one slab. The paused multi-slab trace still loses
because the timeout drains all four dirty slabs more often than the old
paced queue. Kouzy chose the default-on tradeoff after this matrix. Next
consider same-region grouped syncs under a checked durability contract,
and test player motion/ring shift stalls separately. No physical board
or frame-rate claims. The original six reached cut cases remain unchanged.

Reproduce the second matrix with the same LX106/picolibc toolchain:

```sh
DEBOUNCE_MATRIX=1 OUT_DIR=/tmp/r55-debounce-matrix bash tools/r55_debounce_probe_build.sh
python3 tools/r55_debounce_matrix_run.py /path/to/esp8266emu \
  /tmp/r55-debounce-matrix/app.bin /tmp/r55-debounce-matrix-runs
```
