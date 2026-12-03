# ESP8266 crash diagnostics (V61y)

## Serial output

At boot, the firmware prints the previous reset reason and the last valid RTC stage:

```text
[BOOT] Reset reason: Hardware Watchdog
[BOOT] Reset info: ...
[CRASH] Previous boot 4 stopped during MENU_RENDER (12)
[CRASH] No matching software postmortem snapshot; use reset reason + last stage
[TRACE] Stage: BOOT
```

Stage messages are emitted only when the stored stage changes. The main loop does not print continuously.

## RTC storage

The diagnostics use ESP8266 RTC user memory through `ESP.rtcUserMemoryRead/Write`:

- RTC user-memory offset 32 (byte 128): 124-byte compact crash record.
- RTC user-memory offset 64 (byte 256): 16-byte stage breadcrumb.
- The first 128 bytes of user RTC memory are intentionally avoided because the ESP8266 Arduino OTA bootloader may use them.

The breadcrumb stores a boot sequence, stage ID, and checksum. It is updated only at setup milestones, application-state changes, and actual menu redraws.

## Software postmortem

`custom_crash_callback()` overrides the weak callback in ESP8266 Arduino Core 3.1.2. The core has already emitted its normal exception/software-WDT stack report before this callback runs. The callback does not call Serial, allocate memory, use Wi-Fi, touch the display, or yield.

It stores exception registers, the active stage, and up to 16 words from the supplied stack range. On the next boot, the snapshot is printed if its boot sequence matches the previous breadcrumb.

## Hardware watchdog limitation

A hard hardware-WDT reset can restart the chip without running the Arduino postmortem callback. In that case, no reliable stack snapshot is available; the reset reason and last RTC stage breadcrumb are the forensic clues. The RTC contents may also be lost after a full power cycle.
