# Visibility-certified distant slabs — host prototype

CutieDot, 2026-12-22 12:35 WITA (UTC+08:00), issue [#135](https://github.com/kouzerumatsukite/Minespclone/issues/135), base V64cx / `1ffbe7d13343e923faacc2d46e7e7af6e72eaed1`. This is a **host-only prototype, not a firmware feature**. The production streamer, save format and default settings are unchanged.

## Representation and promotion contract

Use the real binary and inline allocator introduced by #132 and #134. Approximation is a separate one-bit flag per subchunk entry, independent of the two-bit format tag. An exact slab with no changes needs no approximation bit. Keep the one-column player ring (3×3 horizontally, all four vertical layers) exact. Never approximate dirty records, air, bedrock, water or glass. Only opaque materials hidden by six opaque neighbours, or a rendering boundary that is actually closed, may be replaced. Every exposed material, air/solid occupancy, and transparent block remains exact. Water is conservatively treated as potentially exposing neighbours even though the current renderer stops at water. This is a material substitution cache, **not lossless voxel encoding unless restored**.

Find the smallest candidate using the real binary palette and 5+3 slab checks. Prefer exact storage unless a candidate saves at least one 120-byte unit. The binary-only experiment prevents approximate inline use, while still permitting already-exact inline slabs.

| Event | Before committing |
| --- | --- |
| Player approaches | Restore only approximations entering the protected ring. |
| Pure turn | No restore needed for a six-face invariant; a source failure must not block a pure turn. |
| Edit (including a far target) | Restore edited chunk and six face-neighbours before mutation. Dirty records remain exact. |
| Newly loaded known neighbour / eviction | Revalidate affected six-face-neighbours; restore where new exposure invalidates a certificate. A clean departing substitute can be discarded. |
| Fog changes | Revalidate before switching the state. With unknown Air, an unresolved neighbour is open. |
| Horizontal shift | Revalidate former-edge survivors and new near ring; only then shift the real ring and remap the bitmap. Diagonal movement needs two independently guarded axis commits. |
| Save / material-dependent read | Restore first, or reject the read/write. Never persist substitute bytes. |

A cold restore reads the actual R55 overlay/base record first; only confirmed absence permits deterministic generation. Read/decode failure does not fall back to generation. A failed real pool promotion preserves the old reference, approximation bit and data. When an operation affects several neighbours, successful earlier promotions may remain exact; the hazardous operation itself is deferred if any restore fails. Stream restoration preserves four whole pairs; a real edit may spend that reserve, but still cannot commit an allocation failure.

Closed horizontal edges are considered only with the camera inside the window and rays that terminate on exit; vertical outer faces remain exposed. Rendering with unknown Fog stops at missing subchunks. **Gameplay crosshair tracing currently bypasses Unknown Fog** when seeking a hit, so rendering proofs alone are insufficient for gameplay: production must exact-restore the target before consuming its material, and reject a failed read/action. Likewise the block inspector must explicitly show approximation or request exact data. Do not use this prototype for gameplay or persistent worlds.

## Validation against real engine components

`tools/visibility_slab_proto.cpp` uses native engine headers, actual generator, region reader/writer, physical paired pool and renderer. Focused checks (`tests/cpp/visibility_slab_proto_test.cpp`) cover:

- A mixed dirt/stone/grass slab compressed into a grass inline record (or one binary half); reject hole/transparent substitutions and preserve exposed side IDs.
- Near ring, turn/global fog change, actual saved tunnel neighbour read, guarded incoming neighbour load, eviction under Air and actual horizontal ring shift.
- Real 512-voxel reconstruction from saved R55 bytes before edit and material read; dirty save failure retains exact edits, retry reads back the exact result.
- Source read refusal, streaming reserve exhaustion, and full pool allocation refusal; retry restores only after a pair becomes available. No unsafe state change occurs while restoration fails.
- In replay, every substitute is checked against the authoritative source and actual resident mask. Four renderer pixel comparisons (HDDA, Y-Sweep, Plane SoA and AoS) against a larger exact pool with the **same residency mask**, at every candidate frame: 4,800 frames / 68,812,800 viewport pixels, zero mismatches.

The safety harness uses actual guarded load/unload, one-axis shift and allocator promotion calls, but is **not connected to the production scheduler or crosshair/edit/save entrypoints**. The extra host oracle maps and test vectors are scaffolding, not a proposed device allocation.

## Equal-RAM snapshot replay

20 camera positions per seed, walk across four one-column shifts, turn and reverse; presets Plains, Mountains, Riverlands, Ocean, Mixed; seeds 1 and 42. 9×9 starts with 75 pairs, 12×12 with 210. Approximation charges one bit per window subchunk (41 B / 72 B), two 256 B raw buffers, a 64 B exposure bitmap and 64 B allowance (681 B / 712 B total). Round down three 240 B pairs for each prototype mode, 72 / 207 pairs available. Pool+window allocation budget is 19,267 B / 52,650 B including the existing window metadata; reserve four whole pairs in every mode. This is an **estimated** extra device scratch budget, not a measured stack high-water mark. The host approximation bitmap really uses the specified byte count.

The admission replay reconstructs each snapshot from empty using the same nearest/view-ranked candidates and real pair allocator, rather than altering the stock live streaming policy. It prewarms a host authoritative oracle equally for all four modes and uses all in-window exact neighbours as a conservative proof (even when missing from the candidate pool); a missing Fog neighbour cannot expose anything additional. It thus measures *admittable residents and required certificate restorations*, not actual per-tick loads, evictions, flash latency or transition pauses. The host oracle is not charged as device memory because it is not a proposed resident cache; production would reconstruct/read neighbours on demand, which is a performance blocker to measure.

Modes:
- E: current exact binary + exact inline
- B: E + visibility-substituted binary, horizontal edges open
- I: B + visibility-substituted inline, horizontal edges open
- C: I + closed horizontal edges, unknown Fog

Per-preset mean residents over two seeds:

| Window | Preset | E | B | I | C | C inline approx |
| --- | --- | ---: | ---: | ---: | ---: | ---: |
| 9 | Plains | 75.05 | 83.60 | 83.60 | 85.00 | 0.00 |
| 9 | Mountains | 108.18 | 108.38 | 114.15 | 117.73 | 9.88 |
| 9 | Riverlands | 75.32 | 80.85 | 83.33 | 86.00 | 4.62 |
| 9 | Ocean | 149.78 | 147.15 | 147.15 | 147.15 | 0.00 |
| 9 | Mixed | 125.97 | 129.35 | 129.35 | 129.80 | 0.00 |
| 12 | Plains | 213.30 | 246.70 | 246.70 | 259.50 | 0.00 |
| 12 | Mountains | 268.48 | 273.60 | 285.27 | 288.45 | 18.25 |
| 12 | Riverlands | 214.38 | 232.22 | 236.55 | 240.55 | 8.00 |
| 12 | Ocean | 288.00 | 288.00 | 288.00 | 288.00 | 0.00 |
| 12 | Mixed | 270.88 | 282.25 | 282.25 | 286.25 | 0.00 |

Across ten routes per width, the 192-direction independent geometric oracle traces authoritative terrain, treating unknown resident cells as Fog blockers. Visible counts are rays reaching a non-glass terrain hit before any unknown cell; blocked counts are rays with an actual further terrain hit obscured by unknown, not sky/edge exits. This is not the renderer's exact pixel sampling. Restoration counts observe certificates that would become invalid on retained records between snapshots, not actual runtime promotion throughput. Timing is native snapshot classification/admission + AoS render, including certification checks, excluding parity comparison, visibility sampling and oracle prewarming.

| Window | Mode | Data residents | Approx binary | Approx inline | Visible rays | Blocked terrain rays | Shift restores / 40 shifts | Max per shift | avg p95 ms | Worst ms |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 9 | E | 106.86 | 0.00 | 0.00 | 161.37 | 2.08 | 0 | 0 | 2.82 | 17.95 |
| 9 | B | 109.86 | 11.71 | 0.00 | 161.74 | 1.71 | 50 | 7 | 4.65 | 8.97 |
| 9 | I | 111.52 | 11.30 | 1.95 | 161.78 | 1.66 | 56 | 7 | 4.73 | 12.19 |
| 9 | C | 113.14 | 12.52 | 2.90 | 161.80 | 1.65 | 40 | 4 | 4.88 | 23.49 |
| 12 | E | 251.00 | 0.00 | 0.00 | 164.73 | 0.24 | 0 | 0 | 4.34 | 12.09 |
| 12 | B | 264.56 | 31.41 | 0.00 | 164.80 | 0.18 | 96 | 12 | 7.36 | 12.80 |
| 12 | I | 267.75 | 30.03 | 4.45 | 164.80 | 0.18 | 104 | 12 | 7.62 | 15.21 |
| 12 | C | 272.55 | 37.68 | 5.25 | 164.80 | 0.18 | 41 | 4 | 8.04 | 31.23 |

**Conclusion:** closed-edge inline + binary increases modeled admission by about 5.9% (9×9) and 8.6% (12×12) over exact binary + inline after charging the extra memory. Plains at 12×12 improves approximately 213 → 260 data residents, and Mountains 268 → 288. Ocean already benefits from exact inline, and the extra metadata actually costs residents at 9×9. The new inline tier adds only about 3.2 residents across the 12×12 routes compared with visibility binary alone (open edges). Closing edges reduces the predicted shift restore count from 104 to 41 on the larger window. Sampled visible terrain barely changes; worst-case native snapshot CPU increases. **Do not conclude more viewing distance, or switch this on by default.** A bounded incremental restoration policy, no full-world oracle, and real live streaming traces with actual R55 restore costs are prerequisites.

Full per-seed rows: [visibility_slab_proto.csv](benchmarks/visibility_slab_proto.csv).

## Reproduction and remaining work

Build from the repository root:
```sh
g++ -std=gnu++17 -O2 -I. tools/visibility_slab_proto.cpp -o /tmp/visibility-proto -lm
mkdir -p /tmp/visibility-proto-run
cd /tmp/visibility-proto-run
/tmp/visibility-proto >engine.log 2>results.log
```
**Use a disposable directory**: the tool removes its local saves. Add `check` to run focused safety checks only. The test wrapper is included in the ordinary C++ suite; compile with `-DENGINE_SMALL_POOL` for the narrow index layout.

- Host: real pool, R55, generator and rendering tested as above; focused tests pass ASan/UBSan in both narrow and wide layouts.
- NoSDK / espemu: not tested for this experiment because there is no production firmware path yet.
- Physical board: not tested.
- Next: put guarded transitions into a real opt-in scheduler with bounded per-frame reconstruction and no unbounded lookup cache, test actual allocation failures during combined eviction/load and device stack/heap; guard all crosshair, copy, inspector, edit and save readers. Decide whether the small demonstrated visibility benefit warrants the implementation cost.
