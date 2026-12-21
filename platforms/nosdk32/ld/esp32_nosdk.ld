/* Bare-metal classic ESP32 linker script for Minespclone nosdk32 (offline rendering) */
ENTRY(call_start_cpu0)

MEMORY
{
  iram0_0_seg (RX) : org = 0x40080000, len = 0x20000   /* 128 KiB IRAM */
  dram0_0_seg (RW) : org = 0x3FFB0000, len = 0x2C200   /* 176.5 KiB static + heap DRAM */
  drom0_0_seg (R)  : org = 0x3F400020, len = 0x3FFFE0  /* 4 MiB flash DROM cache */
  irom0_0_seg (RX) : org = 0x400D0020, len = 0x3FFFE0  /* 4 MiB flash IROM cache */
}

SECTIONS
{
  .iram0.text : ALIGN(4)
  {
    _iram_start = ABSOLUTE(.);
    KEEP(*(.entry.text))
    *(.iram0.text .iram0.text.* .iram1 .iram1.*)
    . = ALIGN(4);
    _iram_end = ABSOLUTE(.);
  } > iram0_0_seg

  .dram0.data : ALIGN(4)
  {
    _data_start = ABSOLUTE(.);
    *(.data .data.*)
    . = ALIGN(4);
    _data_end = ABSOLUTE(.);
  } > dram0_0_seg

  .dram0.bss (NOLOAD) : ALIGN(8)
  {
    _bss_start = ABSOLUTE(.);
    *(.bss .bss.* COMMON)
    . = ALIGN(8);
    _bss_end = ABSOLUTE(.);
    _heap_start = ABSOLUTE(.);
  } > dram0_0_seg

  _heap_end = ORIGIN(dram0_0_seg) + LENGTH(dram0_0_seg) - 0x2000; /* 8 KiB stack top */
  _stack_top = ORIGIN(dram0_0_seg) + LENGTH(dram0_0_seg);

  .flash.rodata : ALIGN(4)
  {
    _rodata_start = ABSOLUTE(.);
    *(.rodata .rodata.* .rodata1)
    . = ALIGN(4);
    __init_array_start = ABSOLUTE(.);
    KEEP(*(SORT(.init_array.*)))
    KEEP(*(.init_array))
    KEEP(*(SORT(.ctors.*)))
    KEEP(*(.ctors))
    __init_array_end = ABSOLUTE(.);
    . = ALIGN(4);
    _rodata_end = ABSOLUTE(.);
  } > drom0_0_seg

  .flash.text : ALIGN(4)
  {
    _text_start = ABSOLUTE(.);
    *(.literal .text .literal.* .text.*)
    . = ALIGN(4);
    _text_end = ABSOLUTE(.);
  } > irom0_0_seg
}
