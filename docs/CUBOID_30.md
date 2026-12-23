# 30 B cuboid records for 8×8×8 subchunks

**Parked research idea.** Could walls, platforms and other simple builds fit in a quarter of a 120 B pool unit while keeping ray lookups cheap? The layouts below are proposals. No runtime, allocator or save format changes are implied.

## Draw boxes in order

Start with air. Each box paints one material over inclusive local coordinates from 0 through 7. Reserve a full byte for the material ID so this experiment can also cover future materials. Later boxes win, including air.

| X | Y | Z | Material |
|---|---|---|---|
| 0–7 | 0–5 | 3–3 | Stone |
| 3–4 | 0–2 | 3–3 | Air |

The first box builds a wall. The second cuts a doorway, leaving 42 stone voxels. A point query can scan backward and return the first match, defaulting to air. An empty point outside every box costs a full scan.

## What fits in 30 bytes?

Assume a three-byte header for count and flags, occupied Y layers, and an eight-octant occupancy mask. Derive both masks from the final voxels after carving. The full 64-byte column occupancy table alone exceeds the budget.

| Encoding | Per box | Boxes | Bytes left after header | Endpoint order |
|---|---:|---:|---:|---|
| One byte per axis plus material | 4 B | 6 | 3 | Preserved |
| Six 3-bit coordinates plus material, packed across boxes | 26 bits | 8 | 1 | Preserved |
| Ranked intervals plus material | 3 B | 9 | 0 | Lost |

For the first layout, each axis byte holds two 3-bit endpoints with two bits spare. Start here for a simple lookup baseline. Avoid unaligned word loads because consecutive 30-byte records alternate alignment.

For ranked intervals, each axis has 36 possible inclusive ranges with low ≤ high. Number them 0 through 35. Combining three ranks as `(rx * 36 + ry) * 36 + rz` gives 46,656 shapes in 16 bits. The remaining 18,880 codes could cover a restricted set of special cases. They cannot give every shape a second mode.

## Could flipped endpoints mean extrude?

A flip such as `z0 > z1` could signal an operation. Extending one solid rectangle already gives an ordinary box. The interesting case is **copying a patterned face**, such as repeating the wall and its doorway through several layers.

One possible experiment takes the previously painted face at Z=5 and copies its selected rectangle toward Z=2, including the doorway. Read the source before painting. Decide whether air overwrites existing blocks, what the material byte means, and whether multiple flipped axes are legal before defining an encoding.

Try extrusion in the encoder first. Expand the result into ordinary boxes and keep it only if the exact result fits. This keeps ray queries simple and tests whether extrusion helps find a good decomposition. It gives no extra storage capacity by itself. A stored extrusion command could save space, but following source faces during a ray query can trigger more scans. Measure that separately with a fixed depth limit.

## When to revisit

- Survey generated terrain and player builds separately. Exclude air and inline slabs already handled without pool storage. Compare against exact 120, 240 and 360 B records and include the proposed 60 B cutoff where applicable.
- Compare all 512 material IDs after encoding, carving, edits and save/reload. If an edit exceeds capacity, reserve a larger exact record before replacing the old one. On allocation failure preserve the original data and dirty state.
- Check how often four records actually share a 120 B unit. Count tags, references, padding, fragmentation, scratch space and promotion reserve at equal total RAM.
- Measure boxes inspected per query, frame time including p95, and visible distance on the same route. Include misses and repeated turns. Keep this parked unless the extra residency improves the view at an acceptable frame cost.
