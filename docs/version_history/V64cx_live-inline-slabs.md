# V64cx — Opt-in exact inline slab residency

**Timestamp:** 2026-12-22 12:21 WITA (UTC+08:00), merge time (assigned by tools/release_bump.py)

The live chunk pool can encode uniform solid-bottom slabs of height 1–8 without allocating a pool unit. The existing 5+3 reference is selected by the two-bit format tag. Unknown and known air remain separate. Enable with `/set chunks inline true`; remains off by default.

See [live inline report](../LIVE_INLINE_SLABS.md) for equal-RAM host routes, NoSDK sizes and espemu results. No save-format or world-height changes. Physical board validation remains pending.
