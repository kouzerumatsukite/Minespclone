# Serial & Remote Control Input Protocol

Minespclone accepts live control over **UART0 Serial (`115200` baud, 8N1)**, **Wi-Fi WebSocket (`/ws`)**, and **USB Low-Speed HID Host** (`firmware/minespclone/src/usb/usb_ls.h`). The standalone browser controller in `web/remote.html` speaks both WebSocket and Web Serial using the same control model.

---

## 1. Quick Reference: Input Parity

| Action | Serial (Terminal) | Serial (`$` Remote) | WebSocket (`/ws`) | USB HID Host |
|---|---|---|---|---|
| Move / Menu Nav | `W` `A` `S` `D` | `$K:<mask>` (bits 0–3) | `K:<mask>` (bits 0–3) | `W` `A` `S` `D` |
| Camera Yaw / Pitch | `I` `J` `K` `L` or `↑` `↓` `←` `→` (`ESC [ A/B/C/D`) | `$K:<mask>` (bits 6–9) | `K:<mask>` (bits 6–9) | `↑` `↓` `←` `→` (`0x52/51/50/4F`) |
| Mouse / Pointer Lock Look | — | `$L:<dx>,<dy>` | `L:<dx>,<dy>` | USB Mouse (`dx, dy`) |
| Jump / Select / Double-tap Fly | `Space` (`Enter` in menus) | `$K:<mask>` (bit 4) | `K:<mask>` (bit 4) | `Space` / `Enter` |
| Sprint | — | `$K:<mask>` (bit 5) | `K:<mask>` (bit 5) | `Left/Right Shift` |
| Mine / Place | `E` / `Q` | `$A:M` / `$A:P` | `A:M` / `A:P` | `E` / `Q` or Mouse L/R |
| Select Block (`1`–`5`) | `1` `2` `3` `4` `5` | `$B:1` .. `$B:5` | `B:1` .. `B:5` | `1`–`5` |
| Menu / Stop World | `M` | `$A:MENU` | `A:MENU` | `M` / `Esc` |
| Console Command | `/<cmd>\n` or `set ...` | `/<cmd>\n` | `C:/<cmd>` | — |
| Renderer / Packet / Stats | — | `$R:0..3`, `$W:<n>`, `$T` | `R:0..3`, `W:<n>`, `T` | — |

---

## 2. Plain Serial Monitor Controls (`115200` baud)

Open any serial terminal (Arduino Serial Monitor, PuTTY, `screen`, `minicom`, or `web/flasher.html` / `web/remote.html`) at **`115200` baud**.

### Menus (`firmware/minespclone/src/ui/device_ui.h`)
- **Navigate up / down:** `w` / `s`, `i` / `k`, or ANSI arrow keys `↑` (`\x1b[A` / `\x1bOA`) / `↓` (`\x1b[B` / `\x1bOB`).
- **Adjust left / right:** `a` / `d`, `j` / `l`, or ANSI arrow keys `←` (`\x1b[D` / `\x1bOD`) / `→` (`\x1b[C` / `\x1bOC`).
- **Select / confirm:** `Space`, `Enter` (`\r` or `\n`), or `e`.
- **Return to Main Menu:** `m`.
- **Wi-Fi credentials (line commands):** Send `SSID=<network>` or `PASS=<password>` followed by newline to save STA credentials to EEPROM and re-apply Wi-Fi config.

### Gameplay (`firmware/minespclone/src/ui/device_player.h`)
- **Move:** `w` (forward), `s` (back), `a` (strafe left), `d` (strafe right).
- **Camera yaw / pitch:**
  - `j` / `←` (`\x1b[D` / `\x1bOD`): yaw `-0.14 rad`
  - `l` / `→` (`\x1b[C` / `\x1bOC`): yaw `+0.14 rad`
  - `i` / `↑` (`\x1b[A` / `\x1bOA`): pitch `+0.10 rad`
  - `k` / `↓` (`\x1b[B` / `\x1bOB`): pitch `-0.10 rad`
- **Actions:** `Space` (jump), `e` (mine), `q` (place), `1`–`5` (Cobblestone, Planks, Grass, Glass, Cactus), `m` (save & return to menu).
- **Console commands:** Start a line with `/` (e.g. `/help`, `/tp 0 40 0`, up to 95 characters) or `set ...` (lone `s` automatically flushes as backward movement after 80 ms if no `et ` follows).

---

## 3. Structured Serial Remote Protocol (`$...\n`)

To support continuous held keys, Pointer Lock mouse look, and renderer controls over UART without colliding with single-key `w/a/s/d/i/j/k/l` gameplay input, firmware parses **`$`-prefixed, newline-terminated (`\n` or `\r`)** packets in both menus and gameplay (zero heap allocation, max 47-byte payload).

| Packet | Behavior |
|---|---|
| `$K:<mask>\n` | Sets held key bitmask (`serial_key_mask`), ORed with WebSocket `ws_ctrl.key_mask` and `usbhost::keys()`. Automatically expires to `0` if no `$K:` update arrives for **1500 ms** (safety watchdog on disconnect); clients holding keys should refresh every ~450 ms. |
| `$L:<dx>,<dy>\n` | Adds relative mouse/Pointer Lock look deltas in milliradians: `yaw += dx * 0.001f`, `pitch += dy * 0.001f` (ignored while `camera_hold` is active). Matches WebSocket `L:<dx>,<dy>` exactly. |
| `$A:M\n` | Triggers a Mine action. |
| `$A:P\n` | Triggers a Place action. |
| `$A:MENU\n` | Stops/saves the current world to return to the menu (in gameplay) or returns to the Main Menu (in submenus). |
| `$B:<1..5>\n` | Selects hotbar block (`1` Cobble, `2` Planks, `3` Grass, `4` Glass, `5` Cactus). |
| `$R:<0..3>\n` | Requests renderer switch (`0` HDDA, `1` V-Sweep, `2` Plane SoA, `3` Plane AoS). |
| `$W:<width>\n` | Requests Plane Sweep packet width (`4`, `8`, `16`, `32`, `64`, or `128`). |
| `$T\n` | Toggles on-screen stats overlay. |
| `$P\n` | Ping — firmware replies with `P\r\n` on UART0. |

### Key Bitmask (`K:<mask>` / `$K:<mask>`)

| Bit | Value | Key / Function |
|---|---|---|
| 0 | `1` | `W` (Move forward / Menu up) |
| 1 | `2` | `S` (Move back / Menu down) |
| 2 | `4` | `A` (Strafe left / Menu left) |
| 3 | `8` | `D` (Strafe right / Menu right) |
| 4 | `16` | `Space` / `Enter` (Jump / Double-tap Fly / Menu select) |
| 5 | `32` | `Shift` (Sprint) |
| 6 | `64` | `ArrowLeft` (Camera yaw left / Menu left) |
| 7 | `128` | `ArrowRight` (Camera yaw right / Menu right) |
| 8 | `256` | `ArrowUp` (Camera pitch up / Menu up) |
| 9 | `512` | `ArrowDown` (Camera pitch down / Menu down) |

Held arrow keys in gameplay turn smoothly at `1.85 rad/s` (yaw) and `1.40 rad/s` (pitch) across WebSocket, Web Serial (`$K:`), and USB HID keyboards.

---

## 4. Using `web/remote.html`

- **WebSocket mode:** Enter the board IP (`192.168.4.1` on SoftAP, or your STA IP / `minespclone.local`) and click **Connect WS**. Note that browsers block insecure `ws://` from `https://` pages unless targeting a local/LAN host or served over HTTP (`http://192.168.4.1/`).
- **Web Serial mode:** Click **Web Serial** → **Connect Serial** (Chrome, Edge, or Opera over HTTPS or `localhost`, `115200` baud). Click the **Pointer Lock Look** pad to capture mouse movement; high-polling-rate mouse deltas are coalesced per animation frame before streaming as `$L:<dx>,<dy>\n` so 115200 baud UART is never saturated.
