# V62q — Save Progress UI Restoration

V62q restores the TFT progress label and bar during quit-time region compaction.
The compaction callback displays `Saving world... N%` as the completed/current
region progress changes.

The change is deliberately narrow:

- `MINESPCLONE_DIAG_QUIET_COMPACTION_LCD` defaults to `0` (normal progress UI).
- `MINESPCLONE_DIAG_SKIP_COMPACTION_MAP_SCAN` remains `1` (no additional
  progress-only LittleFS map-status scans or map-cell painting).
- Set `MINESPCLONE_DIAG_QUIET_COMPACTION_LCD=1` to restore the quiet-display
  experiment for A/B testing.

Only progress text/bar rendering is restored. The save transaction, record
append and torn-tail repair, quit-only compaction, heap-scoped temporary
workspace, cancellation polling, and cooperative yielding are unchanged.
