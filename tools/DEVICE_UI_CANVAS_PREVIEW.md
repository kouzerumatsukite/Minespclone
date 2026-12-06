# Device UI 128x128 Canvas Preview

Host-side RGB565 canvas renderer for previewing the Wi-Fi manager keyboard.
It reuses `firmware/minespclone/fonts.h` and the `font_kouzuNx7` font rasterizer,
with a pixel callback bound to the canvas. The preview is 128x128 and uses the
keyboard row arrays, key dimensions, positions, and button geometry from
`firmware/minespclone/device_ui.h`.

Build from the project root:

- Linux: `sh tools/build_device_ui_canvas_preview.sh`
- Windows (MinGW): `tools\\build_device_ui_canvas_preview.bat`

Run: `tools/device_ui_canvas_preview [output-directory]`

The canvas exposes reusable `pixel`, `fillRect`, and `drawRect` primitives in
the source. It is host-side tooling; it does not replace the firmware display
backend or modify runtime display ownership.
