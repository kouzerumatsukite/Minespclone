"""Build the isolated #152 NoSDK harness with a Windows Xtensa toolchain.

Usage: python tools/luna_build_lfs.py TOOLCHAIN_BIN PICOLIBC_ROOT OUTPUT [SOURCE]
PICOLIBC_ROOT contains include/ and lib/. No installed game or flash is modified.
"""
import pathlib
import os
import struct
import subprocess
import sys

root = pathlib.Path(__file__).resolve().parents[1]
tools, pico, out = map(lambda x: pathlib.Path(x).resolve(), sys.argv[1:4])
source = pathlib.Path(sys.argv[4]).resolve() if len(sys.argv) > 4 else root / "tools/luna_lfs_probe.cpp"
out.mkdir(parents=True, exist_ok=True)
sdk = root / "platforms/nosdk8266"
suffix = ".exe" if sys.platform == "win32" else ""
def tool(name):
    return str(tools / ("xtensa-lx106-elf-" + name + suffix))
def run(args):
    # GNU ld for Windows can mishandle paths containing spaces in linker scripts.
    def arg(x):
        if isinstance(x, pathlib.Path):
            try:
                return x.relative_to(root).as_posix()
            except ValueError:
                pass
        return str(x)
    subprocess.run(list(map(arg, args)), cwd=root, check=True)

flags = ["-Os", "-mlongcalls", "-mtext-section-literals", "-ffunction-sections",
         "-fdata-sections", "-fno-builtin", "-DMAIN_MHZ=160", "-DFLASH_MHZ=80",
         "-DMINESPCLONE_NOSDK=1", "-DMINESPCLONE_IRAM_TIER=1",
         "-isystem", pico / "include", "-I", sdk / "shim", "-I", root / "firmware/minespclone"]
if os.environ.get("LUNA_BANK_V1") == "1":
    flags.append("-DLUNA_BANK_V1=1")
if source.name == "luna_lfs_banked.cpp" and os.environ.get("LUNA_LONG_EDITS"):
    length = os.environ["LUNA_LONG_EDITS"]
    if length not in ("512", "4096"):
        raise ValueError("LUNA_LONG_EDITS must be 512 or 4096")
    flags.append("-DLUNA_LONG_EDITS=" + length)
if source.name in ("luna_lfs_bench.cpp", "luna_lfs_banked.cpp", "luna_lfs_recovery.cpp", "luna_lfs_sparse.cpp"):
    cxx_target = tools.parent / "xtensa-lx106-elf/include/c++/10.3.0/xtensa-lx106-elf"
    if cxx_target.exists():
        flags = ["-isystem", cxx_target, *flags]
    overlay = out / "shim"
    overlay.mkdir(exist_ok=True)
    fs = (sdk / "shim/FS.h").read_text()
    fs = fs.replace('"../littlefs/lfs.h"', '"platforms/nosdk8266/littlefs/lfs.h"')
    fs = fs.replace("namespace nosdk_lfs_detail {",
        "extern uint32_t luna_bd_reads, luna_bd_progs, luna_bd_erases, luna_bd_syncs, "
        'luna_bd_read_bytes, luna_bd_prog_bytes;\nextern "C" void luna_stack_sample();\nnamespace nosdk_lfs_detail {', 1)
    for name, counter, extra in [
        ("bdRead", "luna_bd_reads", "luna_bd_read_bytes += size;"),
        ("bdProg", "luna_bd_progs", "luna_bd_prog_bytes += size;"),
        ("bdErase", "luna_bd_erases", ""), ("bdSync", "luna_bd_syncs", "")]:
        import re
        pattern = r"(static inline int " + name + r"\([^)]*\) \{)"
        fs, n = re.subn(pattern, r"\1 luna_stack_sample(); ++" + counter + "; " + extra, fs, count=1)
        assert n == 1, name
    if source.name in ("luna_lfs_recovery.cpp", "luna_lfs_sparse.cpp"):
        fs = fs.replace("namespace nosdk_lfs_detail {", 'extern "C" void luna_fault_event(int, int);\nnamespace nosdk_lfs_detail {', 1)
        for kind, call in [(1, "nosdk_flash_write(addr, buffer, (uint32_t)size)"), (2, "nosdk_flash_erase_sector((uint32_t)(NOSDK_FS_BASE_SECTOR + block))")]:
            old = "return " + call + " == 0 ? LFS_ERR_OK : LFS_ERR_IO;"
            new = f"luna_fault_event({kind}, 0); int result = {call}; luna_fault_event({kind}, 1); return result == 0 ? LFS_ERR_OK : LFS_ERR_IO;"
            assert old in fs
            fs = fs.replace(old, new, 1)
    (overlay / "FS.h").write_text(fs)
    flags = ["-I", overlay, "-I", root, *flags]
objects = []
sources = [sdk / "nosdk_boot.c", sdk / "littlefs/lfs.c", sdk / "littlefs/lfs_util.c",
           sdk / "rom_trampolines.S", source]
if os.environ.get("LUNA_C_LIB"):
    sources.append(root / "tools/luna_newlib_bridge.cpp")
for src in sources:
    obj = out / (src.stem + ".o")
    compiler = tool("g++" if src.suffix == ".cpp" else "gcc")
    extra = (["-std=gnu++17", "-fno-exceptions", "-fno-rtti", "-fno-threadsafe-statics"]
             if src.suffix == ".cpp" else ["-std=gnu11"] if src.suffix == ".c" else [])
    run([compiler, *flags, "-DLFS_NO_DEBUG", "-DLFS_NO_WARN", "-DLFS_NO_ERROR",
         "-DLFS_NO_ASSERT", *extra, "-c", src, "-o", obj])
    objects.append(obj)
(out / "iram_tiers_local.ld").write_text("")
libgcc = subprocess.check_output([tool("gcc"), "-print-libgcc-file-name"], text=True).strip()
elf = out / "bench.elf"
libdir = pathlib.Path(os.environ.get("LUNA_C_LIB", str(pico / "lib"))).resolve()
run([tool("gcc"), "-nostdlib", "-mlongcalls", "-Wl,--gc-sections", "-L", out,
     "-T", sdk / "ld/rom_addresses.ld", "-T", sdk / "ld/minespclone_nosdk.ld",
     *objects, "-L", libdir, "-Wl,--start-group", "-lc", "-lm", libgcc,
     "-Wl,--end-group", "-o", elf])

# ELF32 section table to the ESP8266 ROM image plus memory-mapped IROM.
blob = elf.read_bytes()
assert blob[:5] == b"\x7fELF\x01" and blob[5] == 1
entry = struct.unpack_from("<I", blob, 24)[0]
shoff = struct.unpack_from("<I", blob, 32)[0]
entsize, count, strings = struct.unpack_from("<HHH", blob, 46)
sections = [struct.unpack_from("<10I", blob, shoff + i * entsize) for i in range(count)]
ss = sections[strings]
names = blob[ss[4]:ss[4]+ss[5]]
parts = {}
for h in sections:
    name = names[h[0]:].split(b"\0", 1)[0].decode()
    parts[name] = (h[3], blob[h[4]:h[4]+h[5]])
image = bytearray(struct.pack("<BBBBI", 0xe9, 2, 2, 0x40, entry))
checksum = 0xef
for name in [".text", ".data"]:
    addr, data = parts[name]
    data += b"\0" * (-len(data) % 4)
    image += struct.pack("<II", addr, len(data)) + data
    for b in data:
        checksum ^= b
image += b"\0" * ((15 - len(image)) % 16) + bytes([checksum])
assert len(image) <= 0x10000
image += b"\xff" * (0x10000 - len(image))
image += parts[".irom0.text"][1]
(out / "flash.bin").write_bytes(image)
print("Built", elf, "flash bytes", len(image))
