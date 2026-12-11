# V63fn — ESP32: terrain generation on the second core (generation jobs), steps 1–2 of the owner's dual-core plan
**Timestamp:** 2026-12-12 01:13 WITA (UTC+08:00)
Owner's request: on the dual-core ESP32 (Lolin32), stream chunks on one core while the other renders.
- **What moved:** terrain generation, the pure CPU part of chunk streaming.
  - The streaming tick (physics) still picks the nearest missing sub-chunk and reads stored chunks itself, since flash access stalls both cores' caches anyway.
  - When a sub-chunk has to be generated, it stays LOADING and a job (global chunk coordinates + world epoch) is queued (4 jobs).
  - The worker generates into the job's own SubChunk (voxels + pyramid). It never touches the window, the pool or the files.
  - The next streaming tick commits finished jobs on the render core: pool slot, residency, logs. This is the same code as inline generation (`worldCommitGenerated`, factored out of `loadSubChunkResultImpl`).
- **Safety rules:**
  - Sub-chunks around the player's body (the physics protection box) are still generated at once, so the ground under the player never waits on the queue.
  - Only the per-tick streaming call (`update3DChunkStreamingTick`, used by physics) may queue. Spawn preload, camera restore and the demos stay synchronous.
  - A full queue ends the tick early; the next tick goes on.
  - Stale results are dropped: another world (the epoch; `resetPoolAndGrid` bumps it and waits for a running job), a chunk that left the window, or one already resident.
  - A chunk that left and came back joins its existing job, and a finished result is used even if the chunk is UNLOADED again.
  - Generation failures from the worker mark the chunk failed, as inline failures do; the retry lane treats a queued retry like a busy one.
- **ESP32 worker** (`device_app.h`): a FreeRTOS task "worldgen" on core 0, priority 1, so Wi-Fi and the grey SPI task come first. The loop, renderer and window stay on core 1. It sleeps until a job is queued (task notify, or 20 ms).
- **Stats:** `[STREAM] worker gen queued / reused / committed / stale / busy | worker total ms and max µs per job | queue-to-commit max µs` in the stream report.
- **ESP8266 unchanged:** `MINESPCLONE_GEN_JOBS` is 0 there (no queue, no extra RAM). The ESP32 has 4 jobs, about 1.4 KB.
- Tests (new `tests/cpp/gen_jobs_test.cpp`, in `run.sh`):
  - With jobs run by hand: the queue fills to 4 and stops; the window ends identical voxel for voxel to inline generation, with the same free slots and consistent pool accounting.
  - Ring shifts with jobs pending/done: nothing stays LOADING, no slot leaks, the window equals inline generation.
  - A new world drops all jobs. A re-queued chunk joins its job. Without a worker nothing is queued.
  - Three rounds with a real second thread as the worker (one with a shift while it works): same world as inline.
  - `streaming_failure_test` passes with jobs compiled in.
- Step 3 of the plan (per-core frame timing) is partly here (worker busy time, queue-to-commit time); the render-side split comes with the first hardware numbers.
- Validation: source + host tests (`tests/ui/run.sh` rc=0). The ESP32 code (task, notify) is not compiled or run here.
