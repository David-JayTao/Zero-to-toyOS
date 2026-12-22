/* 设置直接模式的 stvec，并根据 CPU 保存的原因分发。 */
#include "kernel.h"
#include "trap.h"
#include "timer.h"

extern void trap_entry(void);
extern unsigned long trap_probe(void);
extern char trap_probe_fault[];
static unsigned long probe_cause, probe_spp;

void trap_init(void)
{
    asm volatile("csrw sscratch, zero\n\tcsrw stvec, %0" :: "r"(trap_entry) : "memory");
    console_puts("[trap] initialized\n");
}

void trap_handle(struct trapframe *frame)
{
    unsigned long spp = (frame->sstatus & SSTATUS_SPP) != 0;
    if (frame->scause == SCAUSE_TIMER) {
        timer_interrupt(frame);
        return;
    }
    if (frame->scause == 3 && spp &&
        frame->sepc == (unsigned long)trap_probe_fault && frame->x[REG_A0] == 40) {
        probe_cause = frame->scause;
        probe_spp = spp;
        frame->sepc += 4;
        return;
    }

    if (frame->scause == 8 && !spp) {
        static int calls;
        if (calls == 0 && frame->x[REG_A0] == 41) {
            ++calls;
            frame->x[REG_A0] = 42;
            frame->sepc += 4;
            return;
        }
        if (calls == 1 && frame->x[REG_A0] == 42) {
            console_puts("[trap] U-mode round trip scause=");
            console_dec(frame->scause);
            console_puts(" SPP=");
            console_dec(spp);
            console_puts(" result=");
            console_dec(frame->x[REG_A0]);
            console_putc('\n');
            halt(0);
        }
        panic("user ecall probe");
    }

    console_puts("[trap] unexpected scause=");
    console_hex(frame->scause);
    console_puts(" sepc=");
    console_hex(frame->sepc);
    console_puts(" stval=");
    console_hex(frame->stval);
    console_puts(" SPP=");
    console_dec(spp);
    console_putc('\n');
    panic("unexpected trap");
}

void trap_check(void)
{
    unsigned long result = trap_probe();
    if (probe_cause != 3 || probe_spp != 1 || result != 42)
        panic("breakpoint round trip");
    console_puts("[trap] breakpoint scause=");
    console_dec(probe_cause);
    console_puts(" SPP=");
    console_dec(probe_spp);
    console_puts(" result=");
    console_dec(result);
    console_putc('\n');
}
