/* 固定地址的用户镜像，入口放在第一字节。 */
OUTPUT_ARCH(riscv)
ENTRY(user_start)
PHDRS {
    code PT_LOAD FLAGS(5);
    data PT_LOAD FLAGS(6);
}
SECTIONS {
    . = 0x80400000;
    .text : { KEEP(*(.text.entry)) *(.text .text.*) } :code
    .rodata : { *(.rodata .rodata.* .srodata .srodata.*) } :code
    . = ALIGN(4096);
    .data : { *(.data .data.* .sdata .sdata.*) } :data
    .bss (NOLOAD) : { *(.bss .bss.* .sbss .sbss.* COMMON) } :data
    ASSERT(. <= 0x80410000, "user image exceeds reserved area")
    /DISCARD/ : { *(.eh_frame*) *(.note*) }
}
