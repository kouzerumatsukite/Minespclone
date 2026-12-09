# V63cg — Wi-Fi Mode page and captive portal

**Timestamp:** 2026-12-10 00:25 WITA (UTC+08:00)

## Wi-Fi Settings
| Row | Does |
|---|---|
| Wi-Fi Mode (value: current mode) | opens WI-FI MODE; left/right do nothing |
| Portal + DNS (ON/OFF) | toggles captive portal DNS and mDNS |
| Scan Wi-Fi, Reconnect Wi-Fi, Back | unchanged |

## WI-FI MODE
AP+STA / AP only / STA only (cfg.wifi_mode 0/1/2). Cursor starts on the current one; picking it again returns without changes.

## Portal + DNS
- DNS (port 53, every name → 192.168.4.1, NoError) while the AP is up.
- mDNS `minespclone.local` with `_http._tcp`.
- Requests for other host names → landing page (links to /, /files, /admin; AP and STA addresses).
- EEPROM `sizeof(EngineConfig)+18`: `0xC0 | on`. Missing marker → on.

## Not yet known
Heap cost of DNSServer + LEAmDNS on the ESP8266 (see `[HEAP] portal: after apply`); behaviour of the sign-in popup on the owner's phone.
