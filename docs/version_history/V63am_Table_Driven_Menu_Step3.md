# V63am — table-driven menu, step 3
**2026-12-08 14:50 WITA**

- `menu_settings[]` (PROGMEM, `device_ui.h`): `{MenuItemId, value(), act(MenuInput), label()}` for every ADJUST/EXECUTE row.
- `menuBuildItems`: one generic loop; only LOG_FILES is special.
- `handleMenuAction`: nav, descriptor action, LOG_FILES open-file branch, table dispatch.
- Handlers moved verbatim from the old row-index blocks. Goldens (39720 B / 7255 B) unchanged; they drive select/adjust on every row (a wrong FOV step fails them). Only Play > Continue and New World > Start are skipped on host.
- Needs: firmware compile and a hardware click-through of every row (adjust left/right, select).
