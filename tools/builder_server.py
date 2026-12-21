#!/usr/bin/env python3
"""
Minespclone Local Web Builder & Flasher Bridge (Windows + Linux + macOS).
Zero third-party dependencies (Python 3 standard library only).

Serves the repository over http://127.0.0.1:<port>/web/flasher.html and exposes
local build + optional esp8266emu test endpoints so you can build, verify, and
flash ESP8266 firmware directly from the browser without touching CMD or an IDE.
"""

import argparse
import base64
import glob
import hashlib
import hmac
import secrets
import http.server
import json
import os
import platform
import shutil
import socketserver
import struct
import tarfile
import zipfile
import subprocess
import sys
import threading
import time
import urllib.parse
import urllib.request
import webbrowser
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
IS_WINDOWS = os.name == "nt"
BUILD_CACHE_DIR = ROOT / ".builder_cache"
TOOLS_BIN_DIR = BUILD_CACHE_DIR / "tools" / "bin"
EMU_CACHE_DIR = BUILD_CACHE_DIR / "esp8266-emulator"
EMU_COMMIT = "c4c840d59b6081c01cab56c6079fc089243c294d"
EMU_ZIP_URL = f"https://github.com/digitake/esp8266-emulator/archive/{EMU_COMMIT}.zip"
DEFAULT_ALLOWED_ORIGINS = {"https://kouzerumatsukite.github.io"}
ALLOWED_ORIGINS = set(DEFAULT_ALLOWED_ORIGINS)
SESSION_TOKEN = secrets.token_urlsafe(16)
ESP8266_BOARD_URL = "http://arduino.esp8266.com/stable/package_esp8266com_index.json"


def find_arduino_cli():
    exe = "arduino-cli.exe" if IS_WINDOWS else "arduino-cli"
    for candidate in (
        str(TOOLS_BIN_DIR / exe),
        shutil.which("arduino-cli"),
        str(Path.home() / ".local" / "bin" / exe),
    ):
        if candidate and Path(candidate).is_file():
            return candidate
    return None


def find_esp8266_arduino_pkg():
    bases = []
    if IS_WINDOWS and os.environ.get("LOCALAPPDATA"):
        bases.append(Path(os.environ["LOCALAPPDATA"]) / "Arduino15" / "packages" / "esp8266")
    bases.append(Path.home() / ".arduino15" / "packages" / "esp8266")
    bases.append(Path.home() / "Library" / "Arduino15" / "packages" / "esp8266")
    for base in bases:
        hw_dirs = sorted(glob.glob(str(base / "hardware" / "esp8266" / "*")))
        gcc_dirs = sorted(glob.glob(str(base / "tools" / "xtensa-lx106-elf-gcc" / "*" / "bin")))
        if hw_dirs and gcc_dirs:
            return Path(hw_dirs[-1]), Path(gcc_dirs[-1])
    return None, None


def find_nosdk_gcc():
    if not IS_WINDOWS and Path("/usr/bin/xtensa-lx106-elf-gcc").is_file():
        return "/usr/bin/xtensa-lx106-elf-gcc"
    found = shutil.which("xtensa-lx106-elf-gcc")
    if found:
        return found
    _, gcc_bin = find_esp8266_arduino_pkg()
    if gcc_bin:
        exe = gcc_bin / ("xtensa-lx106-elf-gcc.exe" if IS_WINDOWS else "xtensa-lx106-elf-gcc")
        if exe.is_file():
            return str(exe)
    return None


def find_emulator():
    exe = "esp8266emu.exe" if IS_WINDOWS else "esp8266emu"
    env_p = os.environ.get("ESP8266EMU")
    for cand in (
        env_p,
        str(EMU_CACHE_DIR / "build" / exe),
        str(ROOT.parent / "esp8266-emulator" / "build" / exe),
        shutil.which("esp8266emu"),
        "/tmp/esp8266-emulator/build/esp8266emu",
    ):
        if cand and Path(cand).is_file():
            return cand
    return None


def emulator_capabilities(emu_path: str):
    if not emu_path:
        return False, False
    try:
        res = subprocess.run([emu_path, "--help"], capture_output=True, text=True, timeout=5)
        txt = (res.stdout or "") + (res.stderr or "")
        return ("--st7735-out" in txt), ("--ssd1306-out" in txt)
    except Exception:
        return False, False


def emulator_supports_hspi(emu_path: str) -> bool:
    return emulator_capabilities(emu_path)[0]


def sha256_file(path: Path) -> str:
    h = hashlib.sha256()
    with open(path, "rb") as f:
        for chunk in iter(lambda: f.read(65536), b""):
            h.update(chunk)
    return h.hexdigest()


def elf_to_nosdk_bin(elf_path: Path, out_bin: Path, flash_mode: str = "dio"):
    """Zero-dependency ELF32 -> ESP8266 v1 single merged flash image."""
    mode_map = {"qio": 0, "qout": 1, "dio": 2, "dout": 3}
    spi_mode = mode_map.get(flash_mode.lower(), 2)
    raw = elf_path.read_bytes()
    if len(raw) < 52 or raw[:4] != b"\x7fELF" or raw[4] != 1 or raw[5] != 1:
        raise RuntimeError("Invalid 32-bit little-endian ELF")
    entry = struct.unpack_from("<I", raw, 24)[0]
    shoff = struct.unpack_from("<I", raw, 32)[0]
    shentsize, shnum, shstrndx = struct.unpack_from("<HHH", raw, 46)
    str_off = struct.unpack_from("<I", raw, shoff + shstrndx * shentsize + 16)[0]

    ram_segs = []
    irom_segs = []
    for i in range(shnum):
        base = shoff + i * shentsize
        _, sh_type, sh_flags, sh_addr, sh_offset, sh_size = struct.unpack_from("<IIIIII", raw, base)
        if sh_type != 1 or not (sh_flags & 2) or sh_size == 0 or sh_addr < 0x3FFE0000:
            continue
        data = raw[sh_offset : sh_offset + sh_size]
        if sh_addr >= 0x40200000:
            irom_segs.append((sh_addr - 0x40200000, data))
        else:
            if len(data) % 4:
                data += b"\x00" * (4 - (len(data) % 4))
            ram_segs.append((sh_addr, data))

    hdr = bytearray(struct.pack("<BBBBI", 0xE9, len(ram_segs), spi_mode, 0x40, entry))
    csum = 0xEF
    for addr, data in ram_segs:
        hdr += struct.pack("<II", addr, len(data)) + data
        for b in data:
            csum ^= b
    pad = (15 - (len(hdr) % 16)) % 16
    hdr += b"\x00" * pad + bytes([csum])

    max_end = max([len(hdr)] + [off + len(d) for off, d in irom_segs])
    img = bytearray(b"\xff" * max_end)
    img[0 : len(hdr)] = hdr
    for off, data in irom_segs:
        img[off : off + len(data)] = data
    out_bin.parent.mkdir(parents=True, exist_ok=True)
    out_bin.write_bytes(img)
    return out_bin



def arduino_cli_download_url():
    sys_name = platform.system().lower()
    mach = platform.machine().lower()
    is_arm64 = mach in ("arm64", "aarch64")
    if sys_name == "windows":
        return "https://downloads.arduino.cc/arduino-cli/arduino-cli_latest_Windows_64bit.zip", "zip"
    if sys_name == "darwin":
        arch = "ARM64" if is_arm64 else "64bit"
        return f"https://downloads.arduino.cc/arduino-cli/arduino-cli_latest_macOS_{arch}.tar.gz", "tar.gz"
    arch = "ARM64" if is_arm64 else "64bit"
    return f"https://downloads.arduino.cc/arduino-cli/arduino-cli_latest_Linux_{arch}.tar.gz", "tar.gz"


def download_file(url: str, dest: Path, log_fn):
    dest.parent.mkdir(parents=True, exist_ok=True)
    log_fn(f"[INSTALL] Downloading {url}...\n")
    got = 0
    total = 0
    last_pct = -20
    for attempt in range(8):
        headers = {"User-Agent": "Minespclone-Builder/1.0"}
        if got > 0:
            headers["Range"] = f"bytes={got}-"
        req = urllib.request.Request(url, headers=headers)
        mode = "r+b" if (got > 0 and dest.exists()) else "wb"
        with urllib.request.urlopen(req, timeout=120) as resp, open(dest, mode) as out:
            if got == 0:
                total = int(resp.headers.get("Content-Length") or 0)
            elif resp.status != 206:
                # Server ignored Range; restart from 0
                got = 0
                total = int(resp.headers.get("Content-Length") or 0)
                out.seek(0)
                out.truncate(0)
            else:
                out.seek(got)
            while True:
                chunk = resp.read(131072)
                if not chunk:
                    break
                out.write(chunk)
                got += len(chunk)
                if total > 0:
                    pct = int(got * 100 / total)
                    if pct >= last_pct + 20:
                        last_pct = pct
                        log_fn(f"[INSTALL]   {pct}% ({got // 1024} / {total // 1024} KiB)\n")
        if total == 0 or got >= total:
            return
        log_fn(f"[INSTALL] Resuming download at {got // 1024} / {total // 1024} KiB...\n")
    raise RuntimeError(f"Download incomplete ({got} / {total} bytes) for {url}")


def ensure_arduino_cli(log_fn):
    cli = find_arduino_cli()
    if cli:
        return cli
    url, kind = arduino_cli_download_url()
    TOOLS_BIN_DIR.mkdir(parents=True, exist_ok=True)
    archive = BUILD_CACHE_DIR / ("arduino-cli." + kind)
    download_file(url, archive, log_fn)
    exe_name = "arduino-cli.exe" if IS_WINDOWS else "arduino-cli"
    target_exe = TOOLS_BIN_DIR / exe_name
    if kind == "zip":
        with zipfile.ZipFile(archive, "r") as zf:
            for member in zf.namelist():
                if Path(member).name == exe_name:
                    with zf.open(member) as src_f, open(target_exe, "wb") as dst_f:
                        shutil.copyfileobj(src_f, dst_f)
                    break
    else:
        with tarfile.open(archive, "r:gz") as tf:
            for member in tf.getmembers():
                if Path(member.name).name == exe_name:
                    f = tf.extractfile(member)
                    if f:
                        with open(target_exe, "wb") as dst_f:
                            shutil.copyfileobj(f, dst_f)
                    break
    archive.unlink(missing_ok=True)
    if not target_exe.is_file():
        raise RuntimeError(f"Failed to extract {exe_name} from archive.")
    if not IS_WINDOWS:
        target_exe.chmod(0o755)
    log_fn(f"[INSTALL] Installed arduino-cli to {target_exe}\n")
    return str(target_exe)



def find_host_cc():
    for cand in ("cc", "gcc", "clang"):
        found = shutil.which(cand)
        if found:
            return found
    if IS_WINDOWS:
        for cand in (
            r"C:\msys64\ucrt64\bin\gcc.exe",
            r"C:\msys64\mingw64\bin\gcc.exe",
            r"C:\mingw64\bin\gcc.exe",
            r"C:\Program Files\LLVM\bin\clang.exe",
        ):
            if Path(cand).is_file():
                return cand
    return None


def apply_unified_patch(root_dir: Path, patch_path: Path):
    """Minimal zero-dependency unified diff applier (no git required)."""
    lines = patch_path.read_text(encoding="utf-8").splitlines(keepends=True)
    i = 0
    n = len(lines)
    while i < n:
        if not lines[i].startswith("--- "):
            i += 1
            continue
        i += 1
        if i >= n or not lines[i].startswith("+++ "):
            raise RuntimeError("Malformed unified patch header.")
        target_rel = lines[i][4:].strip()
        if target_rel.startswith("b/"):
            target_rel = target_rel[2:]
        i += 1
        file_path = root_dir / target_rel
        orig = file_path.read_text(encoding="utf-8").splitlines(keepends=True)
        out = []
        pos = 0
        while i < n and lines[i].startswith("@@ "):
            hdr = lines[i]
            # Parse @@ -old_start[,old_cnt] +new_start[,new_cnt] @@
            old_part = hdr.split(" ", 3)[1]  # e.g. -42,7
            old_start = int(old_part.split(",")[0][1:])
            i += 1
            target_idx = max(0, old_start - 1)
            out.extend(orig[pos:target_idx])
            pos = target_idx
            while i < n and not lines[i].startswith("@@ ") and not lines[i].startswith("diff --git ") and not lines[i].startswith("--- "):
                ln = lines[i]
                i += 1
                if ln.startswith(" "):
                    if pos >= len(orig) or orig[pos] != ln[1:]:
                        raise RuntimeError(f"Patch context mismatch in {target_rel} near line {pos + 1}")
                    out.append(orig[pos])
                    pos += 1
                elif ln.startswith("-"):
                    if pos >= len(orig) or orig[pos] != ln[1:]:
                        raise RuntimeError(f"Patch delete mismatch in {target_rel} near line {pos + 1}")
                    pos += 1
                elif ln.startswith("+"):
                    out.append(ln[1:])
                elif ln.startswith("\\"):
                    pass
        out.extend(orig[pos:])
        file_path.write_text("".join(out), encoding="utf-8")


def detect_env():
    hw_dir, gcc_bin = find_esp8266_arduino_pkg()
    arduino_cli = find_arduino_cli()
    nosdk_gcc = find_nosdk_gcc()
    emu = find_emulator()
    return {
        "os": platform.system(),
        "repo": str(ROOT),
        "targets": {
            "nosdk8266": {
                "available": bool(nosdk_gcc and (ROOT / "platforms" / "nosdk8266").is_dir()),
                "detail": nosdk_gcc or "Install gcc-xtensa-lx106 (Linux) or Arduino ESP8266 package (Windows)",
            },
            "nonos8266": {
                "available": bool(hw_dir and gcc_bin and (ROOT / "platforms" / "nonos8266").is_dir()),
                "detail": str(hw_dir) if hw_dir else "Install esp8266:esp8266@3.1.2 via Arduino IDE or arduino-cli",
            },
            "arduino_esp8266": {
                "available": bool(arduino_cli and hw_dir),
                "detail": arduino_cli or "Install arduino-cli + esp8266:esp8266@3.1.2",
            },
        },
        "auth_required": True,
        "emulator": {
            "available": bool(emu),
            "hspi": emulator_capabilities(emu)[0] if emu else False,
            "ssd1306": emulator_capabilities(emu)[1] if emu else False,
            "path": emu or "",
        },
    }


class BuildManager:
    def __init__(self):
        self.lock = threading.Lock()
        self.running = False
        self.target = ""
        self.exit_code = None
        self.started_at = 0.0
        self.finished_at = 0.0
        self.logs = []
        self.artifact_path = None
        self.artifact_name = ""
        self.progress_pct = 0
        self.progress_stage = "Idle"

    def set_progress(self, pct: int, stage: str):
        with self.lock:
            self.progress_pct = max(0, min(100, int(pct)))
            self.progress_stage = stage

    def _track_line_progress(self, line: str):
        s = line.strip()
        if not s:
            return
        # Toolchain download/install stages
        if s.startswith("[INSTALL] Downloading "):
            label = "arduino-cli" if "arduino-cli" in s else "source archive"
            self.set_progress(10, f"Downloading {label}...")
        elif s.startswith("[INSTALL]   ") and "%" in s:
            try:
                pct_str = s.split("%", 1)[0].split()[-1]
                dl_pct = int(pct_str)
                self.set_progress(5 + int(dl_pct * 0.30), f"Downloading arduino-cli ({dl_pct}%)...")
            except Exception:
                pass
        elif "Installing esp8266:esp8266@3.1.2" in s:
            self.set_progress(40, "Updating board index & downloading ESP8266 core...")
        elif "Downloading packages" in s:
            self.set_progress(50, "Downloading ESP8266 compiler & SDK...")
        elif "Installing esp8266:" in s:
            self.set_progress(75, "Installing ESP8266 core...")
        elif "Installing Arduino libraries:" in s:
            self.set_progress(85, "Installing Arduino libraries...")
        elif "is ready." in s and s.startswith("[INSTALL]"):
            self.set_progress(100, "Toolchain ready")
        # nosdk8266 / nonos8266 stages
        elif "Preprocessing linker scripts" in s:
            self.set_progress(15, "Preprocessing linker scripts...")
        elif "Compiling nosdk_boot.c" in s:
            self.set_progress(15, "Compiling nosdk_boot.c...")
        elif "Compiling nonos_boot.c" in s:
            self.set_progress(30, "Compiling nonos_boot.c...")
        elif "Compiling upstream LittleFS" in s:
            self.set_progress(40, "Compiling LittleFS...")
        elif "Assembling rom_trampolines.S" in s:
            self.set_progress(50, "Assembling ROM trampolines...")
        elif "Compiling main.cpp" in s:
            self.set_progress(62, "Compiling main.cpp...")
        elif "Linking minespclone_nosdk.elf" in s:
            self.set_progress(86, "Linking ELF...")
        elif "Linking minespclone_nonos.elf" in s:
            self.set_progress(80, "Linking ELF...")
        # arduino_esp8266 stages
        elif "Detecting libraries used" in s:
            self.set_progress(15, "Detecting libraries...")
        elif "Compiling sketch" in s:
            self.set_progress(35, "Compiling sketch...")
        elif "Compiling libraries" in s:
            self.set_progress(55, "Compiling libraries...")
        elif "Compiling core" in s:
            self.set_progress(75, "Compiling ESP8266 core...")
        elif "Linking everything together" in s:
            self.set_progress(88, "Linking firmware...")
        elif "Creating bin" in s or "Executable segment sizes" in s:
            self.set_progress(95, "Packing .bin & checking memory...")
        elif s.startswith("[BUILDER] Ready:"):
            self.set_progress(100, "Firmware .bin ready")

    def append(self, line: str):
        with self.lock:
            self.logs.append(line)
        self._track_line_progress(line)

    def start(self, target: str, mhz: int, flash_mode: str, clean: bool, auto_install: bool = True):
        with self.lock:
            if self.running:
                return False, "A build or install is already running."
            self.running = True
            self.target = target
            self.exit_code = None
            self.started_at = time.monotonic()
            self.finished_at = 0.0
            self.logs = [f"[BUILDER] Starting {target} build (MAIN_MHZ={mhz}, mode={flash_mode}, clean={clean})...\n"]
            self.artifact_path = None
            self.artifact_name = ""
            self.progress_pct = 5
            self.progress_stage = f"Starting {target} build..."

        t = threading.Thread(target=self._run, args=(target, mhz, flash_mode, clean, auto_install), daemon=True)
        t.start()
        return True, "started"

    def start_install(self, target: str):
        with self.lock:
            if self.running:
                return False, "A build or install is already running."
            self.running = True
            self.target = f"install:{target}"
            self.exit_code = None
            self.started_at = time.monotonic()
            self.finished_at = 0.0
            self.logs = [f"[INSTALL] Checking/installing toolchain for {target}...\n"]
            self.progress_pct = 5
            self.progress_stage = f"Checking toolchain for {target}..."

        def _worker():
            rc = 1
            try:
                rc = self._ensure_toolchain(target)
                if rc == 0:
                    self.append(f"[INSTALL] Toolchain for {target} is ready.\n")
            except Exception as exc:
                self.append(f"[ERR] {exc}\n")
                rc = 1
            finally:
                with self.lock:
                    self.exit_code = rc
                    self.finished_at = time.monotonic()
                    self.running = False

        threading.Thread(target=_worker, daemon=True).start()
        return True, "started"

    def _ensure_toolchain(self, target: str) -> int:
        if target == "esp8266emu":
            cc_bin = find_host_cc()
            if not cc_bin:
                hint = " Install MinGW/WinLibs via: winget install BrechtSanders.WinLibs.POSIX.UCRT" if IS_WINDOWS else " Install gcc or clang."
                raise RuntimeError("A C compiler (gcc/clang/cc) is required to build esp8266emu." + hint)
            patch_path = ROOT / "tools" / "esp8266emu-hspi-st7735.patch"
            if not patch_path.is_file():
                raise RuntimeError(f"Missing HSPI patch: {patch_path}")
            self.set_progress(10, "Downloading esp8266-emulator source zip...")
            shutil.rmtree(EMU_CACHE_DIR, ignore_errors=True)
            EMU_CACHE_DIR.parent.mkdir(parents=True, exist_ok=True)
            zip_path = BUILD_CACHE_DIR / "esp8266-emulator.zip"
            download_file(EMU_ZIP_URL, zip_path, self.append)
            self.set_progress(35, "Extracting esp8266-emulator...")
            with zipfile.ZipFile(zip_path, "r") as zf:
                top_prefix = zf.namelist()[0].split("/")[0]
                zf.extractall(BUILD_CACHE_DIR)
            zip_path.unlink(missing_ok=True)
            extracted = BUILD_CACHE_DIR / top_prefix
            if extracted != EMU_CACHE_DIR:
                extracted.rename(EMU_CACHE_DIR)
            self.set_progress(50, "Applying HSPI + virtual ST7735 patch (zero-git)...")
            apply_unified_patch(EMU_CACHE_DIR, patch_path)
            self.append("[INSTALL] Applied HSPI + ST7735 patch cleanly.\n")
            self.set_progress(65, "Compiling esp8266emu (HSPI + ST7735)...")
            (EMU_CACHE_DIR / "build").mkdir(parents=True, exist_ok=True)
            exe_out = EMU_CACHE_DIR / "build" / ("esp8266emu.exe" if IS_WINDOWS else "esp8266emu")
            src_files = [
                str(EMU_CACHE_DIR / "src" / name) for name in (
                    "cpu.c", "soc.c", "rom.c", "crypto.c", "main.c",
                    "chip_profile.c", "net.c", "net_profile.c", "host_net.c", "host_dns.c",
                )
            ]
            cmd = [
                cc_bin, "-O3", "-std=gnu11", "-Wall", "-Wextra",
                "-Wno-unused-parameter", "-Wno-sign-compare",
                "-o", str(exe_out), *src_files, "-lm",
            ]
            if IS_WINDOWS:
                cmd.append("-lws2_32")
            rc = self._run_cmd(cmd, cwd=EMU_CACHE_DIR)
            if rc == 0:
                self.set_progress(100, "HSPI esp8266emu ready")
                self.append(f"[INSTALL] Built HSPI esp8266emu at {exe_out}\n")
            return rc

        if target == "nosdk8266" and not IS_WINDOWS:
            if Path("/usr/bin/xtensa-lx106-elf-gcc").is_file():
                return 0
            self.append("[INSTALL] Linux nosdk8266 needs Debian packages: gcc-xtensa-lx106 binutils-xtensa-lx106 picolibc-xtensa-lx106-elf\n")
            if shutil.which("apt-get") and shutil.which("sudo"):
                rc = self._run_cmd([
                    "sudo", "-n", "apt-get", "update"
                ])
                if rc == 0:
                    rc = self._run_cmd([
                        "sudo", "-n", "apt-get", "install", "-y",
                        "gcc-xtensa-lx106", "binutils-xtensa-lx106", "picolibc-xtensa-lx106-elf",
                    ])
                    if rc == 0:
                        return 0
            raise RuntimeError(
                "Please install once in a terminal: sudo apt-get install -y gcc-xtensa-lx106 binutils-xtensa-lx106 picolibc-xtensa-lx106-elf"
            )

        # Windows nosdk8266, nonos8266, and arduino_esp8266 all use esp8266:esp8266@3.1.2 via arduino-cli
        hw_dir, gcc_bin = find_esp8266_arduino_pkg()
        need_core = not (hw_dir and gcc_bin)
        need_libs = (target == "arduino_esp8266")
        cli = find_arduino_cli()
        if not cli and (need_core or need_libs):
            cli = ensure_arduino_cli(self.append)
        if need_core:
            self.append("[INSTALL] Installing esp8266:esp8266@3.1.2 board package (provides SDK + xtensa-lx106-elf-gcc)...\n")
            rc = self._run_cmd([cli, "core", "update-index", "--additional-urls", ESP8266_BOARD_URL])
            if rc != 0:
                return rc
            rc = self._run_cmd([cli, "core", "install", "esp8266:esp8266@3.1.2", "--additional-urls", ESP8266_BOARD_URL])
            if rc != 0:
                return rc
        if need_libs:
            libs_dirs = [
                Path.home() / "Arduino" / "libraries",
                Path.home() / "Documents" / "Arduino" / "libraries",
            ]
            needed = [
                ("LovyanGFX", "LovyanGFX"),
                ("ESPAsyncTCP", "ESPAsyncTCP"),
                ("ESP Async WebServer", "ESP_Async_WebServer"),
            ]
            missing = [
                name for name, folder in needed
                if not any((d / folder).is_dir() for d in libs_dirs)
            ]
            if missing:
                self.append(f"[INSTALL] Installing Arduino libraries: {', '.join(missing)}...\n")
                rc = self._run_cmd([cli, "lib", "install"] + missing)
                if rc != 0:
                    return rc
        return 0

    def _run_cmd(self, cmd, env=None, cwd=None):
        proc = subprocess.Popen(
            cmd,
            cwd=str(cwd or ROOT),
            env=env,
            stdout=subprocess.PIPE,
            stderr=subprocess.STDOUT,
            text=True,
            errors="replace",
            bufsize=1,
        )
        assert proc.stdout is not None
        for line in proc.stdout:
            self.append(line)
        proc.wait()
        return proc.returncode

    def _run(self, target: str, mhz: int, flash_mode: str, clean: bool, auto_install: bool = True):
        rc = 1
        try:
            BUILD_CACHE_DIR.mkdir(parents=True, exist_ok=True)
            if auto_install:
                env_info = detect_env()
                tinfo = env_info["targets"].get(target)
                if tinfo and not tinfo["available"]:
                    self.append(f"[BUILDER] Toolchain for {target} not found — auto-downloading...\n")
                    irc = self._ensure_toolchain(target)
                    if irc != 0:
                        rc = irc
                        return
            env = os.environ.copy()
            env["MAIN_MHZ"] = str(mhz)
            env["FLASH_MODE"] = flash_mode

            if target == "nosdk8266":
                if clean:
                    shutil.rmtree(ROOT / "platforms" / "nosdk8266" / "build", ignore_errors=True)
                if IS_WINDOWS:
                    cmd = ["cmd", "/c", str(ROOT / "platforms" / "nosdk8266" / "build-nosdk.bat")]
                else:
                    # Keep /usr/bin first so Debian gcc-xtensa-lx106 + picolibc is used
                    env["PATH"] = "/usr/bin:/bin:" + env.get("PATH", "")
                    cmd = ["bash", "--norc", str(ROOT / "platforms" / "nosdk8266" / "build-nosdk.sh")]
                rc = self._run_cmd(cmd, env=env)
                if rc == 0:
                    elf = ROOT / "platforms" / "nosdk8266" / "build" / "minespclone_nosdk.elf"
                    out_bin = BUILD_CACHE_DIR / f"minespclone_nosdk_{mhz}mhz.bin"
                    elf_to_nosdk_bin(elf, out_bin, flash_mode)
                    self.append(f"[BUILDER] Ready: {out_bin.name} ({out_bin.stat().st_size} B)\n")
                    with self.lock:
                        self.artifact_path = out_bin
                        self.artifact_name = out_bin.name

            elif target == "nonos8266":
                if clean:
                    shutil.rmtree(ROOT / "platforms" / "nonos8266" / "build", ignore_errors=True)
                hw_dir, gcc_bin = find_esp8266_arduino_pkg()
                if not hw_dir or not gcc_bin:
                    raise RuntimeError("Arduino esp8266:esp8266@3.1.2 SDK not found.")
                if IS_WINDOWS:
                    cmd = ["cmd", "/c", str(ROOT / "platforms" / "nonos8266" / "build-nonos.bat")]
                else:
                    cmd = ["bash", "--norc", str(ROOT / "platforms" / "nonos8266" / "build-nonos.sh")]
                rc = self._run_cmd(cmd, env=env)
                if rc == 0:
                    elf = ROOT / "platforms" / "nonos8266" / "build" / "minespclone_nonos.elf"
                    out_bin = BUILD_CACHE_DIR / f"minespclone_nonos_{mhz}mhz.bin"
                    self.set_progress(90, "Packing eboot + flash .bin...")
                    elf2bin = hw_dir / "tools" / "elf2bin.py"
                    eboot = hw_dir / "bootloaders" / "eboot" / "eboot.elf"
                    rc = self._run_cmd([
                        sys.executable, str(elf2bin),
                        "--eboot", str(eboot),
                        "--app", str(elf),
                        "--flash_mode", flash_mode,
                        "--flash_freq", "80",  # V64ap: matches build-nonos.sh FLASH_MHZ=80 (the SDK re-reads the header clock)
                        "--flash_size", "4M",
                        "--path", str(gcc_bin),
                        "--out", str(out_bin),
                    ], env=env)
                    if rc == 0:
                        self.append(f"[BUILDER] Ready: {out_bin.name} ({out_bin.stat().st_size} B)\n")
                        with self.lock:
                            self.artifact_path = out_bin
                            self.artifact_name = out_bin.name

            elif target == "arduino_esp8266":
                arduino_cli = find_arduino_cli()
                if not arduino_cli:
                    raise RuntimeError("arduino-cli not found.")
                ard_build = BUILD_CACHE_DIR / "arduino"
                if clean:
                    shutil.rmtree(ard_build, ignore_errors=True)
                ard_build.mkdir(parents=True, exist_ok=True)
                xtal = "160" if mhz >= 160 else "80"
                fqbn = f"esp8266:esp8266:d1_mini:xtal={xtal},eesz=4M2M,vt=flash"
                cmd = [
                    arduino_cli, "compile",
                    "--fqbn", fqbn,
                    "--build-path", str(ard_build),
                    str(ROOT / "firmware" / "minespclone"),
                ]
                rc = self._run_cmd(cmd, env=env)
                if rc == 0:
                    out_bin = ard_build / "minespclone.ino.bin"
                    self.append(f"[BUILDER] Ready: {out_bin.name} ({out_bin.stat().st_size} B)\n")
                    with self.lock:
                        self.artifact_path = out_bin
                        self.artifact_name = out_bin.name
            else:
                self.append(f"[ERR] Unknown target: {target}\n")
                rc = 2
        except Exception as exc:
            self.append(f"[ERR] {exc}\n")
            rc = 1
        finally:
            with self.lock:
                self.exit_code = rc
                self.finished_at = time.monotonic()
                self.running = False

    def status(self, since: int = 0):
        with self.lock:
            now = time.monotonic()
            elapsed = (now - self.started_at) if self.running else (
                (self.finished_at - self.started_at) if self.finished_at else 0.0
            )
            chunk = "".join(self.logs[since:])
            art = None
            if self.artifact_path and self.artifact_path.is_file():
                art = {
                    "name": self.artifact_name,
                    "size": self.artifact_path.stat().st_size,
                    "sha256": sha256_file(self.artifact_path),
                }
            return {
                "running": self.running,
                "target": self.target,
                "exit_code": self.exit_code,
                "elapsed_s": round(elapsed, 2),
                "log_next": len(self.logs),
                "log_chunk": chunk,
                "artifact": art,
                "progress_pct": self.progress_pct,
                "progress_stage": self.progress_stage,
            }


BUILDER = BuildManager()


class Handler(http.server.SimpleHTTPRequestHandler):
    def __init__(self, *args, **kwargs):
        super().__init__(*args, directory=str(ROOT), **kwargs)

    def log_message(self, fmt, *args):
        # Keep terminal quiet for polling requests
        if "/api/status" in (args[0] if args else ""):
            return
        super().log_message(fmt, *args)

    def _origin_allowed(self):
        origin = (self.headers.get("Origin") or "").strip()
        if not origin:
            return True, ""
        if origin in ALLOWED_ORIGINS:
            return True, origin
        return False, origin

    def _send_cors_headers(self, allowed_origin: str = ""):
        self.send_header("Vary", "Origin")
        if allowed_origin:
            self.send_header("Access-Control-Allow-Origin", allowed_origin)
            self.send_header("Access-Control-Allow-Methods", "GET, POST, OPTIONS")
            self.send_header("Access-Control-Allow-Headers", "Content-Type, X-Builder-Token")
            self.send_header("Access-Control-Expose-Headers", "X-Filename, X-Firmware-SHA256")
            if self.headers.get("Access-Control-Request-Private-Network") == "true" or allowed_origin.startswith("https://"):
                self.send_header("Access-Control-Allow-Private-Network", "true")

    def _check_origin_or_403(self):
        ok, origin = self._origin_allowed()
        if not ok:
            self._send_json(403, {"ok": False, "error": f"Origin not allowed: {origin}"}, allowed_origin="")
            return None
        return origin

    def _check_token_or_401(self, allowed_origin: str) -> bool:
        tok = (self.headers.get("X-Builder-Token") or "").strip()
        if not tok or not hmac.compare_digest(tok, SESSION_TOKEN):
            self._send_json(
                401,
                {"ok": False, "error": "Invalid or missing X-Builder-Token. Copy the Session token from the builder terminal."},
                allowed_origin=allowed_origin,
            )
            return False
        return True

    def do_OPTIONS(self):
        ok, origin = self._origin_allowed()
        if not ok:
            self.send_response(403)
            self.send_header("Vary", "Origin")
            self.end_headers()
            return
        self.send_response(204)
        self._send_cors_headers(origin)
        self.end_headers()

    def _send_json(self, code: int, obj, allowed_origin: str = None):
        if allowed_origin is None:
            ok, origin = self._origin_allowed()
            allowed_origin = origin if ok else ""
        body = json.dumps(obj).encode("utf-8")
        self.send_response(code)
        self.send_header("Content-Type", "application/json; charset=utf-8")
        self.send_header("Content-Length", str(len(body)))
        self.send_header("Cache-Control", "no-store")
        self._send_cors_headers(allowed_origin)
        self.end_headers()
        self.wfile.write(body)

    @staticmethod
    def _read_ppm_screen(ppm_file: Path):
        if not ppm_file.is_file():
            return None
        raw = ppm_file.read_bytes()
        parts = raw.split(b"\n", 3)
        if len(parts) == 4 and parts[0] == b"P6":
            wh = parts[1].decode().split()
            w, h = int(wh[0]), int(wh[1])
            rgb = parts[3]
            if len(rgb) >= w * h * 3:
                return {
                    "w": w,
                    "h": h,
                    "rgb_b64": base64.b64encode(rgb[: w * h * 3]).decode("ascii"),
                }
        return None

    def do_GET(self):
        parsed = urllib.parse.urlparse(self.path)
        if parsed.path.startswith("/api/"):
            origin = self._check_origin_or_403()
            if origin is None:
                return
            if parsed.path == "/api/env":
                return self._send_json(200, detect_env(), allowed_origin=origin)
            if parsed.path == "/api/status":
                qs = urllib.parse.parse_qs(parsed.query)
                since = int(qs.get("since", ["0"])[0])
                return self._send_json(200, BUILDER.status(since), allowed_origin=origin)
            if parsed.path == "/api/artifact":
                with BUILDER.lock:
                    p, name = BUILDER.artifact_path, BUILDER.artifact_name
                if not p or not p.is_file():
                    return self._send_json(404, {"error": "No built artifact yet."}, allowed_origin=origin)
                data = p.read_bytes()
                digest = hashlib.sha256(data).hexdigest()
                self.send_response(200)
                self.send_header("Content-Type", "application/octet-stream")
                self.send_header("Content-Length", str(len(data)))
                self.send_header("X-Filename", name)
                self.send_header("X-Firmware-SHA256", digest)
                self.send_header("Cache-Control", "no-store")
                self._send_cors_headers(origin)
                self.end_headers()
                self.wfile.write(data)
                return
            return self._send_json(404, {"error": "Not found"}, allowed_origin=origin)
        if parsed.path == "/":
            self.send_response(302)
            self.send_header("Location", "/web/flasher.html")
            self.end_headers()
            return
        return super().do_GET()

    def do_POST(self):
        parsed = urllib.parse.urlparse(self.path)
        origin = self._check_origin_or_403()
        if origin is None:
            return
        if not self._check_token_or_401(origin):
            return
        length = int(self.headers.get("Content-Length", "0"))
        body = self.rfile.read(length) if length > 0 else b"{}"
        try:
            payload = json.loads(body.decode("utf-8")) if body else {}
        except Exception:
            payload = {}

        if parsed.path == "/api/install":
            target = str(payload.get("target", "nonos8266"))
            ok, msg = BUILDER.start_install(target)
            return self._send_json(200 if ok else 409, {"ok": ok, "message": msg}, allowed_origin=origin)

        if parsed.path == "/api/build":
            target = str(payload.get("target", "nosdk8266"))
            mhz = int(payload.get("mhz", 160))
            flash_mode = str(payload.get("flash_mode", "dio"))
            clean = bool(payload.get("clean", False))
            auto_install = bool(payload.get("auto_install", True))
            ok, msg = BUILDER.start(target, mhz, flash_mode, clean, auto_install)
            return self._send_json(200 if ok else 409, {"ok": ok, "message": msg}, allowed_origin=origin)

        if parsed.path == "/api/emu":
            emu = find_emulator()
            with BUILDER.lock:
                art = BUILDER.artifact_path
            if not emu:
                return self._send_json(404, {"ok": False, "error": "esp8266emu not found."}, allowed_origin=origin)
            if not art or not art.is_file():
                return self._send_json(400, {"ok": False, "error": "Build a firmware image first."}, allowed_origin=origin)
            display_mode = str(payload.get("display", "st7735")).lower()
            uart_file = BUILD_CACHE_DIR / "emu_uart.log"
            rep_file = BUILD_CACHE_DIR / "emu_report.json"
            ppm_file = BUILD_CACHE_DIR / "emu_st7735.ppm"
            oled_file = BUILD_CACHE_DIR / "emu_ssd1306.ppm"
            for f in (uart_file, rep_file, ppm_file, oled_file):
                f.unlink(missing_ok=True)
            base_cmd = [
                emu, "--flash", str(art),
                "--chip", "esp12e", "--flash-size", "4194304",
                "--speed", "0", "--max-seconds", "5",
                "--no-stdin", "--quiet",
                "--uart-log", str(uart_file),
                "--report", str(rep_file),
            ]
            has_hspi, has_ssd = emulator_capabilities(emu)
            extra = []
            if has_hspi and display_mode in ("st7735", "dual"):
                extra += ["--st7735-dc", "5", "--st7735-cs", "4", "--st7735-size", "128x128", "--st7735-out", str(ppm_file)]
            if has_ssd and display_mode == "ssd1306":
                extra += ["--ssd1306-sda", "4", "--ssd1306-scl", "5", "--ssd1306-addr", "0x3C", "--ssd1306-out", str(oled_file)]
            elif has_ssd and display_mode == "dual":
                extra += ["--ssd1306-sda", "2", "--ssd1306-scl", "12", "--ssd1306-addr", "0x3C", "--ssd1306-out", str(oled_file)]
            try:
                res = subprocess.run(base_cmd + extra, timeout=30, capture_output=True)
                if res.returncode == 2 and not rep_file.is_file() and extra:
                    subprocess.run(base_cmd, timeout=30, capture_output=True)
                uart = uart_file.read_text(errors="replace") if uart_file.is_file() else ""
                rep = json.loads(rep_file.read_text()) if rep_file.is_file() else {}
                screen = self._read_ppm_screen(ppm_file)
                oled_screen = self._read_ppm_screen(oled_file)
                return self._send_json(
                    200,
                    {"ok": True, "display": display_mode, "uart": uart[:8000], "report": rep, "screen": screen, "oled_screen": oled_screen},
                    allowed_origin=origin,
                )
            except Exception as exc:
                return self._send_json(500, {"ok": False, "error": str(exc)}, allowed_origin=origin)

        return self._send_json(404, {"error": "Not found"}, allowed_origin=origin)


class ReusableTCPServer(socketserver.ThreadingMixIn, socketserver.TCPServer):
    allow_reuse_address = True
    daemon_threads = True


def main():
    ap = argparse.ArgumentParser(description="Minespclone local browser firmware builder & flasher")
    ap.add_argument("--port", type=int, default=8266, help="Localhost port (default: 8266)")
    ap.add_argument("--no-browser", action="store_true", help="Do not auto-open browser")
    ap.add_argument("--allow-origin", action="append", default=[], help="Extra allowed CORS Origin (repeatable)")
    ap.add_argument("--token", default="", help="Override per-session auth token (default: random)")
    args = ap.parse_args()

    global SESSION_TOKEN
    if args.token:
        SESSION_TOKEN = args.token

    port = args.port
    httpd = None
    for p in range(port, port + 10):
        try:
            httpd = ReusableTCPServer(("127.0.0.1", p), Handler)
            port = p
            break
        except OSError:
            continue
    if httpd is None:
        print("Error: could not bind a local port.", file=sys.stderr)
        sys.exit(1)

    ALLOWED_ORIGINS.update({
        f"http://127.0.0.1:{port}",
        f"http://localhost:{port}",
    })
    for extra_o in args.allow_origin:
        for item in extra_o.split(","):
            item = item.strip().rstrip("/")
            if item:
                ALLOWED_ORIGINS.add(item)

    url = f"http://127.0.0.1:{port}/web/flasher.html#token={SESSION_TOKEN}"
    print(f"Minespclone Web Builder & Flasher running at http://127.0.0.1:{port}/web/flasher.html")
    print(f"Session token: {SESSION_TOKEN}")
    print(f"Allowed origins: {', '.join(sorted(ALLOWED_ORIGINS))}")
    print("Press Ctrl+C to stop.")
    if not args.no_browser:
        threading.Timer(0.5, lambda: webbrowser.open(url)).start()
    try:
        httpd.serve_forever()
    except KeyboardInterrupt:
        print("\nStopped.")
    finally:
        httpd.server_close()


if __name__ == "__main__":
    main()
