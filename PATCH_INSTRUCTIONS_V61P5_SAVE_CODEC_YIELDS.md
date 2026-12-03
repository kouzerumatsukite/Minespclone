# V61p.5 save-codec cooperative-yield patch

Base: V61p.5 with sticky-status one-pixel correction.

## Apply
1. Back up the project and saved-world files.
2. Extract this patch ZIP over the project root, preserving directory paths.
3. Rebuild and flash the ESP8266 firmware.
4. Test an ordinary save and a quit/save flow. Watch the progress UI and Serial output; confirm compression, compaction verification, and checksum work remain responsive.
5. Reload the saved world and verify the latest player position and world contents.

The patch adds periodic `platformYield()` callbacks inside codec encode/decode and checksum loops. It does not alter the encoded file format or the crash-safe rename sequence.

Native tests pass. ESP8266 target compilation and physical hardware testing are still required. If resets continue, capture the reset reason and boot log; watchdog starvation is only one possible cause.
