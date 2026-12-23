# Power-cut test for R55 and R6E1 (ESP8266, nosdk8266 image)

**This overwrites the board's stored world.** The image formats LittleFS (flash 0x200000-0x3F7FFF) on first boot and uses sectors 0x3F8000 and 0x3F9000 for its own log. Use a board whose world you do not need.

What it tests: the real R55 store (`regionstore::append` dirty log plus `compact`, 2 banks x 2 files, as on main V64dv, default read path) and R6E1 (`tools/sol_r64_eof.h`, commit 5ee25b5) on real LittleFS on real flash, while you pull the power. It is not the whole game save path: the world metadata temp/backup rename in `storage.h` and the Arduino-core LittleFS are not exercised (this is the bare-metal nosdk8266 build with upstream LittleFS 2.9.3).

## How it knows what was acknowledged
A small log in two spare flash sectors, written with the ROM flash calls and no LittleFS. After a store reports success for edit n, the firmware writes "edit n acknowledged" there (checksummed 16-byte records; a torn record is ignored). Edits are a fixed function of (store, n), so after any reboot the expected contents are known: edits 1..ack must be present with the right value, edit ack+1 (the one in flight) may be old or whole, nothing else may differ. Any other result is a FAIL. Mount failure also counts as a FAIL (the production `LittleFS.begin()` would silently format instead; this test does not).

## Files
- `prebuilt/pc_V64dv_v3.bin`: the test image (flash at 0x0). It can be written over a running V2 test: the storage area and the counters are kept.
- `prebuilt/pc_V64dv_v2.bin`: the previous image (first one run on a real board).
- `prebuilt/pc_V64dv_v3_selftest_lose_edit.bin`: same, but it deliberately loses one acknowledged R6E1 edit. It must end in FAIL; use it once to see what a FAIL looks like.
- `build.py`, `powercut_hw.cpp`, `emu_run.py` (emulator cut chains).

## Flash it (Windows)
```
pip install esptool
python -m esptool --chip esp8266 --port COM3 erase_flash
python -m esptool --chip esp8266 --port COM3 --baud 460800 write_flash --flash_mode dio --flash_size 4MB 0x0 pc_V64dv_v3.bin
```
If it does not boot, retry with `--flash_mode dout`. Do `erase_flash` every time you start a new test run.

### Or with the web flasher (espemu `flasher.html`)
Load the .bin at 0x00000, keep flash mode and size on "Keep from file", leave Avoid empty, and **untick "Skip bad sectors"**. Leave Relocate, Find bad sectors and Shift unticked: this image checks its own layout, and moved code would be reported as wrong contents. With "Skip bad sectors" ticked (the default) a sector that cannot be written is left out, the page still ends with "Done!", and its CRC line only covers the decoded data, not the flash. The flasher does not erase the storage area. That is fine: the first boot formats it. To restart a test that already ran, send `ZZZ` over serial and power-cycle.

## Boot check
The first serial line comes from code in RAM, before anything runs from flash:
```
[PC] boot check: flash contents OK; program reads at ROM clock OK, 40 MHz OK, 80 MHz OK, 80 MHz + IO_MUX bit 8 OK, 80 MHz Espressif way OK
[PC] ROM flash registers: SPI_CTRL=0xe8a313 SPI_CLOCK=0x3043 IO_MUX_CONF=0x0
```
- `flash contents WRONG, wrong sectors: 0x1a000`: that part of the image is not in flash. Flash again; if the same sector returns, it is bad, so use another board.
- `ROM clock WRONG`: the contents are right but the chip cannot fetch them.
- `40 MHz` / `80 MHz WRONG`: information only. The test runs at the ROM's clock (about 20 MHz). `80 MHz` is what nosdk8266 and nonos8266 write for `FLASH_MHZ=80` (SPI0 CLOCK only). The next two also set IO_MUX bit 8 (0x60000800), which Espressif's `esp_spi_flash_init()` sets for 80 MHz. On the owner's board (2026-12-24) the first one read about 99.7 % of the words wrong and 40 MHz was fine; with the bit set, both other ways read everything correctly.

The board stops after either of the first two. The V64du image had no check and ran the flash at 80 MHz (the nosdk8266 default, never confirmed on a board). It died on the owner's board with `Fatal exception (0)`, `epc1=0x4021a348`, the first instruction of `setup()`.

V2 stopped with `store refused an edit` (store R6E1, key 0) if a cut landed between the two renames of an R6E1 compaction. That is not a lost edit: `compact()` refuses until the next `append()` puts the file back. V3 retries after that edit.

`[PC] R55 store reads:` splits the check's time by where `regionstore::scanDetailed()` found each record.

## Counters
`boots` and `passes` only count boots that finished the check. The `cuts:` numbers also count a restart during the check again for the same unfinished operation, so their sum can be higher than the number of power cuts.

## Run the test
1. Power the board. Optional: serial monitor at 115200. The first boot formats (a few seconds), prints `[PC] VERIFY PASS`, and the LED (GPIO2, and GPIO16 on NodeMCU) blinks 3 times.
2. After the 3 blinks the board edits both stores nonstop; the LED toggles slowly. Pull the USB power at any random moment, wait a second, plug it in again. Repeat. Mix short (1-2 s) and longer (10-20 s) runs. 100 or more cuts is a good target.
3. Each boot checks everything. 3 blinks = PASS. **Fast flashing forever = FAIL**, the board stops editing and keeps the evidence.
4. Serial: `S` prints counters, `ZZZ` wipes the test state (then power-cycle and flash/erase again).

## What to send back
- Whether it ever went into fast flashing (FAIL). If yes: the serial line `[PC] VERIFY FAIL ...` or `FAIL LATCHED ...`, and do not reflash; optionally `python -m esptool --port COM3 read_flash 0 0x400000 board.bin`.
- Otherwise, with the board connected and serial open, the last `[PC] boot ...` line (it has the number of boots, acknowledged edits, how many 4 KiB checkpoint boundaries R55 logs crossed, and how many cuts landed during an R55 edit, R6E1 edit, R55 or R6E1 compaction, or idle).
- Board model, and approximate number of cuts.

## Emulator
`python3 tools/powercut_hw/build.py OUT` (needs `apt install gcc-xtensa-lx106 binutils-xtensa-lx106 picolibc-xtensa-lx106-elf`), then
`python3 tools/powercut_hw/emu_run.py /path/to/esp8266emu OUT/pc.bin WORKDIR 300 SEED 900`. Planted-fault builds: `build.py OUT -DPC_PLANT=1` (R55) or `=2` (R6E1) with `EXPECT_FAIL=1`.
