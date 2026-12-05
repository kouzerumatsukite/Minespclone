# V63f — Design Notes and Hardware Validation

## Why residency protection is needed

The V63e log showed repeated eviction and regeneration of sub-chunks requested by physics. The previous victim selector used distance alone; the low-heap path could select any occupied sub-chunk, including one near the player. V63f keeps emergency reclamation but excludes data that is currently collision-relevant or has just been loaded by physics.

## Eviction policy

For each emergency eviction attempt:

1. Compute the player's collision/movement envelope once.
2. Skip occupied sub-chunks whose 8×8×8 bounds intersect that envelope.
3. Skip occupied pool slots loaded by the physics path within the previous two seconds.
4. Among the remaining candidates, retain the existing farthest-first rule and existing `min_keep_dist_sq` threshold.
5. If no candidate remains, return without eviction. The streamer then pauses loading for that pass instead of churning the protected working set.

The horizontal envelope covers the 0.26-block collision radius plus the maximum 0.78-block sprint displacement for a 0.1-second physics tick. The vertical envelope covers the 1.65-block player body and a lead derived from current vertical velocity.

The physics cooldown is attached to physical pool slots, not logical chunk coordinates. It is written only for non-empty sub-chunks loaded/generated with `request_source="physics"`, and cleared when a slot is released. The 16-bit tick uses 100 ms units; modular subtraction remains valid for the 2-second window across tick wrap.

## FPS window

The old report divided the number of sampled intervals by their summed duration. If only a small number of intervals were sampled across a long wall-clock gap, this could produce an implausibly high FPS value. V63f divides interval count by the actual elapsed wall time of the reporting window instead. The report happens at the frame boundary before the next render, and both clocks restart after serial diagnostics.

The `frame ... ms avg` field is still the average of the measured intervals; it is not a replacement for the wall-clock FPS denominator. Long scheduling gaps therefore lower reported FPS without being disguised by a small set of short intervals.

## Hardware validation checklist

1. Flash V63f and boot the existing saved world first; record `[POOL]` and `[FPS]` output during ordinary movement.
2. Walk across chunk boundaries and around terrain edges. Watch for repeated `recent_reload=1` loads and compare `interval-thrash` with the V63e baseline.
3. Move away from previously visited areas and confirm distant chunks remain eligible for eviction.
4. Exercise falling/jumping to verify the velocity-based vertical protection does not cause excessive pool starvation.
5. Test `set chunks status`, `set chunks freeze true`, and `set chunks freeze false` separately. Freeze still pauses automatic loads/evictions only; it does not disable physics, edits, or ring shifts.
6. Confirm the FPS line no longer reports huge values caused by sparse samples across a long reporting window. Genuine high loop rates remain possible and should be interpreted alongside the actual frame workload.
7. Continue monitoring free heap and stack probes; V63f does not change pool capacity or the existing emergency heap threshold.

## Validation limits

Host tests cover the new helper logic and victim-selection policy, not the complete firmware or ESP8266 scheduler. A physical board run is still required to validate memory headroom, timing behavior, and the actual reduction in residency thrash.
