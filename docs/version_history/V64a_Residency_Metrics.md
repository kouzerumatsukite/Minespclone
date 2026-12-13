# V64a — V64 R0: residency metrics (hardware baseline, behaviour unchanged)
**Timestamp:** 2026-12-13 14:10 WITA (UTC+08:00)
First milestone of V64 (Spatially Aware Chunk Residency, ROADMAP §8). Nothing the player sees changes: R0 only
measures, so the V63 behaviour can be captured on the board as the baseline for R1–R5.

## What is measured (`firmware/minespclone/residency.h`)
- **Holes per frame**: screen rays (HDDA, Plane SoA / AoS) or screen columns (V-Sweep) that crossed a subchunk that
  is not resident (`UNLOADED` or `LOADING`), counted once per ray / column. HDDA counts in `traceRaySpecialized` when
  a ray reaches an empty-mask subchunk whose residency is not `RESIDENT_*`; the crosshair ray is not counted. Layers at or
  above the world height (a free-fly camera over the world) never count. The
  Plane renderers mark lanes that jump through an unknown empty region and add the row's popcount; V-Sweep counts a
  column when its pending rays overlap the unknown subchunks of a new 8x8 column.
- **Touched slots**: pool slots the renderer read this frame (144-bit bitmap on the ESP8266, 18 B). HDDA and Plane
  mark a slot when a ray enters a nonempty subchunk; V-Sweep marks every resident slot of each column it visits.
- **Shift fill**: time from a ring shift until every subchunk of the new edge is resident. A second shift before
  that, or the edge leaving the window, counts as "unfilled". Closed at the end of a streaming tick.
- **Turn fill**: when the yaw changes by 2.6 rad (about 150°) or more within 2 s, the time until the first frame with
  no holes. A new turn while one is pending counts as unfilled.
- Window statistics since the last report: frames, average / maximum holes per frame, frames with holes, maximum
  touched slots.

## Where it shows
- Serial / log, with every `[POOL]` report (`worldPoolDiagReport`) and with the console `chunks` status (without
  resetting the window), log tag `residency` (category Pool):
  `[RESIDENCY] frames=N holes/frame avg=A.B max=M last=L frames-with-holes=F touched=T max=TM`
  `[RESIDENCY] shift-fill last=S max=SM ms filled=a unfilled=b filling=0|1 turn-fill last=… max=… ms turns=n unfilled=u filling=0|1`
- Memory view, World pool page: Holes/frame (last, window max), Touched slots, Shift fill, Turn fill, and the
  metrics' own RAM.

## Cost
`MINESPCLONE_RESIDENCY_METRICS` (default 1) turns it all off; with 0 the probe build below is identical in IRAM.
Measured with `xtensa-lx106-elf-g++ 13.2 -Os -mlongcalls -mtext-section-literals -ffunction-sections` on the
freestanding engine translation unit (`engine/simulator.cpp` with the ESP8266 pool limits, `ENGINE_SMALL_POOL`),
main (V63gu) against V64a; the Arduino core build was not available here:
- DRAM (.bss): **+90 B** (72 B metrics struct, 18 B touched bitmap). Plan estimate was ~60 B.
- IRAM: **+636 B** across the six `traceRaySpecialized<16|24|32, fog>` instances (about 106 B each: slot compare,
  residency test, two short calls). `renderStripsSpecialized` is unchanged.
- Flash code: about +3.3 KB (renderers and reports).
The IRAM figure is the one to watch on the board: compare Memory view > Firmware > IRAM used with V63gu's.

## Host test
`tests/cpp/residency_path_test.cpp` (in `tests/ui/run.sh`): seed 1, preset 0, 5x5 window, HDDA, 80 ms per frame.
Path: settle, walk +X across four ring shifts, turn 180° in four frames, walk back, dig down 6 blocks. Pools 104,
28 and 20 slots. Also checks each renderer reports 0 holes with everything loaded and >0 with a subchunk ahead
unloaded, and the shift timer (filled / unfilled). Baseline (V63 behaviour):

| Pool | Walk holes/frame avg / max | Evictions | Shift fill | Turn fill |
|---|---|---|---|---|
| 104 | 110.0 / 2140 | 0 | 320 ms, 4 filled | 0 ms |
| 28 | 661.5 / 3330 | 16 | 0 filled, 4 unfilled | 5,840 ms |
| 20 | 2289.4 / 7168 | 15 | 0 filled, 4 unfilled | 6,960 ms |

## Hardware
Not yet flashed. Flash V64a before V64b so the capture is V63 behaviour.
