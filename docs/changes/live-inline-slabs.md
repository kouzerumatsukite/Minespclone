---
title: Opt-in exact inline slab residency
summary: Store uniform material height slabs in the existing reference with tag 11 and zero pool bytes; preserve edits, saves, and exact renderer output. Native, WASM and NoSDK/espemu comparisons documented.
---
The live chunk pool can encode uniform solid-bottom slabs of height 1–8 without allocating a pool unit. The existing 5+3 reference is selected by the two-bit format tag. Unknown and known air remain separate. Enable with `/set chunks inline true`; remains off by default.

See [live inline report](../LIVE_INLINE_SLABS.md) for equal-RAM host routes, NoSDK sizes and espemu results. No save-format or world-height changes. Physical board validation remains pending.
