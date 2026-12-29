ENTRY(_start)
SECTIONS{
 . = 0x08000000;
 .text : { *(.crt0) *(.text*) *(.rodata*) }
 __data_lma = .;
 .data 0x03000000 : AT(__data_lma) { *(.data*) }
 .bss : { *(.bss*) *(COMMON) }
 __data_start = ADDR(.data);
 __data_end = ADDR(.data) + SIZEOF(.data);
 __bss_start = ADDR(.bss);
 __bss_end = ADDR(.bss) + SIZEOF(.bss);
 /DISCARD/ : { *(.ARM.exidx*) *(.ARM.attributes) *(.comment) *(.note*) }
}
