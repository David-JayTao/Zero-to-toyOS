/* QEMU virt 的 time 基准为 10 MHz，100 万单位约 100 ms。 */
#include "kernel.h"
#include "sbi.h"
#include "timer.h"
#include "trap.h"

#define TICK_INTERVAL 1000000UL
#define SIE_STIE (1UL << 5)

static volatile unsigned long ticks;
static unsigned long last_cause;
static unsigned long user_count, user_cause, user_status, user_pc;

static void arm_timer(void)
{
    unsigned long now;
    asm volatile("rdtime %0" : "=r"(now));
    if (sbi_call(SBI_TIME, 0, now + TICK_INTERVAL, 0) != 0)
        panic("SBI TIME failed");
}

void timer_init(void)
{
    arm_timer();
    asm volatile("csrs sie, %0" :: "r"(SIE_STIE) : "memory");
    asm volatile("csrsi sstatus, 2" ::: "memory");
    console_puts("[timer] initialized\n");
}

void timer_interrupt(const struct trapframe *frame)
{
    last_cause = frame->scause;
    ++ticks;
    if (!(frame->sstatus & SSTATUS_SPP)) {
        if (user_count == 0) {
            user_cause = frame->scause;
            user_status = frame->sstatus;
            user_pc = frame->sepc;
        }
        ++user_count;
    }
    arm_timer();
}

unsigned long timer_ticks(void)
{
    return ticks;
}

void timer_check(void)
{
    /* 只等待中断更新计数。循环体不写 ticks。 */
    while (timer_ticks() < 3)
        asm volatile("nop");
    if (last_cause != SCAUSE_TIMER)
        panic("unexpected timer cause");

    console_puts("[timer] scause=");
    console_hex(last_cause);
    console_puts(" ticks=");
    console_dec(timer_ticks());
    console_putc('\n');
}

void timer_user_report(void)
{
    if (user_count == 0)
        return;
    console_puts("[timer] user scause=");
    console_hex(user_cause);
    console_puts(" SPP=");
    console_dec((user_status & SSTATUS_SPP) != 0);
    console_puts(" pc=");
    console_hex(user_pc);
    console_puts(" count=");
    console_dec(user_count);
    console_putc('\n');
}
