# Minespclone

A voxel-based terrain engine with browser simulation and ESP-based rendering.

## Table of Contents

* [Components](#components)
* [How to Build & Run](#how-to-build--run)
  * [1. Browser Simulator (WebAssembly / LLVM)](#1-browser-simulator-webassembly--llvm)
  * [2. Default ST7735 Display Wiring (40 MHz Hardware SPI)](#2-default-st7735-display-wiring-40-mhz-hardware-spi)
  * [3. Microcontroller Firmware (ESP8266 & ESP32)](#3-microcontroller-firmware-esp8266--esp32)
  * [4. How to Launch & Connect](#4-how-to-launch--connect)
* [Documentation & Project History](#documentation--project-history)

## Components

* `engine/` — C++ engine source and WebAssembly bridge (`simulator.cpp`)
* `web/` — Browser simulator (`simulator.html`, `lab.js`, `scene.js`, `engine.wasm`)
* `firmware/` — ESP8266 / ESP32 firmware (`firmware/minespclone/minespclone.ino`)
* `tests/` — Automated C++ and JavaScript test suites
* `docs/` — Engineering documentation and version history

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
sh build-wasm.sh
python3 -m http.server 8000
```
### Windows
- Double click `build-wasm.bat`
- Double click `run-webserver.bat`

Open **`http://localhost:8000/web/simulator.html`** in your browser *(use **Ctrl+Shift+R** after rebuilding to bypass cached `.wasm`)*.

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

#### Optional: Enable the SSD1306 menu backend

The optional 128x64 SSD1306 menu uses **LovyanGFX `Panel_SSD1306` + `Bus_I2C`**, so it shares the project's graphics library with the ST7735. No Adafruit display libraries are required. Change the existing defaults near the top of `firmware/minespclone/device_platform.h` to:

```cpp
#define MINESPCLONE_SSD1306_MENU 1
#define MINESPCLONE_SSD1306_MENU_ONLY 1
```

Reference I2C pins are Wemos D1 mini `SDA=GPIO12 (D6)`, `SCL=GPIO2 (D4)` and classic ESP32 DevKit `SDA=GPIO21`, `SCL=GPIO22`. The ESP8266 defaults avoid the ST7735's `CS=GPIO4` and `DC=GPIO5`; GPIO2 is a boot-strapping pin and must remain pulled high, as it normally is on an I2C bus; on Wemos D1 mini it is also the onboard LED pin. Override `MINESPCLONE_SSD1306_SDA` and `MINESPCLONE_SSD1306_SCL` for other boards. The I2C address defaults to `0x3C`; set `MINESPCLONE_SSD1306_I2C_ADDRESS` to `0x3D` if that is the address used by your module.

`MINESPCLONE_SSD1306_MENU_ONLY=1` skips ST7735 initialization and uses the OLED for the menu/splash only. **Gameplay output is not implemented for SSD1306 yet**; the menu prevents starting a world in this mode. Set `MINESPCLONE_SSD1306_MENU_ONLY=0` when both displays are connected; the OLED gets its compact 128x64 layout while the ST7735 keeps the full four-row menu and diagnostic footer. The default I2C pins are chosen not to overlap the ST7735 pins.

The SSD1306 canvas binds directly to the 1-bit framebuffer owned by LovyanGFX's `Panel_SSD1306` subclass. The menu renderer writes page-major bytes in place and calls `display(0, 0, 128, 64)` once per menu redraw, avoiding a second 1 KiB framebuffer and a copy.

#### Menu font and diagnostic footer

The TFT and SSD1306 menus share the project font renderer in `firmware/minespclone/fonts.h`, using the variable-width `font_kouzuNx7` face (7-pixel glyph height, 8-pixel line rhythm). The TFT footer keeps `STA <IP>` and `AP <IP> WS:<count> FREE:<KB>K` pinned; the remaining two rows show the newest diagnostic messages. Errors are red, warnings are yellow, and normal messages are light gray. `platformLog()` continues to write to Serial while also feeding the on-screen log, so the menu does not require Serial Monitor to be open.

The firmware enables `MINESPCLONE_FONT_ASSETS_MINIMAL` and includes only the Nx7 font data; the full font collection remains available in `fonts.h` when that guard is not defined.

#### Step 3: Configure, Compile & Flash (`firmware/minespclone/minespclone.ino`)

##### Option A: ESP8266 (160 MHz + LittleFS)

* **Arduino IDE:**
  1. Open `firmware/minespclone/minespclone.ino`.
  2. Select **Tools > Board > esp8266 > LOLIN(WEMOS) D1 R2 & mini**.
  3. Set **Tools > CPU Frequency** to **160 MHz**.
  4. Set **Tools > Flash Size** to **4MB (FS:2MB OTA:~1019KB)**.
  5. Select your **Port** and click **Upload**.

* **Arduino CLI:**
  ```sh
  arduino-cli compile --fqbn esp8266:esp8266:d1_mini:xtal=160,eesz=4M2M -u -p /dev/ttyUSB0 firmware/minespclone/minespclone.ino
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
   * **Serial Monitor Controls (`115200` baud):** `W/A/S/D` to move/navigate, `I/J/K/L` to look/adjust, `Space`/`Enter` to jump/select, `E` to mine, `Q` to place, `M` for menu, or send `SSID=YourNetwork` / `PASS=YourPassword` to save router Wi-Fi credentials.

   * **World save display:** Pressing `M` while playing saves the world and returns to the menu. The ST7735 shows an adaptive square map with four live stages: **red** = unsaved RAM data, **orange** = present in `_dirty.r55`, **yellow** = region currently being compressed, and **green** = compaction committed. Historical compacted snapshots remain black until they are part of the current save operation. The map uses power-of-two aggregation, prioritizes nearby regions, and keeps the progress bar synchronized with the overall save percentage.

---

## Documentation & Project History

* **Development Guide:** [DEVELOPMENT.md](docs/DEVELOPMENT.md)
* **Project History:** [CHANGELOG.md](docs/CHANGELOG.md)