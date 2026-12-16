/* ESP8266 Mask ROM libgcc math trampolines placed in irom0_0_seg.
 *
 * Debian's picolibc-xtensa-lx106-elf (libc.a/libm.a) is compiled without
 * -mlongcalls, so direct `call0` instructions from irom0_0_seg (0x4021xxxx)
 * cannot reach ESP8266 mask ROM (0x4000xxxx, >2 MiB away, exceeding call0's
 * +-512 KiB range).
 *
 * Each trampoline is a 2-instruction tail call in irom0_0_seg using caller-saved
 * scratch register a8 (preserving return address a0 and argument registers a2..a7),
 * keeping ROM math zero-bloat while staying within call0 range of picolibc.
 */

.section .irom0.text.rom_trampolines,"ax",@progbits
.literal_position

.macro ROM_TRAMP name, addr
  .align 4
  .global \name
  .type \name, @function
\name:
  movi a8, \addr
  jx a8
  .size \name, . - \name
.endm

ROM_TRAMP __adddf3,      0x4000c538
ROM_TRAMP __addsf3,      0x4000c180
ROM_TRAMP __divdf3,      0x4000cb94
ROM_TRAMP __divdi3,      0x4000ce60
ROM_TRAMP __divsi3,      0x4000dc88
ROM_TRAMP __extendsfdf2, 0x4000cdfc
ROM_TRAMP __fixdfsi,     0x4000ccb8
ROM_TRAMP __fixunsdfsi,  0x4000cd00
ROM_TRAMP __fixunssfsi,  0x4000c4c4
ROM_TRAMP __floatsidf,   0x4000e2f0
ROM_TRAMP __floatsisf,   0x4000e2ac
ROM_TRAMP __floatunsidf, 0x4000e2e8
ROM_TRAMP __floatunsisf, 0x4000e2a4
ROM_TRAMP __muldf3,      0x4000c8f0
ROM_TRAMP __muldi3,      0x40000650
ROM_TRAMP __mulsf3,      0x4000c3dc
ROM_TRAMP __subdf3,      0x4000c688
ROM_TRAMP __subsf3,      0x4000c268
ROM_TRAMP __truncdfsf2,  0x4000cd5c
ROM_TRAMP __udivdi3,     0x4000d310
ROM_TRAMP __udivsi3,     0x4000e21c
ROM_TRAMP __umoddi3,     0x4000d770
ROM_TRAMP __umodsi3,     0x4000e268
ROM_TRAMP __umulsidi3,   0x4000dcf0
