# Local Normal Map

Adds diagnostic output mode 31, **Normal map (local)**. Mode 30 is renamed **Normal map (global)** and retains its existing world-space axis encoding.

The local mode transforms each hit face normal into the camera basis using the current yaw and pitch. The camera-facing axis-aligned face is white; other face orientations are shown as RGB tints in camera-relative space. Misses remain black. The display works with HDDA, Y-Sweep, Plane SoA, and Plane AoS.

Validation: `sh build.sh`, `node --check lab.js`, and `node normal_map_test.js`.
