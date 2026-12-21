---
title: Clear stale ray demand in Render Lab’s HDDA diagnostics
summary: HDDA reference diagnostic frames now reset and finalize residency tracking, so the streamer prioritizes missing chunks from the current view, not old camera angles.
---
The HDDA reference diagnostic path renders outside the normal viewport renderer. Start and finish residency tracking around the whole diagnostic frame, not around each ray, so its missing-chunk requests, touched slots, and counters have the same frame boundaries as normal rendering.

A frozen 63-column-world regression turns the camera 180° and compares its demand bitmap with a fresh frame already facing that direction. The result must match, and repeating the frame must not grow the set of requested chunks.

Render Lab WASM only. No firmware renderer, storage, or streaming policy changes.
