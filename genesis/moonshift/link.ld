OUTPUT_ARCH(m68k)
ENTRY(reset)
MEMORY {
  rom (rx) : ORIGIN = 0, LENGTH = 4M
  ram (rw) : ORIGIN = 0xff0000, LENGTH = 56K
}
SECTIONS {
 .text : {
   KEEP(*(.vectors))
   *(.text*)
   __code_end = .;
   *(.rodata*)
   . = ALIGN(4);
   *(.pictures)
 } >rom
 .bss (NOLOAD) : {
   __bss_start = .;
   *(.bss* COMMON)
   . = ALIGN(4);
   __bss_end = .;
 } >ram
 .data : { *(.data*) } >ram
 ASSERT(SIZEOF(.data) == 0, "Put constants in ROM or initialize in main")
 /DISCARD/ : { *(.comment) *(.note*) *(.eh_frame*) }
}
