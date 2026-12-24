#pragma once
// V63ci: network names and logins in one place. The firmware (softAP, mDNS, captive portal, web login) and the menu
// descriptions are built from these, so a change needs only this file (or -D flags at build time).
#ifndef MINESPCLONE_AP_SSID
#define MINESPCLONE_AP_SSID "ESP8266-MineCraft"   // the ESP's own network (AP)
#endif
#ifndef MINESPCLONE_AP_PASS
#define MINESPCLONE_AP_PASS "12345678"            // WPA2 needs 8+ characters
#endif
#ifndef MINESPCLONE_HOSTNAME
#define MINESPCLONE_HOSTNAME "minespclone"        // mDNS / portal name: http://minespclone.local
#endif
// Address of the ESP on its own network. This is the ESP core's default softAP address (softAPConfig is never
// called); it is only used in texts. The firmware itself reads WiFi.softAPIP().
#ifndef MINESPCLONE_AP_IP_TEXT
#define MINESPCLONE_AP_IP_TEXT "192.168.4.1"
#endif
#define MINESPCLONE_LOCAL_NAME MINESPCLONE_HOSTNAME ".local"

// V63cj: web login (HTTP Basic auth) for /, /admin, /bench, /files and the WebSocket. CHANGE THE PASSWORD before
// the ESP is reachable from a network you do not control. ADMIN_PASSWORD (the old name) still works as an override.
#ifndef MINESPCLONE_HTTP_USER
#define MINESPCLONE_HTTP_USER "admin"
#endif
#ifndef MINESPCLONE_HTTP_PASS
  #ifdef ADMIN_PASSWORD
    #define MINESPCLONE_HTTP_PASS ADMIN_PASSWORD
  #else
    #define MINESPCLONE_HTTP_PASS "change-this-admin"
  #endif
#endif
