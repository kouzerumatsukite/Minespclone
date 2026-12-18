---
title: Version in cloud firmware file names
summary: Pages firmware binaries are now named minespclone_<version>_<target>_<mhz>mhz.bin (e.g. minespclone_VNEXT_nosdk_160mhz.bin); manifest.json gains a version field. Workflow-only, not run locally.
---
The deploy job in `.github/workflows/static.yml` reads `MINESPCLONE_VERSION` from
`firmware_version.h` and renames every prebuilt binary to `minespclone_<version>_...bin` before writing
`manifest.json`, so you can tell which version you are about to flash. The web flasher takes file
names from the manifest, so it needs no change.

## Validation
- source exists only; workflow not run (it runs after merge to main).
