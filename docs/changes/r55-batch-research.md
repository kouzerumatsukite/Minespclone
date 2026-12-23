---
title: Research R55 same-bank batched reads
summary: Measure a read-only four-key batch prototype with the existing R55 disk layout and NoSDK LittleFS; production loading stays unchanged.
---
See [R55_BATCH_READ.md](../R55_BATCH_READ.md) for identical-content checks, fault conditions and paired ESPemu #75 flash-latency off/on results. This change adds only test/benchmark code and documentation. No firmware loader, storage format, or runtime default is changed. Keep callback staging and peak-memory/streaming checks as the integration gate.
