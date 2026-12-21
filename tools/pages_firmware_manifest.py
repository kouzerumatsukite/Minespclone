#!/usr/bin/env python3
"""Publish versioned firmware files and their source provenance for Pages."""
import hashlib
import json
import os
import sys
from datetime import datetime, timezone
from pathlib import Path

from pages_bundles import current_version

entries = [
    # nosdk8266 / nonos8266: CPU MHz x flash (SPI0) MHz; flash 80 = APB/1 (default), 40 = APB/2, 20 = ROM default APB/4
    *[("nosdk8266", "esp8266", m, f"nosdk8266 — {m} MHz, flash {fm} MHz (bare-metal, no Wi-Fi)", f"minespclone_nosdk_{m}mhz_f{fm}.bin", fm)
      for m in (160, 80, 52, 115, 173, 231, 320) for fm in (80, 40, 20)],
    *[("nonos8266", "esp8266", m, f"nonos8266 — {m} MHz, flash {fm} MHz (NONOS SDK + lwIP2 Wi-Fi)", f"minespclone_nonos_{m}mhz_f{fm}.bin", fm)
      for m in (160, 80) for fm in (80, 40, 20)],
    # arduino_esp8266 (80 & 160 MHz)
    ("arduino_esp8266", "esp8266", 160, "arduino_esp8266 — 160 MHz (Arduino core 3.1.2)", "minespclone_arduino_160mhz.bin"),
    ("arduino_esp8266", "esp8266",  80, "arduino_esp8266 — 80 MHz (Arduino core 3.1.2)", "minespclone_arduino_80mhz.bin"),
    # arduino_esp32 (Classic ESP32 DevKit — 240, 160 & 80 MHz merged factory image @ 0x00000)
    ("arduino_esp32",   "esp32",   240, "arduino_esp32 — 240 MHz (default, Classic ESP32 DevKit)", "minespclone_esp32_240mhz.bin"),
    ("arduino_esp32",   "esp32",   160, "arduino_esp32 — 160 MHz (Classic ESP32 DevKit)", "minespclone_esp32_160mhz.bin"),
    ("arduino_esp32",   "esp32",    80, "arduino_esp32 — 80 MHz (low-power Wi-Fi min, Classic ESP32)", "minespclone_esp32_80mhz.bin"),
    # arduino_esp32_core2 (Classic ESP32 DevKit, Arduino core 2.0.17 / IDF 4.4 — leaner binary)
    ("arduino_esp32_core2", "esp32", 240, "arduino_esp32 (core 2.x) — 240 MHz (leaner IDF 4.4, Classic ESP32)", "minespclone_esp32_core2_240mhz.bin"),
    ("arduino_esp32_core2", "esp32", 160, "arduino_esp32 (core 2.x) — 160 MHz (leaner IDF 4.4, Classic ESP32)", "minespclone_esp32_core2_160mhz.bin"),
    ("arduino_esp32_core2", "esp32",  80, "arduino_esp32 (core 2.x) — 80 MHz (leaner IDF 4.4, Classic ESP32)", "minespclone_esp32_core2_80mhz.bin"),
    # nosdk32 (Classic ESP32 bare-metal offline app image @ 0x10000)
    ("nosdk32",             "esp32", 240, "nosdk32 — 240 MHz (default, bare-metal ESP32, no Wi-Fi)", "minespclone_nosdk32_240mhz.bin"),
    ("nosdk32",             "esp32", 160, "nosdk32 — 160 MHz (bare-metal ESP32, no Wi-Fi)", "minespclone_nosdk32_160mhz.bin"),
    ("nosdk32",             "esp32",  80, "nosdk32 — 80 MHz (low-power bare-metal ESP32, no Wi-Fi)", "minespclone_nosdk32_80mhz.bin"),
    # nosdk32_emu (4 MB merged flash image @ 0x00000 for esp-emu / esp32sim / QEMU)
    ("nosdk32_emu",         "esp32", 240, "nosdk32 (4MB merged) — 240 MHz (for esp-emu / esp32sim / QEMU)", "minespclone_nosdk32_240mhz_merged.bin"),
    ("nosdk32_emu",         "esp32", 160, "nosdk32 (4MB merged) — 160 MHz (for esp-emu / esp32sim / QEMU)", "minespclone_nosdk32_160mhz_merged.bin"),
    ("nosdk32_emu",         "esp32",  80, "nosdk32 (4MB merged) — 80 MHz (for esp-emu / esp32sim / QEMU)", "minespclone_nosdk32_80mhz_merged.bin"),
]
site_version = current_version()
provenance = json.loads(Path(sys.argv[1]).read_text())
builds = []
for target, chip, mhz, label, fname, *rest in entries:
    flash_mhz = rest[0] if rest else None
    p = Path("web/prebuilt") / fname
    if not p.is_file() or p.stat().st_size == 0:
        raise SystemExit(f"Missing or empty firmware artifact: {p}")
    source = provenance["nosdk32" if target == "nosdk32_emu" else target]
    ver = source["version"]
    factory = provenance["arduino_esp32_core2"] if target == "nosdk32_emu" else None
    # Merged emulator images contain both the NoSDK app and an Arduino bootloader.
    file_version = ver if not factory or factory["version"] == ver else f"{ver}-boot-{factory['version']}"
    fname = fname.replace("minespclone_", f"minespclone_{file_version}_", 1)
    p = p.rename(Path("web/prebuilt") / fname)
    data = p.read_bytes()
    builds.append({
        "id": f"{target}_{mhz}mhz" + (f"_f{flash_mhz}" if flash_mhz else ""),
        "target": target,
        "chip": chip,
        "mhz": mhz,
        "label": label,
        "version": ver,
        "commit": source["commit"],
        "file": fname,
        "size": len(data),
        "sha256": hashlib.sha256(data).hexdigest(),
        "offset": "0x10000" if target == "nosdk32" else "0x00000",
    })
    if flash_mhz:
        builds[-1]["flash_mhz"] = flash_mhz
    if factory:
        builds[-1].update(factory_version=factory["version"], factory_commit=factory["commit"])
    zname_raw = fname.replace(f"minespclone_{file_version}_", "minespclone_", 1).replace("_merged.bin", ".bin").replace(".bin", ".zip")
    zp_raw = Path("web/prebuilt") / zname_raw
    zname = zname_raw.replace("minespclone_", f"minespclone_{ver}_", 1)
    zp = Path("web/prebuilt") / zname
    if zp_raw.is_file() and not zp.exists():
        zp_raw.rename(zp)
    if zp.is_file() and zp.stat().st_size > 0:
        zdata = zp.read_bytes()
        builds[-1]["symbols"] = zname
        builds[-1]["symbols_size"] = len(zdata)
        builds[-1]["symbols_sha256"] = hashlib.sha256(zdata).hexdigest()
manifest = {
    "generated_at": datetime.now(timezone.utc).strftime("%Y-%m-%dT%H:%M:%SZ"),
    "version": site_version,
    "commit": os.environ.get("PAGES_REVISION", ""),
    "builds": builds,
}
Path("web/prebuilt/manifest.json").write_text(json.dumps(manifest, indent=2) + "\n")
