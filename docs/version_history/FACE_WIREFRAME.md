# Face Wireframe diagnostic

Adds a new diagnostic output mode:

- **29 — Face wireframe**

Behavior:
- Draws procedural wireframe directly from the hit point's face-space `(u,v)` coordinates.
- A pixel is lit when the hit lands within a thin border near the voxel face edge.
- Line color still comes from the hit voxel's material and preserves face-direction shading and fog attenuation through the existing `wireColor()` helper.
- Works for both HDDA reference diagnostics and native renderer diagnostics.

Notes:
- This is the simple world-space version discussed earlier: the border thickness is currently fixed at `1/16` of a voxel face.
- It is intentionally independent from the screen-space neighbor-difference modes:
  - `27` = Voxel boundaries
  - `28` = Voxel edges
  - `29` = Face wireframe
