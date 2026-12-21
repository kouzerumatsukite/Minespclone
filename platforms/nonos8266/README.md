# Minespclone `nonos8266` (Minimal `ESP8266_NONOS_SDK` + Wi-Fi Target)

Experimental lightweight ESP8266 firmware target that links directly against Espressif's **`ESP8266_NONOS_SDK` (`NONOSDK22x_190703`) + `lwIP2` (`liblwip2-536`, Lower Memory)** without Arduino `core.a`, `LovyanGFX`, `ESPAsyncWebServer`, `ESPAsyncTCP`, `ESP8266mDNS`, or `DNSServer`.

It sits right between the full **Arduino ESP8266** build and bare-metal **`nosdk8266`**: you keep real Wi-Fi + browser WebSocket controller + LittleFS while reclaiming IRAM, DRAM, and flash.

## Footprint Comparison (160 MHz, `4M2M`, `vt=flash`)

| Metric | Arduino ESP8266 (`3.1.2`) | **`nonos8266` (Wi-Fi + lwIP2)** | `nosdk8266` (No Wi-Fi) |
| --- | ---: | ---: | ---: |
| **IRAM (`.text`)** | 32,055 / 32,768 B (97.8%) | **27,840 / 32,768 B (85.0%)** | 3,936 / 32,768 B (12.0%) |
| **Static DRAM** | 44,972 / 80,192 B (56.1%) | **41,320 / 81,920 B (50.4%)** | 9,024 / 81,920 B (11.0%) |
| **Free DRAM at boot** | 35,220 B (34.39 KiB) | **40,600 B (39.65 KiB)** | 66,752 B (65.19 KiB) |
| **Flash (`.irom0.text`)** | 794,632 B (776.0 KiB) | **628,948 B (614.2 KiB)** | 349,080 B (340.9 KiB) |

## What's Inside

- **`nonos_boot.c`**: `app_entry` → `call_user_start` → `user_init()`, cooperative `system_os_task` running `setup()`/`loop()` without starving Wi-Fi/lwIP, nested `ets_intr_lock`/`ets_intr_unlock`, compact coalescing free-list heap allocator shared between C/C++ and NONOS SDK (`pvPort*`/`vPortFree`) over `[_heap_start, 0x3FFFC000)`, UART0 115200, Timer0 ISR for `usb_host.h`, and Wi-Fi-safe `spi_flash_*` hooks for LittleFS.
- **`shim/ESP8266WiFi.h`**: Real NONOS SDK Wi-Fi wrapper (`STA`, `SoftAP`, `AP+STA`, async scan, RSSI, IP info).
- **`shim/ESPAsyncWebServer.h`**: Minimal raw-lwIP TCP HTTP + RFC 6455 WebSocket server (lazy-allocated connections, Basic Auth, query/POST params, streaming `send_P`/LittleFS responses in 512 B chunks directly from flash without copying HTML into DRAM, inline SHA-1 + Base64 WebSocket handshake).
- **Shared with `platforms/nosdk8266/`**: Reuses `platforms/nosdk8266/littlefs/` (upstream LittleFS v2.9.3, BSD-3-Clause) and `platforms/nosdk8266/shim/LovyanGFX.hpp` (bare-metal HSPI ST7735 driver, 0 B IRAM).

## Build

Requires `esp8266:esp8266` installed via Arduino IDE / `arduino-cli` (or set `NONOS_SDK_DIR=/path/to/tools/sdk` and `XTENSA_CC`):

```sh
# Linux / macOS / WSL2 (default: 160 MHz, 32 KiB IRAM + 32 KiB ICACHE)
./platforms/nonos8266/build-nonos.sh

# Optional: 48 KiB IRAM + 16 KiB ICACHE split
MMU_4816=1 ./platforms/nonos8266/build-nonos.sh
```

```bat
REM Windows
nonos8266\build-nonos.bat
```

## Status & Limitations

- **Verified:** Compiles and links cleanly with `xtensa-lx106-elf-gcc` (10.3.0) against `NONOSDK22x_190703` + `liblwip2-536.a`. **Not yet flashed or runtime-tested on physical ESP8266 hardware.**
- **SoftAP DHCP:** `liblwip2-536.a` delegates SoftAP DHCP server start/stop to external `dhcps_start_LWIP2`/`dhcps_stop` hooks (currently weak stubs in `nonos_boot.c`), so STA mode (router DHCP) works directly while SoftAP mode requires a static client IP unless a tiny UDP-67 DHCP responder is linked.
- **Display mode:** Forces TFT-only (`MINESPCLONE_DISPLAY=1`) via the bare-metal HSPI ST7735 driver.
