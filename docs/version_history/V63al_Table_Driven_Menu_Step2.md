# V63al - table-driven menu, step 2

Timestamp and validation levels: `docs/CHANGELOG.md`.

* All static pages: labels from `menuLabelForRow()` (descriptor name copied to a RAM pool); Back/enter rows are `BACK`/`ENTER_MENU` descriptors; `menuEnterPage()` runs the per-page hooks (Play Game: saved-world flag and cursor; Wi-Fi: `wifi_ui_page`; Log Files: refresh).
* `menuLeavePage()` finds the cursor row by scanning the target page for the row that enters the page just left, so no cursor numbers remain.
* Still by row index: ADJUST and EXECUTE bodies. Next: a table keyed by item id (read value, step value, optional log line).
* Golden change: `menu_snapshot.txt` 39718 B -> 39720 B (two `id=` fields of the empty log list Back row).
