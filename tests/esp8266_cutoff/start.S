  .section .iram.boot.literal,"a"
  .align 4
.Lstack:
  .word _stack_top
  .section .iram.boot.text,"ax"
  .align 4
  .global _start
  .type _start,@function
_start:
  l32r a1, .Lstack
  call0 boot_main
1:
  j 1b
