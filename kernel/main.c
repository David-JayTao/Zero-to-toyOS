/* 内核启动顺序与整机关机。 */
#include "kernel.h"
#include "memory.h"
#include "proc.h"
#include "sbi.h"
#include "trap.h"
#include "timer.h"

static volatile unsigned long boot_state;

_Noreturn void halt(int failed)
{
    asm volatile("csrci sstatus, 2" ::: "memory");
    if (!failed)
        console_puts("[kernel] System halted\n");
    sbi_call(SBI_SRST, 0, 0, failed != 0);
    for (;;)
        asm volatile("wfi");
}

_Noreturn void panic(const char *message)
{
    console_puts("[panic] ");
    console_puts(message);
    console_putc('\n');
    halt(1);
}

void kernel_main(unsigned long hart)
{
    if (hart != 0 || boot_state != 0)
        panic("invalid hart or BSS");
    boot_state = 1;
    console_puts("=== Welcome to ToyOS ===\n");
    console_puts("[kernel] Kernel started hart=");
    console_dec(hart);
    console_putc('\n');
    memory_init();
    memory_check();
    trap_init();
    trap_check();
    timer_init();
    timer_check();
    proc_create();
    proc_run();
}
