# V64ad — Bare-metal flash clock set to 80 MHz

**Timestamp:** 2026-12-19 11:21 WITA (UTC+08:00), merge time (assigned by tools/release_bump.py)

The ROM bootloader leaves the flash clock at APB/4 and the SDK startup (which applies the header's flash
frequency) is skipped on bare-metal. Logic-analyzer captures in the emulator work showed cache-miss CS pulses
of 7.58 us (80 MHz build) and 11.7 us (52 MHz build), i.e. APB/4. Both targets now write SPI0 CLOCK
(0x60000218) with the cache disabled and IRQs masked: `FLASH_MHZ=80` -> SPI_CLK_EQU_SYSCLK, `40` -> /2, lower -> unchanged.

## Validation
- level 1 source only; compile and hardware not yet run. Risk: some flash chips fail at 80 MHz DIO; build with FLASH_MHZ=40 to fall back.
