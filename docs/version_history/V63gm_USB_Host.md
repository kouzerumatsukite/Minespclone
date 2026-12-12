# V63gm — USB keyboard / mouse host; font code out of IRAM
**Timestamp:** 2026-12-12 19:47 WITA (UTC+08:00)
Owner's request: drop the leftover IRAM placement of the font code, and add a USB host so a keyboard / mouse can be
plugged straight into the ESP8266.

## Font code out of IRAM
- `font_draw()` and `font_text()` in fonts.h lose `IRAM_ATTR`. It was a leftover from the owner's ESP8266 LED-matrix
  project, where text was drawn inside an interrupt. Minespclone only draws text from the main loop.
- Expected saving: 1,641 B of IRAM (1,490 + 151 B in the V63gh map; V63gh had 329 B free). Not measured yet: no
  ESP8266 build here.

## USB host (Others > Experimental > USB keyboard)
- **Off by default.** The switch is saved in EEPROM +19 (`0xD0 | on`; `CONFIG_EEPROM_BYTES` is now +20, so the
  settings resets erase it too). When on: `[USB] host on ...` in the log, about 630 B of heap (`usbhost::Mem`,
  shown on Memory view > Heap as "USB host"), nothing when off.
- **Wiring (ESP8266):** D+ to GPIO15 (D8), D- to GPIO0 (D3), VBUS to 5 V, GND to GND. Chosen because nothing in
  Minespclone uses those pins and the board still boots with a device plugged in: D8's 10k pull-down doubles as the
  host's D+ pull-down, and the device's 1.5k pull-up on D- holds D3 high at boot. Serial (GPIO1/3) is untouched.
- **What works:** one low-speed device (most plain keyboards and mice; not full-speed gaming gear), no hub, HID boot
  protocol. Up to two interrupt endpoints, so a keyboard+mouse combo receiver works.
- **Input mapping (same as the web controller):** WASD, arrows, Space / Enter, Shift go into the same key bits as
  the browser (`server.h KEY_BITS`), so menus and gameplay take them unchanged. E / Q = mine / place, M / Esc =
  menu, 1-3 = block; mouse moves look around (same scale as pointer lock), left / right button = mine / place.
  Presses and mouse motion in menus are dropped so they cannot fire when the game starts.
- **The row's value:** OFF, ON (looking), KEYB, MOUSE, KB+MS.

### How it works
- `usb_ls.h` (new, platform independent):
  - CRC5 / CRC16, NRZI + bit-stuffing transmit, and a run-length receive decoder. Each run of one line state is
    rounded to whole bits on its own, so a device clock up to 1.5 % off cannot add up.
  - The host state machine: bus reset, GET_DESCRIPTOR (device, configuration), SET_ADDRESS, SET_CONFIGURATION,
    SET_PROTOCOL (boot; a STALL is accepted), then interrupt IN polling with data toggles.
  - HID boot keyboard / mouse mapping.
- `usb_host.h` (new, ESP8266 driver):
  - Timer0 (CCOMPARE0) fires every 1 ms. Each tick sends the low-speed keep-alive EOP, then runs the transaction
    the main loop posted. The reply is captured as runs of CPU cycles, and a data packet is ACKed immediately
    (there is no time to decode first).
  - `usbhost::service()` in `appLoop` decodes the reply and moves the state machine. While enumerating it does up
    to 8 transactions per loop (about 3 ms each at most); in gameplay it never waits.
  - Only `sendLevels`, `capture` and `tick` are in IRAM (estimated 0.5-0.7 KB, not measured), and they touch only
    DRAM and registers, so they are safe while flash is busy.
- Credit: the idea of a bit-banged low-speed host on the ESP8266 came from sdima1357/esp8266_usb_soft_host
  (AGPL-3.0). No code from it is used; usb_ls.h / usb_host.h were written from the USB 1.1 and HID 1.11 specs.

### Risks to check on hardware
- Timer0 with Wi-Fi: some users report problems. This is the main reason the feature is opt-in.
- A tick with a transaction keeps interrupts off for about 100-200 us; the grey OLED's Timer1 pump waits that long.
- At 80 MHz the receive loop has less margin (about 53 cycles per bit); 160 MHz is the safer clock.
- Wi-Fi NMIs can corrupt a packet. CRC catches received ones, and the host retries. A report lost after its ACK is
  fixed by the next one, since keyboards resend their whole state.

## Validation
- Source.
- Host tests: `tests/ui/run.sh` rc=0, including:
  - new `usb_ls_test`:
    - CRC-16/USB check 0xB4C8, CRC-5/USB check 0x19, SETUP token `2D 00 10`, GET_DESCRIPTOR CRC `DD 94`;
    - 2,000 DATA packets through a simulated wire (80 / 160 MHz, device clock ±1.5 %, ±10 cycles jitter): 0 bad;
    - 300 single-level corruptions: none accepted;
    - enumeration and polling against a simulated keyboard+mouse with NAKs, drops, a lost ACK, a STALLed
      SET_PROTOCOL, unplug / replug;
    - mutation-checked: removing the toggle check or the run rounding fails it;
  - new `usb_menu_test`: the menu switch, EEPROM, the device found through `usbhost::service()`, its arrow keys
    moving the menu cursor, switch off frees the heap;
  - `others_menu_test`: Experimental has 6 rows.
- Firmware compile: **not done** (no ESP8266 toolchain here). Things to watch:
  - `timer0_*`, `GPO` / `GPES` / `GPEC` / `GPI`;
  - IRAM after the font move;
  - that `sendLevels` / `capture` / `tick` land in IRAM.
- Hardware: **not run.**
