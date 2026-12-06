# Shared Wi-Fi keyboard renderer

The Wi-Fi password keyboard now has one rendering implementation in
`firmware/minespclone/device_ui_keyboard_renderer.h`. The preview and TFT
frontends provide backend callbacks for the same drawing operations.

The preview is the visual source of truth: its four page layouts (lowercase,
uppercase, numbers, symbols), palette, labels, spacing, and selection treatment
are rendered by the shared function. The TFT frontend adapts the existing
keyboard state into the shared renderer. Input handling and navigation remain
in `device_ui.h` and were not moved into the renderer.

The host preview was rebuilt successfully with C++17 and generated four PPM
images. The one-command Git Bash script also converted all four to PNG using
ImageMagick. A firmware toolchain / hardware build was not available during
this change, so the LovyanGFX backend still requires an ESP firmware compile
and physical display verification.
