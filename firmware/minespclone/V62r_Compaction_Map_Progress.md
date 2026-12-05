# V62r — Compaction Map Progress

At each successful region compaction, the completed base snapshot's 64-entry offset table is still available in the compaction workspace. V62r folds the four vertical subchunk offsets for each of the region's 16 horizontal chunk columns into a 16-bit occupancy mask.

The completion callback receives this mask and paints only occupied columns green. No `mapFileStatuses()` call, file open, or directory scan is performed by the progress callback. The pre-compaction save-map build continues to establish the orange pending-overlay cells; completion changes the committed region's occupied cells to green. Empty columns remain black.

Intermediate progress callbacks carry a zero completion mask and continue to update the `Saving world... N%` label/bar. The optional yellow overlay-cell scan remains available only when `MINESPCLONE_DIAG_SKIP_COMPACTION_MAP_SCAN=0`; the default remains `1`.

The ESP8266 heap floor is restored to 8 KiB for both pool allocation and emergency streaming pressure. This is the free-heap floor after allocation, not a total-RAM reservation.
