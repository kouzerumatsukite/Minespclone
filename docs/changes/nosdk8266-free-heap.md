---
title: Correct NoSDK ESP8266 free heap reporting
summary: Read the allocator's real heap break so RAM allocated to the world pool no longer shows as free.
---
Picolibc advances its own `sbrk` break, not the firmware's Newlib-compatible `_sbrk` counter. The meter used to count already committed RAM as part of the unused tail. Read the live break via `sbrk(0)` and add the bytes that libc reports on its free list. This corrects both telemetry and the existing pool/streamer heap guards without changing their thresholds. Total free heap is not the size of the largest contiguous free block.

## Validation
- Firmware compile: bare-metal ESP8266 (160 MHz, flash 80 MHz, Picolibc).
- espemu: a temporary 4,096 B allocation probe moved free heap from 60,172 B to 56,068 B and back to 60,172 B after free.
- espemu: V64az, Riverlands, 96×96 window, Auto pool allocated 210 × 240 B and reported 9,764 B free. Streaming peaked at 206/210 slots with no resets or chunk load failures.
- Physical hardware and the Windows toolchain were not tested.
