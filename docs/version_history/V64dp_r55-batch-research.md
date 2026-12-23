# V64dp — Research R55 same-bank batched reads

**Timestamp:** 2026-12-23 13:58 WITA (UTC+08:00), merge time (assigned by tools/release_bump.py)

See [R55_BATCH_READ.md](../R55_BATCH_READ.md) for identical-content checks, fault conditions and paired ESPemu #75 flash-latency off/on results. This change adds only test/benchmark code and documentation. No firmware loader, storage format, or runtime default is changed. Keep callback staging and peak-memory/streaming checks as the integration gate.
