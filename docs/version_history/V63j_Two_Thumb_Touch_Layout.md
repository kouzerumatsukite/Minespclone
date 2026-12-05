# V63j — Two-thumb touch-control layout

## Change

Rearranged the browser simulator touch controls into a side-by-side two-thumb layout:

- Movement joystick occupies the left side.
- Copy, Mine, Place, Jump, and Sneak occupy a compact three-row grid on the right.
- Sneak spans the bottom row for a larger touch target.
- The block palette remains below the control row.

The existing pointer handlers and per-control pointer capture are unchanged; this is a layout-only change.

## Validation

- Source inspection confirms all five action buttons are placed in the right-hand grid.
- JavaScript behavior is unchanged.
- Physical-device/browser multitouch validation remains to be performed.
