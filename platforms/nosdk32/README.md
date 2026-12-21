# Minespclone `nosdk32` (Bare-Metal Offline ESP32)

Experimental bare-metal offline rendering target for classic **ESP32** (`esp32dev`):
- **Zero FreeRTOS, zero ESP-IDF, zero Wi-Fi/BLE blobs** — pure C/C++17 + Minespclone engine + LittleFS v2.9.3.
- **Displays:** ST7735 TFT over polled hardware VSPI (`SPI3`, SCK=18, MOSI=23, CS=5, DC=2, RST=4) and/or SSD1306 OLED over open-drain I2C (SDA=21, SCL=22).
- **Input:** Serial UART0 keyboard/mouse (`115200` baud).

## CPU clock

The ESP-IDF 2nd-stage bootloader hands over at 80 MHz. `nosdk32_clock_init()` (in `nosdk32_boot.c`) switches the BBPLL to `MAIN_MHZ` (80, 160 or 240) before anything else runs, following ESP-IDF v4.4 `rtc_clk.c`, and reads the real clock back into `nosdk_cpu_mhz` for `millis()`/`micros()`. The boot log prints `[nosdk32] CPU <n> MHz (MAIN_MHZ <m>, XTAL <x> MHz)`.

## Build

Requires `xtensa-esp32-elf-gcc` / `xtensa-esp32-elf-g++` (auto-detected from `PATH`, PlatformIO `~/.platformio/packages/`, or ESP-IDF `~/.espressif/tools/`) and `esptool`:

```bash
./platforms/nosdk32/build-nosdk32.sh
```

Output:
- `platforms/nosdk32/build/minespclone_nosdk32.elf`
- `platforms/nosdk32/build/minespclone_nosdk32.bin`

## Flash (app partition at `0x10000`)

```bash
python3 -m esptool --chip esp32 --baud 460800 write_flash 0x10000 platforms/nosdk32/build/minespclone_nosdk32.bin
```

## Merged 4 MB image (for `esp-emu`, `esp32sim`, or QEMU)

Emulators boot from the classic ESP32 mask ROM (`0x1000`), so wrap the `0x10000` app image with a bootloader + partition table:

```bash
python3 platforms/nosdk32/make-merged-bin.py \
  --app platforms/nosdk32/build/minespclone_nosdk32.bin \
  --from-factory web/prebuilt/minespclone_esp32_core2_240mhz.bin \
  --out platforms/nosdk32/build/minespclone_nosdk32_merged_4mb.bin
```
