# V63bt — four OLED wirings (owner's pin plan)

**Timestamp:** 2026-12-09 20:49 WITA (UTC+08:00)

## Wirings (Wemos D1 mini), in probe order
| # | SSD1306 SDA | SSD1306 SCL | TFT | Mode | 2-bit later |
|---|---|---|---|---|---|
| 1 | D7 (GPIO13, MOSI) | D6 (GPIO12, MISO) | none | OLED only | yes |
| 2 | D4 (GPIO2) | D6 (GPIO12) | D7 MOSI, D5 SCK, D2 CS, D1 DC | dual | no |
| 3 | D6 (GPIO12) | D4 (GPIO2) | none | OLED only (pre-V63bs wiring) | no |
| 4 | D2 (GPIO4) | D1 (GPIO5) | none | OLED only | no |
| — | none | none | D7, D5, D2, D1 | TFT only | — |

Why D2/D1 collide: on the D1 mini they are the board's I2C pins and also the only free pins with no boot-strap role, so the TFT's CS and DC were placed there.

## TFT safety during the probe
CS is driven high for probes 1–3 and released for probe 4 (which uses CS/DC as SDA/SCL). No probe touches SCK (D5), so a TFT never clocks in a byte.

## Names
`MINESPCLONE_OLED_SPECIAL_SDA/SCL` (1), `MINESPCLONE_SSD1306_SDA/SCL` (2, dual), `MINESPCLONE_OLED_LEGACY_SDA/SCL` (3), `MINESPCLONE_OLED_I2C_SDA/SCL` (4). `display_wiring`, `displayOled2BitCapable()`, `displayWiringName()`.

## Validation
Host only (see the changelog).
