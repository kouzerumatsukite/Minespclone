---
title: Keep just Plane SoA and AoS at 16 lanes
summary: Firmware, remote controls, and Render Lab offer just the two Plane layouts at 16 lanes; old settings still load.
---
Device settings no longer offer Packet Rays, and the firmware accepts only the two Plane renderers for remote selection and benchmarking. Existing Plane layouts remain selected across a firmware update; older renderer settings use Plane AoS instead. The ESP8266 allocates a single 512-byte lane buffer. The outline display styles still use their classic internal tracer, without offering it as a gameplay renderer.

Render Lab keeps its SoA default and normalizes saved scene choices to 16 lanes. The benchmark compares the two layouts. Reference ray inspection and internal multi-width engine tests remain available.
