# Normal Map diagnostic patch

Adds output mode **30 — Normal map** to the simulator.

- Encodes outward-facing, axis-aligned **world-space** voxel face normals.
- RGB channels represent X, Y, Z respectively.
- Components are mapped from [-1,+1] to [0,255]: negative=0, zero=128, positive=255.
- Miss/background pixels are black.
- Supports HDDA, Vertical Sweep, Plane SoA, and Plane AoS diagnostics.
- No traversal changes or extra raycasts; uses the hit axis and ray direction already recorded by the renderers.

Build with `sh build.sh`. Run `node normal_map_test.js` for the included smoke test.
