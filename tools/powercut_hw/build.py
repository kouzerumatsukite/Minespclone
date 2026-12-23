#!/usr/bin/env python3
"""Build the power-cut test image.  Usage: build.py OUT_DIR [-DPC_PLANT=1 ...]
Needs gcc-xtensa-lx106 + picolibc-xtensa-lx106-elf (apt).  Writes OUT_DIR/pc.elf and OUT_DIR/pc.bin
(single merged image, flash at 0x0).  Test image: erases the board's stored world, never flash on a board you care about."""
import pathlib, struct, subprocess, sys, os
root = pathlib.Path(__file__).resolve().parents[2]
sys.path.insert(0, str(root))
from tools.builder_server import elf_to_nosdk_bin
out = pathlib.Path(sys.argv[1]).resolve(); extra = sys.argv[2:]
out.mkdir(parents=True, exist_ok=True)
sdk = root / "platforms/nosdk8266"
pico = pathlib.Path(os.environ.get("PICOLIBC", "/usr/lib/xtensa-lx106-elf"))
# 20 = leave the ROM's clock (APB/4), the only setting nosdk8266 has booted with on a real board. 40 and 80 are untested there.
flash_mhz = int(os.environ.get("FLASH_MHZ", "20"))
def run(a): subprocess.run([str(x) for x in a], cwd=root, check=True)
overlay = out / "shim"; overlay.mkdir(exist_ok=True)
fs = (sdk / "shim/FS.h").read_text().replace('"../littlefs/lfs.h"', '"platforms/nosdk8266/littlefs/lfs.h"')
fin = """  bool finishChecked() {
    if(!impl_ || !impl_->open || impl_->is_dir) return false;
    const int synced=lfs_file_sync(impl_->lfs,&impl_->file);
    const int closed=lfs_file_close(impl_->lfs,&impl_->file);
    impl_->open=false;impl_->lfs=nullptr;
    return synced==LFS_ERR_OK && closed==LFS_ERR_OK;
  }
  void flush() {"""
assert "  void flush() {" in fs
fs = fs.replace("  void flush() {", fin, 1)
mo = """  bool mountOnly() {  // test: mount without the format-on-failure fallback of begin()
    if (mounted_) return true;
    initConfig();
    if (lfs_mount(&lfs_, &cfg_) != LFS_ERR_OK) return false;
    mounted_ = true; return true;
  }
  void end() {"""
assert "  void end() {" in fs
fs = fs.replace("  void end() {", mo, 1)
(overlay / "FS.h").write_text(fs)
boot = (sdk / "nosdk_boot.c").read_text()
hook = "  // Run C++ global constructors\n"
assert boot.count(hook) == 1
(overlay / "nosdk_boot.c").write_text(boot.replace(hook, "  extern void pc_boot_check(void);\n  pc_boot_check();\n\n" + hook))
flags = ["-I", overlay, "-I", root, "-Os", "-mlongcalls", "-mtext-section-literals", "-ffunction-sections",
  "-fdata-sections", "-fno-builtin", "-DMAIN_MHZ=160", f"-DFLASH_MHZ={flash_mhz}", "-DMINESPCLONE_NOSDK=1",
  "-DMINESPCLONE_IRAM_TIER=1", "-isystem", pico / "include", "-I", sdk / "shim",
  "-I", root / "firmware/minespclone", "-I", root / "tools/powercut_hw", *extra,
  "-DLFS_NO_DEBUG", "-DLFS_NO_WARN", "-DLFS_NO_ERROR", "-DLFS_NO_ASSERT"]
objs = []
for src in [overlay/"nosdk_boot.c", sdk/"littlefs/lfs.c", sdk/"littlefs/lfs_util.c", sdk/"rom_trampolines.S", root/"tools/powercut_hw/powercut_hw.cpp"]:
    o = out / (src.stem + ".o")
    cc = "xtensa-lx106-elf-g++" if src.suffix == ".cpp" else "xtensa-lx106-elf-gcc"
    ex = ["-std=gnu++17","-fno-exceptions","-fno-rtti","-fno-threadsafe-statics"] if src.suffix==".cpp" else ["-std=gnu11"] if src.suffix==".c" else []
    run([cc, *flags, *ex, "-c", src, "-o", o]); objs.append(o)
(out / "iram_tiers_local.ld").write_text("")
libgcc = subprocess.check_output(["xtensa-lx106-elf-gcc", "-print-libgcc-file-name"], text=True).strip()
run(["xtensa-lx106-elf-gcc", "-nostdlib", "-mlongcalls", "-Wl,--gc-sections", "-L", out,
     "-T", sdk/"ld/rom_addresses.ld", "-T", sdk/"ld/minespclone_nosdk.ld", *objs,
     "-L", pico/"lib", "-Wl,--start-group", "-lc", "-lm", libgcc, "-Wl,--end-group", "-o", out/"pc.elf"])
def patch_boot_sums(elf):
    """Store the length and per-sector sums of .irom0.text in .data, for pc_boot_check()."""
    raw = bytearray(elf.read_bytes())
    shoff, = struct.unpack_from("<I", raw, 32); size, num, stridx = struct.unpack_from("<HHH", raw, 46)
    secs = [struct.unpack_from("<10I", raw, shoff + i*size) for i in range(num)]
    name = lambda s: raw[secs[stridx][4]+s[0]:].split(b"\0", 1)[0].decode()
    irom = next(s for s in secs if name(s) == ".irom0.text"); data = next(s for s in secs if name(s) == ".data")
    assert irom[3] == 0x40210000 and irom[5] % 4 == 0
    body = raw[irom[4]:irom[4]+irom[5]]
    syms = {l.split()[2]: int(l.split()[0], 16) for l in subprocess.check_output(["xtensa-lx106-elf-nm", elf], text=True).splitlines() if len(l.split()) == 3}
    sums = []
    for o in range(0, len(body), 4096):
        h = 2166136261
        for (w,) in struct.iter_unpack("<I", body[o:o+4096]): h = ((h ^ w) * 16777619) & 0xFFFFFFFF
        sums.append(h)
    assert len(sums) <= 64
    put = lambda sym, *v: struct.pack_into(f"<{len(v)}I", raw, data[4] + syms[sym] - data[3], *v)
    put("pc_irom_bytes", len(body)); put("pc_irom_sum", *sums)
    elf.write_bytes(raw)
patch_boot_sums(out/"pc.elf")
elf_to_nosdk_bin(out/"pc.elf", out/"pc.bin")
print("built", out/"pc.bin", (out/"pc.bin").stat().st_size, "bytes")
