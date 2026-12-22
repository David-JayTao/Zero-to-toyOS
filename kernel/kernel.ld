/* QEMU virt 的 OpenSBI 将下一阶段交给 0x80200000。 */
OUTPUT_ARCH(riscv)
ENTRY(_start)
PHDRS {
    code PT_LOAD FLAGS(5);
    data PT_LOAD FLAGS(6);
}
SECTIONS {
    . = 0x80200000;
    .text : { KEEP(*(.text.entry)) *(.text .text.*) } :code
    .rodata : { *(.rodata .rodata.* .srodata .srodata.*) } :code

    . = ALIGN(4096);
    .data : { *(.data .data.* .sdata .sdata.*) } :data
    .bss (NOLOAD) : {
        . = ALIGN(8);
        __bss_start = .;
        *(.bss .bss.* .sbss .sbss.* COMMON)
        . = ALIGN(8);
        __bss_end = .;
        . = ALIGN(16);
        . += 8192;
        __kernel_stack_top = .;
    } :data
    __kernel_end = .;
    ASSERT(__kernel_end <= 0x80400000, "kernel overlaps reserved user region")
    /DISCARD/ : { *(.eh_frame*) *(.note*) }
}
