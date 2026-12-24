# Minespclone

A voxel-based terrain engine with browser simulation, a native desktop build, and ESP8266/ESP32 firmware with a world that streams from LittleFS.

## Project status

Work moves quickly, so the status lives in one place: **[docs/DEVELOPMENT.md](docs/DEVELOPMENT.md)**. It lists what is done, what is blocked, open issues, and what has been validated at each level (source, host tests, native/WASM build, firmware compile, runs on hardware, validated on hardware). When the repository is served from GitHub Pages or `python3 -m http.server`, the same file is shown as a board at `web/status.html` (rendered by `web/doc.html`).

At the time of writing the streaming and `/files` work (V63o, V63p, V63q) is merged and passes the host and native tests, but it has not yet been compiled or run on an ESP board.

## Table of Contents

* [Project status](#project-status)
* [Components](#components)
* [How to Build & Run](#how-to-build--run)
  * [1. Browser Simulator (WebAssembly / LLVM)](#1-browser-simulator-webassembly--llvm)
  * [2. Default ST7735 Display Wiring (40 MHz Hardware SPI)](#2-default-st7735-display-wiring-40-mhz-hardware-spi)
  * [3. Microcontroller Firmware (ESP8266 & ESP32)](#3-microcontroller-firmware-esp8266--esp32)
  * [4. How to Launch & Connect](#4-how-to-launch--connect)
  * [5. File Manager (/files) and Diagnostics](#5-file-manager-files-and-diagnostics)
* [Documentation & Project History](#documentation--project-history)

## Components

* `engine/` — WebAssembly bridge (`simulator.cpp`)
* `web/` — Device simulator (`simulator.html`: the whole firmware UI, built with Emscripten from `sim_main.cpp`), render lab (`renderlab.html`, `lab.js`, `scene.js`, `engine.wasm`), map inspector (`map.html`), and the live status page (`status.html`)
* `firmware/` — ESP8266 / ESP32 firmware and the shared engine headers (`firmware/minespclone/minespclone.ino`)
* `desktop/` — Native adapter, the SDL2 renderer window, and the SDL2 device window with the firmware UI (`device_sdl.cpp` over `device_host.h`; see `desktop/README.md`)
* `tests/` — Automated C++ and JavaScript test suites (`cpp/`, `javascript/`, `files/` for the `/files` handlers and page)
* `tools/` — Helper scripts, including `gen_code_map.py` (regenerates `docs/MAP.md`) and the OLED preview tools
* `examples/` — Standalone experiments (`oled_2bit_test`)
* `docs/` — Status, roadmap, code map, changelog and per-release notes

---

## How to Build & Run

### 1. Browser Simulator (WebAssembly / LLVM)

**Install LLVM (`clang++` + `wasm-ld`):**

```sh
# Linux (Ubuntu/Debian)
sudo apt install -y clang lld

# Windows (PowerShell)
winget install -e --id LLVM.LLVM
# If clang++ isn't recognized in a new terminal, add LLVM to PATH:
# $env:PATH += ";C:\Program Files\LLVM\bin"
```

**Compile `web/engine.wasm` & Run Locally:**

### Linux
```sh
sh scripts/build-wasm.sh
python3 -m http.server 8000
```
### Windows
- Double click `scripts/build-wasm.bat`
- Double click `scripts/run-webserver.bat`

Open **`http://localhost:8000/web/renderlab.html`** for the render lab *(use **Ctrl+Shift+R** after rebuilding to bypass cached `.wasm`)*.

**Device simulator (the firmware UI in the browser, V63gn):** needs [Emscripten](https://emscripten.org) (`em++` on PATH, e.g. `source ./emsdk_env.sh`). Run `sh scripts/build-sim.sh` (or `scripts/build-sim.bat`), which writes `web/sim.js` + `web/sim.wasm`, then open **`http://localhost:8000/web/simulator.html`**. It runs the same code as the desktop device window: TFT, OLED (with grey gameplay) or both, worlds and settings kept in the browser.

---

### 2. Default ST7735 Display Wiring (40 MHz Hardware SPI)

Both platforms use hardware SPI at **40 MHz** with `MISO` unused (`-1`). Connect the ST7735 TFT display to your board using the default pinout below:

#### ESP8266 (Wemos D1 Mini / NodeMCU)

| ST7735 Pin | ESP8266 GPIO | Board Label | Notes |
| :--- | :--- | :--- | :--- |
| **VCC** | `3.3V` | `3V3` | Power supply (3.3V) |
| **GND** | `GND` | `G` / `GND` | Common ground |
| **SCK / SCL** | `GPIO 14` | `D5` | Hardware SPI Clock (`LCD_SCK`) |
| **MOSI / SDA** | `GPIO 13` | `D7` | Hardware SPI Data (`LCD_MOSI`) |
| **CS** | `GPIO 4` | `D2` | Chip Select (`LCD_CS`) |
| **DC / A0** | `GPIO 5` | `D1` | Data / Command (`LCD_DC`) |
| **RST / RES** | `GPIO 16` | `D0` | Hardware Reset (`LCD_RST`) |
| **BL / LED** | `3.3V` | `3V3` | Backlight (tie to 3.3V) |

#### ESP32 (Classic ESP32 DevKit)

*(Note: ESP32-S2, S3, C3, and C6 variants use different default SPI GPIOs.)*

| ST7735 Pin | ESP32 GPIO | Notes |
| :--- | :--- | :--- |
| **VCC** | `3.3V` | Power supply (3.3V) |
| **GND** | `GND` | Common ground |
| **SCK / SCL** | `GPIO 18` | VSPI Clock (`LCD_SCK`) |
| **MOSI / SDA** | `GPIO 23` | VSPI Data (`LCD_MOSI`) |
| **CS** | `GPIO 5` | Chip Select (`LCD_CS`) |
| **DC / A0** | `GPIO 27` | Data / Command (`LCD_DC`) |
| **RST / RES** | `GPIO 33` | Hardware Reset (`LCD_RST`) |
| **BL / LED** | `3.3V` | Backlight (tie to 3.3V) |

---

### 3. Microcontroller Firmware (ESP8266 & ESP32)

#### Step 1: Add Board Support in Arduino IDE

1. Open **Arduino IDE** and go to **File > Preferences** *(on macOS: **Arduino IDE > Settings**)*.
2. In **Additional Boards Manager URLs**, add the URL(s) for your target board *(separate multiple URLs with a comma or new line)*:
   * **ESP8266:**
     ```text
     http://arduino.esp8266.com/stable/package_esp8266com_index.json
     ```
   * **ESP32:**
     ```text
     https://espressif.github.io/arduino-esp32/package_esp32_index.json
     ```
3. Click **OK**, then open **Tools > Board > Boards Manager...**.
4. Install **`esp8266` by ESP8266 Community** and/or **`esp32` by Espressif Systems**.

*(Arduino CLI alternative:)*
```sh
arduino-cli core update-index --additional-urls http://arduino.esp8266.com/stable/package_esp8266com_index.json,https://espressif.github.io/arduino-esp32/package_esp32_index.json
arduino-cli core install esp8266:esp8266
arduino-cli core install esp32:esp32
```

#### Step 2: Install Required Libraries

Open **Sketch > Include Library > Manage Libraries...** and install:
* **`LovyanGFX`** *(both platforms)*
* **`ESPAsyncWebServer`** *(both platforms)*
* **`ESPAsyncTCP`** *(required for ESP8266)*
* **`AsyncTCP`** *(required for ESP32)*

#### SSD1306 OLED: detected at boot (V63bs, wirings V63bt)

One firmware runs on every wiring; nothing needs changing in the source. At boot the firmware sends an I2C address byte (`0x3C`, then `0x3D`) on these pin pairs, in this order, and picks the display mode (Wemos D1 mini):

| SSD1306 SDA | SSD1306 SCL | ST7735 | Mode |
|---|---|---|---|
| `D7` (GPIO13, MOSI) | `D6` (GPIO12, MISO) | — | **OLED only**, 2-bit mode possible later |
| `D4` (GPIO2) | `D6` (GPIO12) | `D7` MOSI, `D5` SCK, `D2` CS, `D1` DC | **Dual**: menus on the OLED, game on the TFT |
| `D2` (GPIO4) | `D1` (GPIO5) | — | **OLED only** (board I2C pins = the TFT's CS/DC) |
| `RX` (GPIO3, I2S DOUT) | `D4` (GPIO2, I2S WS) | — | **OLED only**, grey modes over the **I2S** transports (V64ab, not yet run on hardware) |
| none answering | | `D7`, `D5`, `D2`, `D1` | **TFT only** |

`D2`/`D1` are the D1 mini's I2C pins and also its only free pins with no boot-strap role, which is why the TFT's CS/DC sit there and why that OLED wiring cannot be combined with a TFT. The probes never toggle the TFT's SCK, so a connected TFT ignores them. On a classic ESP32 the OLED-only pins are MOSI `GPIO23` / MISO `GPIO19` and the dual pins `GPIO21` / `GPIO22`. The serial log shows the result, e.g. `[DISPLAY] OLED: SSD1306 on the SPI header (SDA 13, SCL 12, 0x3C), 2-bit capable`, and the splash names the mode.

Build flag `MINESPCLONE_DISPLAY` forces a mode: `0` auto (default), `1` TFT only, `2` OLED only (on `D2`/`D1` if nothing answers), `3` dual. The older `MINESPCLONE_SSD1306_MENU_ONLY=1` still forces OLED only, and `MINESPCLONE_SSD1306_MENU=0` forces TFT only and leaves SSD1306 support out of the build. GPIO2 (`D4`) is a boot-strapping pin and must stay pulled high, as it normally is on an I2C bus; it is also the onboard LED, which may flicker during OLED transfers. Set `MINESPCLONE_SSD1306_I2C_ADDRESS` only if your module uses an address other than `0x3C`/`0x3D`.

The SSD1306 uses **LovyanGFX `Panel_SSD1306` + `Bus_I2C`**; no Adafruit libraries are needed. In OLED-only mode gameplay runs on the OLED (since V63ah): the 3D view is cropped to 48 rows (16..63), converted to 1 bit by the selected dither or style (Display Settings > Output Mode), and the yellow band (rows 0..15) is the HUD (`STA`/`AP` address alternating every 4 s, slab slots, selected block, fps, heap). In dual mode the OLED gets its compact 128x64 menu layout while the ST7735 keeps the game. Each display kind remembers its own output mode.

The SSD1306 canvas binds directly to the 1-bit framebuffer owned by LovyanGFX's `Panel_SSD1306` subclass. The menu renderer writes page-major bytes in place and calls `display(0, 0, 128, 64)` once per menu redraw, avoiding a second 1 KiB framebuffer and a copy.

#### Wi-Fi Settings (V63cg)
**Wi-Fi Mode** opens its own page (AP+STA, AP only, STA only); the cursor starts on the current mode and nothing changes until you pick a different one. AP = Access Point: the ESP's own network `ESP8266-MineCraft` (password `12345678`) at http://192.168.4.1/. STA = Station: the ESP joins your Wi-Fi. **Portal + DNS** (on by default): a phone that joins `ESP8266-MineCraft` gets a sign-in page with the links, and http://minespclone.local/ works on both networks (mDNS on the home Wi-Fi; on Android phones mDNS may need a recent version). The AP name, password, host name and the web login are `#define`s in `firmware/minespclone/src/net/net_names.h` (`MINESPCLONE_AP_SSID`, `MINESPCLONE_AP_PASS`, `MINESPCLONE_HOSTNAME`, `MINESPCLONE_HTTP_USER`, `MINESPCLONE_HTTP_PASS`); the menu texts follow them.

#### Display Settings and output modes (V63ai)
Main menu > Display Settings: **Output Mode**, **Interlace** (game on the TFT), and **Brightness** / **Invert** (OLED-only mode). TFT modes: Normal, Grid, Block ID, 1x1x1 Shaded, Raysteps, Depth, Face Axis, Voxel Bounds, Voxel Edges. OLED modes: Blue Noise, 8x8 / 4x4 (default) / 2x2 Bayer, Threshold, Block ID, Shade, Grid, Silhouette, Vox Bounds, Vox Edges, FS Dither, Distance. Raysteps and the edge modes only work in the classic HDDA renderer; FS Dither needs whole-row renderers. Previews: `sh tools/oled_screens_preview.sh`, `sh tools/oled_gameplay_check.sh`, `python3 tools/oled_modes_sheet.py <dir> <out.png>`.

#### Grey OLED transports: I2C, SPI, SPI async, I2S, I2S async
Others > Experimental > OLED Special Mode > OLED Grey Tuning > **Transport**. On the SPI header wiring (SDA GPIO13, SCL GPIO12) the row cycles I2C, SPI, SPI async (the SPI dual-line FIFO makes the I2C waveform). On the **I2S wiring** (V64ab: SDA to GPIO3 = I2S DOUT, SCL to GPIO2 = I2S WS) it cycles I2C, **I2S**, **I2S async**: every I2C bit is one 32-bit I2S word, WS is the 50 % duty SCL and DOUT is SDA (the SSD1306 ignores SCL clocks until a START). GPIO3 is the serial RX pin, so serial input does not work with this wiring. The speed of the I2S transports is the *I2C speed* row (SCL = 5 MHz / (d1 x d2); try 400 kHz first, above about 600 kHz the refill interrupt may not keep up). Arduino ESP8266 and the bare-metal `nonos8266` / `nosdk8266` targets (those two never run on hardware yet). Look for `[OLED2] I2S slots` and `I2S SCL` in the log. Details: `docs/changes/oled-i2s-transport.md`.

#### Experimental 2-bit OLED (V63aj)
`examples/oled_2bit_test/` is a separate Arduino sketch, not part of the firmware: it drives an SSD1306 from the ESP8266 SPI dual-line FIFO (MOSI = SDA, MISO = SCL) and shows four gray levels with two bit planes at full and half contrast. It has a serial console for sending raw SSD1306 opcodes. See its README; nothing in it has run on hardware.

#### Menu font and diagnostic footer

The TFT and SSD1306 menus share the project font renderer in `firmware/minespclone/src/ui/fonts.h`, using the variable-width `font_kouzuNx7` face (7-pixel glyph height, 8-pixel line rhythm). The TFT footer keeps `STA <IP>` and `AP <IP> WS:<count> FREE:<KB>K` pinned; the remaining two rows show the newest diagnostic messages. Errors are red, warnings are yellow, and normal messages are light gray. `platformLog()` continues to write to Serial while also feeding the on-screen log, so the menu does not require Serial Monitor to be open.

The firmware enables `MINESPCLONE_FONT_ASSETS_MINIMAL` and includes only the Nx7 font data; the full font collection remains available in `fonts.h` when that guard is not defined.

#### Step 3: Configure, Compile & Flash (`firmware/minespclone/minespclone.ino`)

##### Option A: ESP8266 (160 MHz + LittleFS)

* **Arduino IDE:**
  1. Open `firmware/minespclone/minespclone.ino`.
  2. Select **Tools > Board > esp8266 > LOLIN(WEMOS) D1 R2 & mini**.
  3. Set **Tools > CPU Frequency** to **160 MHz**.
  4. Set **Tools > Flash Size** to **4MB (FS:2MB OTA:~1019KB)**.
  5. Set **Tools > VTables** to **Flash** (keeps C++ vtables out of DRAM: 3,460 B more free heap than "Heap").
  6. Select your **Port** and click **Upload**.

* **Arduino CLI:**
  ```sh
  arduino-cli compile --fqbn esp8266:esp8266:d1_mini:xtal=160,eesz=4M2M,vt=flash -u -p /dev/ttyUSB0 firmware/minespclone/minespclone.ino
  ```

##### Option B: ESP32 (240 MHz + LittleFS)

* **Arduino IDE:**
  1. Open `firmware/minespclone/minespclone.ino`.
  2. Select **Tools > Board > esp32 > ESP32 Dev Module**.
  3. Set **Tools > CPU Frequency** to **240MHz (WiFi/BT)**.
  4. Set **Tools > Partition Scheme** to **Default 4MB with spiffs (1.2MB APP/1.5MB SPIFFS)**.
  5. Select your **Port** and click **Upload**.

* **Arduino CLI:**
  ```sh
  arduino-cli compile --fqbn esp32:esp32:esp32:CPUFreq=240,PartitionScheme=default -u -p /dev/ttyUSB0 firmware/minespclone/minespclone.ino
  ```

*(On Windows, replace `/dev/ttyUSB0` with your `COM` port, e.g., `COM3`.)*

---

##### Option C: Experimental Bare-Metal ESP8266 (`nosdk8266`, no SDK / no Wi-Fi)

For an SDK-free ESP8266 build with ~64 KiB free DRAM heap, real HSPI ST7735 + USB host ISR, LittleFS world storage on raw SPI flash, and selectable `MAIN_MHZ` (`52`, `80`, `115`, `160`, `173`, `231`, `320` MHz), see **[platforms/nosdk8266/README.md](platforms/nosdk8266/README.md)** (`nosdk8266\build-nosdk.bat` on Windows or `./platforms/nosdk8266/build-nosdk.sh` on Linux/WSL2).

##### Option D: Experimental Minimal `ESP8266_NONOS_SDK` (`nonos8266`, Wi-Fi + raw lwIP2)

For a lightweight Wi-Fi ESP8266 build that drops Arduino `core.a`, `LovyanGFX`, `ESPAsyncWebServer`, `ESPAsyncTCP`, `mDNS`, and `DNSServer` in favor of Espressif's `ESP8266_NONOS_SDK` + raw `lwIP2` HTTP/WebSocket + bare-metal HSPI ST7735 + LittleFS (~39.6 KiB free DRAM at boot, 85% IRAM), see **[platforms/nonos8266/README.md](platforms/nonos8266/README.md)** (`nonos8266\build-nonos.bat` on Windows or `./platforms/nonos8266/build-nonos.sh` on Linux/WSL2).

---

### 4. How to Launch & Connect

1. **Power On & Boot:**
   After flashing, reset the board (or open Serial Monitor at **`115200` baud**). The ST7735 screen displays the boot splash screen for ~2 seconds and opens **`MINESPCLONE MENU`** showing the active AP and STA IP addresses.

2. **Connect via Wi-Fi Web Controller:**
   * On your phone or PC, connect to the Wi-Fi Access Point:
     * **SSID:** `ESP8266-MineCraft`
     * **Password:** `12345678`
   * Open a browser and navigate to **`http://192.168.4.1`** *(or the `STA` IP shown on the LCD if connected to your router)*.

3. **Start a World & Play:**
   * In the menu, select **`Play Game`** → **`Continue World`** or **`New World >`** → **`START NEW WORLD!`**.
   * **Browser Controls:** `W/A/S/D` to move, `Space` to jump, `Shift` to sprint, click/drag on the look pad to aim, `E` / Left-Click to mine, `Q` / Right-Click to place, `1–3` to switch blocks, and `M` to save and return to the menu.
   * **Serial Monitor & Remote Controls (`115200` baud):** `W/A/S/D` to move/navigate, `I/J/K/L` or `↑↓←→` arrows to look/adjust, `Space`/`Enter` to jump/select, `E` to mine, `Q` to place, `1`–`5` for blocks, `M` for menu, `SSID=`/`PASS=` for Wi-Fi, or connect `web/remote.html` over Web Serial for Pointer Lock mouse look (`$L:dx,dy`) and held keys (`$K:mask`). See [`docs/SERIAL_AND_REMOTE_INPUT.md`](docs/SERIAL_AND_REMOTE_INPUT.md).

   * **World save display:** Pressing `M` while playing saves the world and returns to the menu. The ST7735 shows an adaptive square map with four live stages: **red** = unsaved RAM data, **orange** = present in `_dirty.r55`, **yellow** = region currently being compressed, and **green** = compaction committed. Historical compacted snapshots remain black until they are part of the current save operation. The map uses power-of-two aggregation, prioritizes nearby regions, and keeps the progress bar synchronized with the overall save percentage.

### 5. File Manager (/files) and Diagnostics

**File manager.** With the firmware running, open **`http://<ESP-IP>/files`** (also linked from the Admin page). It asks for the web login: `MINESPCLONE_HTTP_USER` / `MINESPCLONE_HTTP_PASS` in `firmware/minespclone/src/net/net_names.h` (default user `admin`, password `change-this-admin`), so **change the password before putting the board on a shared network**. The same login protects `/`, `/admin`, `/bench` and the WebSocket.

The page is read-only, so it cannot damage the world while the engine is saving. It can browse directories, show file properties and a hex view, inspect `.r55` region files and `meta.bin` (including record checksums), download single files, and export selected files or folders as a ZIP or as simulator-compatible map JSON (usable in the map inspector). Exports are complete or fail with an error; they are never silently shortened. The listing shows at most 600 entries per folder and says when it is capped.

Since V63bm the page also changes files, but only while no world is running (during gameplay it is read-only and says so): **Rename, Copy, Move, Delete** per row, **New folder** and **Upload files** (tick *overwrite* to replace). Operations run in the main loop one at a time; copies and uploads keep the 128 KB flash reserve free. The session log being recorded cannot be deleted or moved. **View** opens any file as text; on a `.px1` log it decodes in the browser, and *Follow (live)* polls every 2 s, asking the ESP to flush its log first, so new lines appear while you play. File contents travel **PX1-compressed in flight** both ways: downloads are encoded on the ESP and decoded in the page, uploads are encoded in the page and decoded by the ESP while it writes. **Download** on a `.px1` log saves the decoded `.txt`; the **.px1** button saves it packed.

**Streaming diagnostics.** To see chunk-loading counters, uncomment `// #define MINESPCLONE_STREAM_STATS` at the very top of `firmware/minespclone/minespclone.ino` (above the `#include` lines). The firmware then prints a `[STREAM]` line after each `[FPS]` line and on `set chunks status`. Leave it commented for normal builds.

**Damaged-file behavior.** A chunk that fails to load is retried in the background with growing delays; healthy chunks keep loading. A record that cannot be decoded is kept on flash until you save the world on purpose.

---

## Documentation & Project History

* **Status board:** [docs/DEVELOPMENT.md](docs/DEVELOPMENT.md) — what is done, blocked and next; validation levels
* **Roadmap:** [docs/ROADMAP.md](docs/ROADMAP.md) — vision, tracks (V firmware, D desktop, W web) and plans
* **Code map:** [docs/MAP.md](docs/MAP.md) — file purposes and function index; regenerate with `python3 tools/gen_code_map.py`
* **Project history:** [docs/CHANGELOG.md](docs/CHANGELOG.md) — every entry carries a WITA timestamp (UTC+08:00); per-release notes are in `docs/version_history/`
* **For AI assistants and coding agents:** [AGENTS.md](AGENTS.md)
* **On GitHub Pages:** `web/doc.html?f=docs/ROADMAP.md` shows any of these Markdown files with GitHub-style formatting (`?f=README`, `?f=MAP`, `?f=CHANGELOG` also work); `web/status.html` opens the status board and reloads it every minute.

* **Experimental bare-metal ESP8266 target (`nosdk8266`):** [platforms/nosdk8266/README.md](platforms/nosdk8266/README.md) — SDK-free ESP8266 build with ~64 KiB free heap, real HSPI ST7735 + USB host ISR, and LittleFS world storage on raw SPI flash

## Credits

* **Charles Lohr (`cnlohr`) — [`cnlohr/nosdk8266`](https://github.com/cnlohr/nosdk8266)** (MIT License, Copyright (c) 2016 CNLohr): bare-metal ESP8266 boot approach, ROM symbol address table (`platforms/nosdk8266/ld/rom_addresses.ld`), and PLL clock/overclock register sequences (`platforms/nosdk8266/nosdk_boot.c`).
* **digitake — [`digitake/esp8266-emulator`](https://github.com/digitake/esp8266-emulator)**: the headless ESP8266 (LX106) emulator that Minespclone's boot and gameplay checks run on. The owner's fork [`kouzerumatsukite/esp8266-emulator-gui`](https://github.com/kouzerumatsukite/esp8266-emulator-gui) and `tools/esp8266emu-hspi-st7735.patch` add the HSPI, ST7735 and SSD1306 emulation on top of it. Emulator results are reported separately from real hardware.
