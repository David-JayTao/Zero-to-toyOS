/* 入口保存现场，C 分发后由同一个出口恢复。 */
#include "trap.h"

.section .text
.balign 4
.globl trap_entry
trap_entry:
    /* S-mode 中 sscratch=0；U-mode 中 sscratch 保存内核栈顶。 */
    csrrw sp, sscratch, sp
    bnez sp, from_user

    /* 来自 S-mode：换回被中断的内核 sp，在原栈上分配帧。 */
    csrrw sp, sscratch, sp
    addi sp, sp, -TF_SIZE
    sd t0, 40(sp)
    addi t0, sp, TF_SIZE
    sd t0, 16(sp)
    j save_frame

from_user:
    /* sp 已经是内核栈顶，用户 sp 暂存在 sscratch。 */
    addi sp, sp, -TF_SIZE
    sd t0, 40(sp)
    csrrw t0, sscratch, zero
    sd t0, 16(sp)

save_frame:

    /* 按架构编号保存 x0..x31，sp 与 t0 已保存。 */
    sd zero,   0(sp)
    sd ra,     8(sp)
    sd gp,    24(sp)
    sd tp,    32(sp)
    sd t1,    48(sp)
    sd t2,    56(sp)
    sd s0,    64(sp)
    sd s1,    72(sp)
    sd a0,    80(sp)
    sd a1,    88(sp)
    sd a2,    96(sp)
    sd a3,   104(sp)
    sd a4,   112(sp)
    sd a5,   120(sp)
    sd a6,   128(sp)
    sd a7,   136(sp)
    sd s2,   144(sp)
    sd s3,   152(sp)
    sd s4,   160(sp)
    sd s5,   168(sp)
    sd s6,   176(sp)
    sd s7,   184(sp)
    sd s8,   192(sp)
    sd s9,   200(sp)
    sd s10,  208(sp)
    sd s11,  216(sp)
    sd t3,   224(sp)
    sd t4,   232(sp)
    sd t5,   240(sp)
    sd t6,   248(sp)

    csrr t0, sepc
    sd t0, TF_SEPC(sp)
    csrr t0, sstatus
    sd t0, TF_SSTATUS(sp)
    csrr t0, scause
    sd t0, TF_SCAUSE(sp)
    csrr t0, stval
    sd t0, TF_STVAL(sp)
    mv a0, sp
    call trap_handle

    j trap_return

.globl trap_enter
trap_enter:
    /* 首次进入 U-mode 时，初始帧在 PCB 里。 */
    mv sp, a0

trap_return:
    /* C 可以修改返回 PC 或 a0，按帧内容恢复。 */
    ld t0, TF_SEPC(sp)
    csrw sepc, t0
    ld t0, TF_SSTATUS(sp)
    csrw sstatus, t0
    andi t0, t0, 0x100
    bnez t0, 1f
    la t0, __kernel_stack_top
    csrw sscratch, t0
1:
    ld ra,     8(sp)
    ld gp,    24(sp)
    ld tp,    32(sp)
    ld t0,    40(sp)
    ld t1,    48(sp)
    ld t2,    56(sp)
    ld s0,    64(sp)
    ld s1,    72(sp)
    ld a0,    80(sp)
    ld a1,    88(sp)
    ld a2,    96(sp)
    ld a3,   104(sp)
    ld a4,   112(sp)
    ld a5,   120(sp)
    ld a6,   128(sp)
    ld a7,   136(sp)
    ld s2,   144(sp)
    ld s3,   152(sp)
    ld s4,   160(sp)
    ld s5,   168(sp)
    ld s6,   176(sp)
    ld s7,   184(sp)
    ld s8,   192(sp)
    ld s9,   200(sp)
    ld s10,  208(sp)
    ld s11,  216(sp)
    ld t3,   224(sp)
    ld t4,   232(sp)
    ld t5,   240(sp)
    ld t6,   248(sp)
    ld sp,    16(sp)
    sret

/* 仅允许从这个 4 字节 ebreak 恢复，保留 a0 再执行加法。 */
.globl trap_probe
.globl trap_probe_fault
trap_probe:
    li a0, 40
trap_probe_fault:
    .4byte 0x00100073
    addi a0, a0, 2
    ret
