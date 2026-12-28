ENTRY(_start)
SECTIONS {
    . = 16M;
    .text : { KEEP(*(.multiboot)) *(.text*) }
    .rodata : { *(.rodata*) }
    .data : { *(.data*) }
    .bss : { *(COMMON) *(.bss*) }
    fin_noyau = .;
}
