# Device UI keyboard preview

The host preview and firmware now share `firmware/minespclone/src/ui/device_ui_keyboard_renderer.h`.
That header owns keyboard layout, key/button geometry, colors, labels, selection rendering,
and the four page variants. The host preview supplies an RGB565 canvas backend; firmware
supplies a LovyanGFX backend. This prevents the two renderers from maintaining separate
keyboard drawing implementations.

## One-command workflow (Git Bash)

From the project root, run:

```bash
./tools/build_device_ui_canvas_preview.sh
```

Or from `tools/`:

```bash
./build_device_ui_canvas_preview.sh
```

The script compiles the Windows executable, runs it, and converts generated PPM files to
PNG with ImageMagick. Output goes to `tools/preview/`.

Requirements: MinGW-w64 C++17 compiler and ImageMagick (`magick`) on PATH.

## Architecture

- Shared renderer: `firmware/minespclone/src/ui/device_ui_keyboard_renderer.h`
- Firmware backend and state adapter: `firmware/minespclone/src/ui/device_ui.h`
- Host RGB565 canvas backend: `tools/device_ui_canvas_preview.cpp`

The renderer receives a read-only keyboard state. Input handling/navigation remains in the
firmware UI. The preview renders four reference states: lowercase, uppercase, numbers, symbols.
