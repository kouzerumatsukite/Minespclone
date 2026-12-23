# Disposable #168 ESPemu fixture

`sol168-r6e1-espemu.zip` contains the 4 MiB `sample-flash.bin` image from the first verified boot of the sample firmware. It is a synthetic image for ESPemu. Use a fresh copy for each trial.

- Firmware/source pin: `f4621ef382687c2de0dda0d887f02741c6e3dbe0`
- Sample SHA-256: `d2d2d73674576effcc96c7002f91a2107c23cbe69dfa77f55a8bcc794e71bc11`
- LittleFS path: `/t0/r_-1_0_b0.r6e`
- Checkpoint sequence: 128, followed by 16 edits. Healthy cold replay validates 17 transactions including the checkpoint.
- Expected keys: the first 128 distinct keys in the published seed-42 permutation. The first key is explicit air. The next 15 keys have version 1. The remaining 112 keys retain version 0. The other 128 keys are absent.
- The sample’s second boot verified all 256 expected present/absent states. For independent verification or timing, consult the [format and commands](../../SOL_R64_EOF.md) and [the shared #168 controls](https://github.com/kouzerumatsukite/Minespclone/issues/168).
