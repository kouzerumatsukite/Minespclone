# V61R — Contextual OLED footer

- Keep the two-line STA/AP HUD on the OLED main menu only.
- In every submenu, including Play Game and Engine Settings, hide the HUD and show the selected item's two-line description instead.
- Preserve the shared LCD/OLED menu item, title, and description source.
- Keep the OLED's two selectable menu rows and title layout unchanged.
- Place the two main-menu HUD lines on separate 8px baselines so both fit inside the 64px framebuffer.
- Add native framebuffer regression checks for main-menu HUD visibility and submenu description visibility.

Validation: `oled_menu_test` verifies the 128x64 framebuffer layout and contextual content visibility. Physical OLED rendering and target firmware compilation are not verified by this host test.
