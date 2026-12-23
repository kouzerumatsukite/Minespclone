---
title: Compare storage layouts at equal observed memory
summary: Add ESPemu storage recovery and memory experiments with reproducible results.
---
The experimental LittleFS comparison records sampled peak memory, traffic, and interruption recovery for R55 and two R64 layouts. Production defaults remain unchanged.

## Validation

- ESPemu passed 58 sampled interruption and reboot cases and the clean reboot checks.
- Physical power loss and full-length cross-layout testing remain open.
