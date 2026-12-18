# V64w — Version in cloud firmware file names

**Timestamp:** 2026-12-19 01:00 WITA (UTC+08:00), merge time (assigned by tools/release_bump.py)

The deploy job in `.github/workflows/static.yml` reads `MINESPCLONE_VERSION` from
`firmware_version.h` and renames every prebuilt binary to `minespclone_<version>_...bin` before writing
`manifest.json`, so you can tell which version you are about to flash. The web flasher takes file
names from the manifest, so it needs no change.

## Validation
- source exists only; workflow not run (it runs after merge to main).
