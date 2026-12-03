# V61p.5 follow-up — Cooperative yields inside save codec work

The save pipeline already yielded between region-file visitors, resident-column flushes, and compaction records. However, individual codec/checksum operations could still run to completion without yielding.

Changes:
- Add optional cooperative-yield callbacks to the portable voxel codec's encode/decode routines. Firmware passes `platformYield`; native callers can omit the callback and retain the same standalone API behavior.
- Yield periodically while encoding and decoding a 256-byte subchunk (at roughly 64 decoded voxel values), including long repeated-value runs and the raw fallback path.
- Yield every 64 payload bytes while computing/verifying R55 checksums.
- Wire firmware region append, record-read, and record-decode paths to the cooperative callback. This covers RAM-to-overlay compression as well as compaction's decode/verify passes.
- Preserve record bytes, codec decisions, checksums, and the existing temp/base/backup rename ordering. No yield is added inside the critical rename sequence or while a file handle is left in an unsafe intermediate state.

Validation:
- `codec_test.cpp`: 20,000 round trips and truncated-stream checks passed.
- All native C++ tests passed, including save/compaction fault-injection and metadata recovery tests.
- A callback probe confirmed yields occur during encode, decode, and checksum while preserving a byte-identical round trip.
- ESP8266 target compilation and hardware reset diagnosis remain pending. Cooperative yields address watchdog starvation risk, but do not by themselves rule out brownout, heap corruption, or other reset causes.
