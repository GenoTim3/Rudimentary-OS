/* flat, position independent user program image, starts at offset 0 */
ENTRY(prog_main)

SECTIONS
{
  . = 0;
  .text   : { *(.text.entry) *(.text .text.*) }
  .rodata : { *(.rodata .rodata.* .srodata .srodata.*) }
  .data   : { *(.data .data.* .sdata .sdata.*) }
  .bss    : { *(.bss .bss.* .sbss .sbss.* COMMON) }

  /DISCARD/ : { *(.comment) *(.note*) *(.eh_frame*) *(.riscv.attributes) }

  ASSERT(SIZEOF(.data) == 0, "user programs must not use globals")
  ASSERT(SIZEOF(.bss)  == 0, "user programs must not use globals")
}