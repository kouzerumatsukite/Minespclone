# V63ft — TFT footer: URL line only while the name resolves
**Timestamp:** 2026-12-12 07:02 WITA (UTC+08:00)
Owner's request: show http://minespclone.local only when DNS is active; otherwise show "DNS inactive".
- `device_ui.h`: `tftNameLinkOk()` = `net_dns_running || (net_mdns_running && ws_ctrl.sta_connected)`. The DNS catch-all answers the name on the AP; mDNS answers it on the home Wi-Fi.
- `device_ui_tft.h`: footer page 2 shows the URL in yellow when the check holds, else `DNS inactive` in red.
- `menuStatusSync` repaints the footer when the check changes.
- Validation: source; host tests `tests/ui/run.sh` rc=0; host preview frames (DNS on / off); firmware compile and hardware run: not done.
