# V62t — Menu Console Heap Storage

- Move the 2,304-byte rolling text/color history from static DRAM into one lazy heap allocation.
- Preserve the `MenuConsole` API and existing `device_ui.h` call sites.
- Avoid allocation during global construction and when the console is unused.
- Handle allocation failure safely; accessors return blank/default data and future writes retry.
- Preserve allocated storage across `clear()` to avoid allocation churn.

See `V62t_MenuConsole_Heap.md` for layout and validation details.
