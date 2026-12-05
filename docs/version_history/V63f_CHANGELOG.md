# V63f — Residency Protection & FPS Window Correction

## Residency protection

- Emergency eviction now excludes resident sub-chunks intersecting the player's collision body plus a one-tick movement envelope.
  - Horizontal lead is 0.78 blocks, matching the maximum sprint displacement at the 0.1 s physics-delta clamp, plus the 0.26-block collision radius.
  - Vertical lead follows `abs(player.vy) * 0.1 + 0.1` blocks, because vertical velocity is not terminal-clamped.
- Physics-loaded pool slots receive a 2-second eviction cooldown.
  - Uses a 16-bit 100 ms tick and a validity bitset indexed by pool slot (about 308 B on ESP8266).
  - Cooldown metadata is cleared when a slot is released or the pool free map is reset.
  - Empty resident sub-chunks need no cooldown because they consume no slab slot and are not eviction candidates.
- Both `heap-low` and `pool-reserve` use the same protected farthest-first victim selection.
- If all possible victims are protected, eviction returns false and streaming pauses rather than immediately recycling a physics-relevant chunk.
- No changes to save/verify behavior, residency state transitions, collision semantics, or freeze command behavior.

## FPS correction

- FPS is now computed as counted frame intervals divided by the actual wall-clock duration of the one-second reporting window.
- The report is emitted at the frame boundary before the next render begins.
- Both the FPS window and frame clock restart after diagnostic output, excluding serial-print time from the next sample window.
- Average/min/max frame interval statistics remain based on measured frame-to-frame intervals.
- Widened the window frame counter from 16 to 32 bits.

## Validation

- Host C++11 helper tests passed for collision-envelope protection, the two-second physics cooldown, tick wraparound, and eviction victim selection.
- Source structural checks passed.
- ZIP integrity check passed.
- Full ESP8266 cross-compilation and physical hardware validation have not been performed in this environment.
