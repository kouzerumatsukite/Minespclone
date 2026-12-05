# V62l — Save and Compaction Stack Isolation

- Add per-call continuation-stack probes around the world stop/save path and its major phases.
- Add nested probes for dirty-region collection/sorting, each compacted region, region scan/write/finish/verify/commit phases, and compaction progress callbacks.
- Persist nested phase breadcrumbs before each measured operation and restore the parent breadcrumb on normal return, so a fault before return still identifies the active phase.
- Keep probe scratch counters in static storage to avoid adding automatic locals to the constrained ESP8266 continuation stack.
- Expand the isolated probe-stage registry and change the RTC snapshot magic to reject V62k records.
- Preserve save semantics, storage transaction order, renderer algorithms, and scheduler behavior.

Validation: source-level checks, RTC layout checks, ZIP integrity, and patch application. Full ESP8266 compile and hardware test not performed.
