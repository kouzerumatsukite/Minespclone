# V62h — Menu Render Yield Diagnostics

- Replaced the remaining direct `yield()` in `menuFontEndTft()` with `platformYield()`, after the TFT transaction is closed.
- Added RTC stage breadcrumbs around menu preparation, screen clear, header/title, log, item rows, description, and console drawing.
- Added throttled completed-render timing output with current/max duration and free heap; unusually slow renders are reported immediately.
- Preserved V62g/V62f behavior and all existing storage diagnostics.
- No firmware compilation or physical hardware test is claimed.
