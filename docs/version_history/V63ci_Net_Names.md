# V63ci — network names

**Timestamp:** 2026-12-10 00:50 WITA (UTC+08:00)

`firmware/minespclone/net_names.h`:

| Define | Default | Used by |
|---|---|---|
| `MINESPCLONE_AP_SSID` | `"ESP8266-MineCraft"` | softAP, menu descriptions |
| `MINESPCLONE_AP_PASS` | `"12345678"` | softAP |
| `MINESPCLONE_HOSTNAME` | `"minespclone"` | mDNS, portal host check, landing page, descriptions (`MINESPCLONE_LOCAL_NAME`) |
| `MINESPCLONE_HTTP_USER` (V63cj) | `"admin"` | web login (pages, WebSocket), landing page |
| `MINESPCLONE_HTTP_PASS` (V63cj) | `"change-this-admin"` (or `ADMIN_PASSWORD` if set) | web login |
| `MINESPCLONE_AP_IP_TEXT` | `"192.168.4.1"` | descriptions only (the firmware reads `WiFi.softAPIP()`) |

Override with `-D`, e.g. `-DMINESPCLONE_AP_SSID='"MyVoxels"'`.
