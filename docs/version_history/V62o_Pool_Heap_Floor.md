# V62o — ESP8266 Pool Memory Budget

The ESP8266 pool allocator now uses an 8 KiB (8,192-byte) free-heap floor. This is a byte floor, not 8,192 KiB.

The floor has two roles:

1. The streaming emergency threshold: farthest sub-chunk eviction begins when free heap falls below 8 KiB.
2. The pool allocation constraint: a new or replacement pool is allocated only if the actual free heap after `malloc()` remains at least 8 KiB.

The auto-sizing budget subtracts that same floor from currently available heap (plus the old pool's recoverable capacity when resizing). Requested pool sizes still fall back in four-slot steps down to the existing 16-slot minimum.

The allocator intentionally verifies the post-`malloc()` heap as well as checking the requested size beforehand. This protects against allocator metadata and avoids accepting a candidate that nominally fits but crosses the actual floor.

ESP32 and generic/non-ESP8266 targets retain their previous thresholds and allocation margins. They are not part of this tuning change.


An explicit nonzero `cfg.max_pool_slots` remains a user-selected cap. A log reporting `target 24` is consistent with a manual 24-slot preference; changing the floor alone will make that request easier to satisfy, but will not automatically raise it to 32. Set Pool Preference to Auto to let the 8 KiB budget determine the target.
