# V63ak - table-driven menu, step 1

Timestamp and validation levels: `docs/CHANGELOG.md`.

* `menu_pages.h`: one `MenuPageDef` per static page (ordered item ids in flash); the Display page has TFT and OLED-only variants.
* `menu_tft_descriptions.h`: Main rows and Display rows have name, action (`ENTER_MENU`, `ADJUST`, `BACK`) and parameter (target page, stored in `MenuActionValue::number`). `menuDescriptorForId()`, `menuNameForId()`.
* `device_ui.h`: `menuEnterPage()`, `menuLeavePage()`, `menuRunDescriptorAction()`; Display adjust code switches on item id.
* To migrate another page: add names and actions for its rows to the descriptor table, build its labels with `menuLabelForRow(i)`, and move its Back row to a `BACK` descriptor. Run `sh tests/ui/run.sh` after each page; the goldens must not change.
