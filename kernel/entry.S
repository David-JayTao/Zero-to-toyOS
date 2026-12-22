/* OpenSBI 已切到 S-mode，a0 为 hart 编号，a1 为设备树地址。 */
.section .text.entry, "ax"
.globl _start
_start:
    /* 在设置陷阱入口前关闭中断，以物理地址执行。 */
    csrci sstatus, 2
    csrw sie, zero
    csrw satp, zero

    la t0, __bss_start
    la t1, __bss_end
1:
    bgeu t0, t1, 2f
    sd zero, 0(t0)
    addi t0, t0, 8
    j 1b
2:
    la sp, __kernel_stack_top
    call kernel_main
3:
    wfi
    j 3b
