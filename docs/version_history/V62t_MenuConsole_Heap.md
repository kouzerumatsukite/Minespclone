# V62t — Heap-Allocate Menu Console History

- Replace `MenuConsole`'s inline `char[32][24]` and `uint16_t[32][24]` history planes (2,304 bytes total) with one 2,304-byte heap block.
- Keep the global `MenuConsole` object and all existing `menu_console.*` call sites intact; only the backing history storage moves.
- Allocate lazily on the first non-empty `print()` call. Constructing the global object, clearing an unused console, and rendering an unused console do not allocate the history block.
- Initialize the character plane to spaces and the RGB565 plane to zero after successful allocation.
- If allocation fails, output is dropped safely and read accessors return blank/default values. Later print calls retry allocation, allowing recovery if heap becomes available.
- `clear()` preserves an existing allocation but does not allocate one if the console has never been used.
- The two planes share one allocation: 768 bytes of characters followed by 1,536 bytes of RGB565 colors. The color plane starts at an even offset.

## Expected memory effect

- Static DRAM no longer contains the 2,304-byte history arrays; only the small `MenuConsole` state/pointer object remains.
- The history consumes 2,304 bytes of heap only after the first non-empty console write.
- Expected static-RAM reduction on the ESP8266 target is approximately 2.29 KiB, subject to target ABI/layout and linker confirmation.

## Validation

- Host C++11 compile with `-Wall -Wextra -Werror` passed.
- Host behavior checks passed for initially empty reads, first-write allocation, line output, clear-and-reuse, and blank defaults.
- No ESP8266 cross-build or hardware heap measurement is claimed. Verify the new map and startup/runtime heap on the target.
