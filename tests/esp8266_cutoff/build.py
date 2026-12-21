"""Build standalone ESP8266 cutoff benchmarks with the Arduino Xtensa toolchain."""
import argparse
import os
from pathlib import Path
import struct
import subprocess

HERE = Path(__file__).resolve().parent
parser = argparse.ArgumentParser()
parser.add_argument("--prefix", default=os.environ.get("XTENSA_PREFIX", "xtensa-lx106-elf-"))
parser.add_argument("--out", type=Path, required=True)
parser.add_argument("--surface", action="store_true", help="build the surface binary benchmark")
args = parser.parse_args()
args.out.mkdir(parents=True, exist_ok=True)
out = args.out.resolve()


def run(*cmd, **kwargs):
    return subprocess.run([str(c) for c in cmd], check=True, **kwargs)


cc, objcopy, size = (args.prefix + x for x in ("gcc", "objcopy", "size"))
flags = ["-Os", "-mlongcalls", "-mtext-section-literals", "-ffunction-sections",
         "-fdata-sections", "-fno-builtin", "-fstack-usage"]
for name in ("start.S", "boot.c", "handler.c", "surface.c" if args.surface else "bench.c"):
    run(cc, *(flags if name.endswith(".c") else []), "-c", HERE / name,
        "-o", out / ("bench.o" if name == "surface.c" else Path(name).stem + ".o"))

for placement in ("iram", "flash"):
    bench = "*bench.o(.literal* .text* .iram*) *libgcc.a:(.literal* .text*)"
    script = """
ENTRY(_start)
_xtos_set_exception_handler = 0x40000454;
_xtos_unhandled_exception = 0x4000dc44;
__udivsi3 = 0x4000e21c;
__umodsi3 = 0x4000e268;
MEMORY {
  iram (rx) : ORIGIN = 0x40100000, LENGTH = 32K
  dram (rw) : ORIGIN = 0x3ffe8000, LENGTH = 80K
  irom (rx) : ORIGIN = 0x40210000, LENGTH = 64K
}
_stack_top = 0x3fffc000;
SECTIONS {
  .text : ALIGN(4) {
    *(.iram.boot.literal) *(.iram.boot.text)
    *boot.o(.literal* .text* .iram*)
    *handler.o(.literal* .text* .iram*)
    IRAM_BENCH
    . = ALIGN(4);
  } > iram
  .irom : ALIGN(4) {
    FLASH_BENCH
    *(.flashdata)
    . = ALIGN(4);
  } > irom
  .data : ALIGN(4) {
    *(.data* .sdata* .rodata* .srodata*)
    . = ALIGN(4);
  } > dram
  .bss (NOLOAD) : ALIGN(4) {
    _bss_start = .;
    *(.bss* .sbss* COMMON)
    . = ALIGN(4);
    _bss_end = .;
  } > dram
}
""".replace("IRAM_BENCH", bench if placement == "iram" else "").replace(
        "FLASH_BENCH", bench if placement == "flash" else "")
    ld = out / (placement + ".ld")
    ld.write_text(script)
    elf = out / (placement + ".elf")
    run(cc, "-nostdlib", "-mlongcalls", "-Wl,--gc-sections", "-T", ld,
        out / "start.o", out / "boot.o", out / "handler.o", out / "bench.o",
        "-lgcc", "-o", elf)
    run(size, "-A", elf)
    segments = []
    for section, address in ((".text", 0x40100000), (".data", 0x3FFE8000),
                             (".irom", 0x40210000)):
        dest = out / (placement + section + ".bin")
        run(objcopy, "-O", "binary", "-j", section, elf, dest)
        segments.append((address, dest.read_bytes()))
    # ROM loads IRAM and DRAM segments. IROM is mapped from flash offset 0x10000.
    entry = struct.unpack_from("<I", elf.read_bytes(), 24)[0]
    image = bytearray(struct.pack("<BBBBI", 0xE9, 2, 2, 0x40, entry))
    checksum = 0xEF
    for address, data in segments[:2]:
        image += struct.pack("<II", address, len(data)) + data
        for byte in data:
            checksum ^= byte
    while len(image) % 16 != 15:
        image.append(0)
    image.append(checksum)
    assert len(image) <= 0x10000
    image.extend(b"\xff" * (0x10000 - len(image)))
    image.extend(segments[2][1])
    (out / (placement + ".bin")).write_bytes(image)
