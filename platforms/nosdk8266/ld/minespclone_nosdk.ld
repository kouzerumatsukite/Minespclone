/* Bare-metal ESP8266 linker script for Minespclone (cnlohr/nosdk8266-style).
 * - iram1_0_seg (32 KiB): boot entry, Timer0 USB ISR, flash ops, hot .iram.text
 * - dram0_0_seg (80 KiB): .data, .bss, and ALL remaining DRAM as heap + stack
 * - irom0_0_seg (960 KiB): cold .text and .irom.text (PROGMEM) via 32 KiB flash cache
 */
MEMORY
{
  dport0_0_seg : org = 0x3FF00000, len = 0x10
  dram0_0_seg  : org = 0x3FFE8000, len = 0x14000   /* 80 KiB DRAM */
  iram1_0_seg  : org = 0x40100000, len = 0x8000    /* 32 KiB IRAM (other 32 KiB = flash cache) */
  irom0_0_seg  : org = 0x40210000, len = 0xF0000   /* 960 KiB flash-mapped code + PROGMEM */
}

PHDRS
{
  iram1_0_phdr PT_LOAD;
  dram0_0_phdr PT_LOAD;
  dram0_0_bss_phdr PT_LOAD;
  irom0_0_phdr PT_LOAD;
}

ENTRY(nosdk_entry)

SECTIONS
{
  .text : ALIGN(4) {
    _stext = .;
    _text_start = ABSOLUTE(.);
    KEEP(*(.nosdk.entry))
    *(.iram.literal .iram.text .iram.text.* .iram1 .iram1.* .iram0.*)
    /* V64ap: IRAM tiers (firmware/minespclone/src/core/iram_tiers.h): template instances by section name, written by
     * build-nosdk.sh as $OUT_DIR/iram_tiers_local.ld (INCLUDEs iram_tier2.ld / iram_tier3.ld up to IRAM_TIER). */
    INCLUDE iram_tiers_local.ld
    . = ALIGN(4);
    _etext = .;
    _text_end = ABSOLUTE(.);
  } >iram1_0_seg : iram1_0_phdr

  .irom0.text : ALIGN(4) {
    _irom0_text_start = ABSOLUTE(.);
    /* Keep ROM trampolines and precompiled libraries together at the start of irom0
     * so non--mtext-section-literals l32r (<256 KiB) and call0 (<512 KiB) always reach. */
    *(.irom0.text.rom_trampolines.literal)
    *(.irom0.text.rom_trampolines)
    *libc.a:(.literal .literal.*)
    *libm.a:(.literal .literal.*)
    *libgcc.a:(.literal .literal.*)
    *libc.a:(.text .text.*)
    *libm.a:(.text .text.*)
    *libgcc.a:(.text .text.*)
    *(.irom0.literal .irom.literal .irom.text.literal .literal .literal.*)
    *(.irom0.text .irom0.text.* .irom.text .irom.text.* .text .text.* .stub .gnu.warning .gnu.linkonce.literal.* .gnu.linkonce.t.*)
    *(.rodata .rodata.* .gnu.linkonce.r.* .rodata1)
    . = ALIGN(4);
    __init_array_start = ABSOLUTE(.);
    KEEP(*(SORT(.init_array.*)))
    KEEP(*(.init_array))
    KEEP(*(SORT(.ctors.*)))
    KEEP(*(.ctors))
    __init_array_end = ABSOLUTE(.);
    . = ALIGN(4);
    _irom0_text_end = ABSOLUTE(.);
  } >irom0_0_seg : irom0_0_phdr

  .data : ALIGN(4) {
    _data_start = ABSOLUTE(.);
    *(.data .data.* .gnu.linkonce.d.*)
    *(.scommon)
    . = ALIGN(4);
    _data_end = ABSOLUTE(.);
  } >dram0_0_seg : dram0_0_phdr

  .bss (NOLOAD) : ALIGN(4) {
    _bss_start = ABSOLUTE(.);
    *(.bss .bss.* .gnu.linkonce.b.* COMMON)
    . = ALIGN(8);
    _bss_end = ABSOLUTE(.);
    _heap_start = ABSOLUTE(.);
  } >dram0_0_seg : dram0_0_bss_phdr

  /* Reserve 6 KiB at top of 80 KiB DRAM for the main stack (0x3FFFC000 is ROM stack top;
   * 0x3FFFC000 - 0x3FFE8000 = 80 KiB exact). */
  _stack_top = ORIGIN(dram0_0_seg) + LENGTH(dram0_0_seg);
  _heap_end  = _stack_top - 6144;
  PROVIDE(end = _heap_start);
  PROVIDE(_end = _heap_start);
  PROVIDE(__heap_start = _heap_start);
  PROVIDE(__heap_end = _heap_end);
}
