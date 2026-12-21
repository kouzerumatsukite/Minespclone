# ESP8266 cutoff benchmark

The standalone benchmark builds two small bare-metal images with Xtensa GCC 10.3.0. The same benchmark code runs from IRAM and flash. It uses [espemu](https://github.com/Kouzerumatsukite/espemu) at ee14754b810831c3d0653feea3fe44dc14907279 with the default strict non-32-bit access and instruction cache models. Three runs per placement produced identical results.

## Emulated cycles

Values are raw CCOUNT cycles per call, including the loop and indirect call. The control is about 11 cycles. Inputs are synthetic and flash code is warm during most calls.

| Operation | IRAM | Flash |
| --- | ---: | ---: |
| Direct 4+4 decode | 14.0 | 14.0 |
| Direct 5+3 decode | 19.0 | 19.0 |
| Palette 5+3 decode | 22.0 | 22.0 |
| Nibble height | 23.0 | 23.0 |
| Base-9 height | 111.0 | 111.1 |
| 60 B column voxel | 26.5 | 26.6 |
| 2-bit reference lookup | 32.8 | 32.9 |
| 3-bit reference lookup | 36.5 | 36.6 |
| 16-bit reference lookup | 26.6 | 26.7 |
| Aligned flash word and shift | 22.4 | 24.9 |
| Flash byte with exception handler | 72.0 | 72.0 |

Reference lookups include a bounds check and a synthetic pool word read. The flash-byte test triggers the repository's NoSDK non-32-bit transfer handler. Base-9 uses variable division and remainder with ROM arithmetic helpers. All 16,384 sampled heights match individually. Flash byte and word reads also match.

Espemu uses idealized instruction timing and models ROM services. These values compare the compiled loops and do not establish physical cycle counts. Cache misses, game inlining, ray access patterns and interrupts can change the result.

## Memory and pressure

The standalone IRAM image uses 3,052 B IRAM, 4 B mapped flash, 344 B initialized DRAM and 26,896 B BSS. The flash image uses 592 B IRAM, 2,532 B mapped flash and the same DRAM. The stack watermark was 320 B in both. The benchmark includes synthetic data arrays and a 4 KiB watermark region. These sizes describe the benchmark, including its handler and test data.

The synthetic eight-pair allocator blocked a whole-pair allocation with one free half in each pair. Releasing the sibling permitted allocation. Reserving 1, 2 and 4 pairs allowed 7, 6 and 4 whole pairs to stream, respectively, while leaving an edit pair available. A clear, allocate and release cycle cost about 563-569 emulated cycles. This mask allocator exercises pressure and ownership, and its timings do not represent the game allocator.

In the [host survey](INLINE8_SURVEY.md#results), adding independently shared columns to direct 5+3 reduced modeled net occupancy by 3.670 units per 100 samples at 12x12, about 440 B per 100 samples. Three-bit tags and quarter bookkeeping add 177 B of metadata in that configuration. A 60 B record can save 60 B over a binary record when quarters share successfully. Base-9 reduces the height field from 32 B to 26 B, but both fit the same 60 B record and base-9 was much slower here.

Keep nibble columns as a follow-up candidate. Test real streaming, ray and edit workloads before adopting them. Direct 5+3 with two-bit tags remains the simpler first prototype. A full game baseline link was attempted with the Windows Arduino toolchain and Debian PicoLibc and failed with "final link failed: bad value". Game IRAM and DRAM deltas remain unmeasured.

## Reproduction

Build espemu from the pinned revision using its documented build instructions. Use an Xtensa toolchain with GCC, objcopy and size on the same machine.

~~~sh
python tests/esp8266_cutoff/build.py --prefix xtensa-lx106-elf- --out cutoff-build
python tests/esp8266_cutoff/run.py --emu /path/to/esp8266emu --build cutoff-build
~~~

On Windows, pass the full toolchain prefix and the emulator's .exe path. The runner checks UART completion, repeated results, height and flash checksums, and allocation outcomes. It stops its emulator process after the completion marker. No physical board was tested.
