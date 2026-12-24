"""Repository paths shared by the firmware tools and release checks."""
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
# Keep these repository-relative so they also work as Git paths and map keys.
FIRMWARE_DIR = "firmware/minespclone"
VERSION_H = f"{FIRMWARE_DIR}/src/core/firmware_version.h"

if __name__ == "__main__":
    print(VERSION_H)
