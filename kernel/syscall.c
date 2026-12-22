/* 处理来自 U-mode 的 ecall。 */
#include "kernel.h"
#include "syscall.h"
#include "timer.h"
#include "trap.h"

void syscall(struct trapframe *frame)
{
    static unsigned long first_tick, last_tick, queries;
    unsigned long arg = frame->x[REG_A0];
    frame->sepc += 4;   /* ecall 固定 32 位。 */

    switch (frame->x[REG_A7]) {
    case SYS_PUTCHAR:
        console_putc((unsigned char)arg);
        frame->x[REG_A0] = (unsigned char)arg;
        break;
    case SYS_GET_TICKS:
        last_tick = timer_ticks();
        if (queries == 0)
            first_tick = last_tick;
        ++queries;
        frame->x[REG_A0] = last_tick;
        break;
    case SYS_EXIT:
        console_puts("[syscall] tick_queries=");
        console_dec(queries);
        console_puts(" first=");
        console_dec(first_tick);
        console_puts(" last=");
        console_dec(last_tick);
        console_putc('\n');
        /* 本阶段先结束演示，下一阶段关闭 PCB 并回收资源。 */
        halt((int)arg != 0);
    default:
        frame->x[REG_A0] = (unsigned long)-38; /* ENOSYS */
        break;
    }
}
