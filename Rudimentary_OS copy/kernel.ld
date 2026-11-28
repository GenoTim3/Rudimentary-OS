MEMORY {
  dram_space (rwx) : ORIGIN = 0x80000000, LENGTH = 128M
}

SECTIONS
{
  .text 0x80100000: { 
    boot.o(.text)
    *(.text)
  } > dram_space

  .data : {
    *(.data)
  } > dram_space

  .bss : {
    *(.bss)
  } > dram_space

  .rodata : {
    *(.rodata)
  } > dram_space

  /* "hard drive": upper 64MiB (0x84000000 - 0x88000000), fixed 4KiB aligned slots */
  .prog_a 0x84000000 : { KEEP(*(.prog_a)) } > dram_space
  .prog_b 0x84010000 : { KEEP(*(.prog_b)) } > dram_space

  ASSERT(SIZEOF(.prog_a) <= 0x10000, "prog A larger than its 64KiB slot")
  ASSERT(SIZEOF(.prog_b) <= 0x10000, "prog B larger than its 64KiB slot")
}