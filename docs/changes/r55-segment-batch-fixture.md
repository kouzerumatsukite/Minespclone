---
title: Update R55 batch-read torn-append fixture for checkpointed logs
summary: Simulate a real interrupted append rather than an arbitrary byte; keep malformed segmented suffixes fail-closed.
---
The batch reader and its on-flash behavior are unchanged. The old host
fixture appended 0xAA, which a versioned segmented log correctly rejects
as invalid framing. Generate an actual next append, retain its first
byte, and verify exact cold/warm parity, fault safety and no file mutation
for both legacy and segmented logs. Also assert that malformed one-byte
segment tails fail closed.
