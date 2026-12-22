/* 装入用户镜像，分配一块用户栈，准备初始现场。 */
#include "kernel.h"
#include "memory.h"
#include "proc.h"
#include "timer.h"

static struct proc proc;
extern const unsigned char user_image[], user_image_end[];

static unsigned long load_user(void)
{
    unsigned long size = (unsigned long)user_image_end - (unsigned long)user_image;
    unsigned char *base = (void *)USER_BASE;
    if (!size || size > POOL_START - USER_BASE)
        panic("invalid user image size");

    /* 清零整个预留区以覆盖 BSS，再拷贝 text、rodata 和 data。 */
    for (unsigned long i = 0; i < POOL_START - USER_BASE; ++i)
        base[i] = 0;
    for (unsigned long i = 0; i < size; ++i)
        base[i] = user_image[i];
    asm volatile("fence.i" ::: "memory");
    for (unsigned long i = 0; i < size; ++i)
        if (base[i] != user_image[i])
            panic("user image copy mismatch");
    return size;
}

void proc_create(void)
{
    if (proc.state != UNUSED)
        panic("process already exists");
    unsigned long size = load_user();
    unsigned long before = free_count();
    proc.stack = kalloc();
    if (!proc.stack)
        panic("out of user stack memory");
    proc.pid = 1;
    proc.frame.sepc = USER_BASE;
    proc.frame.x[REG_SP] = (unsigned long)proc.stack + BLOCK_SIZE;
    if (proc.frame.x[REG_SP] % 16 || free_count() + 1 != before)
        panic("invalid user stack");
    proc.state = READY;

    console_puts("[proc] ready pid=");
    console_dec(proc.pid);
    console_puts(" pc=");
    console_hex(proc.frame.sepc);
    console_puts(" stack=");
    console_hex((unsigned long)proc.stack);
    console_puts(" sp=");
    console_hex(proc.frame.x[REG_SP]);
    console_puts(" image_bytes=");
    console_dec(size);
    console_puts(" free=");
    console_dec(free_count());
    console_putc('\n');
}

_Noreturn void proc_run(void)
{
    if (proc.state != READY)
        panic("process is not ready");

    asm volatile("csrci sstatus, 2" ::: "memory");
    unsigned long status;
    asm volatile("csrr %0, sstatus" : "=r"(status));
    proc.frame.sstatus = (status & ~(SSTATUS_SPP | SSTATUS_SIE)) | SSTATUS_SPIE;
    proc.state = RUNNING;
    console_puts("[proc] Entering user mode\n");
    trap_enter(&proc.frame);
}

_Noreturn void proc_exit(int code)
{
    if (proc.state != RUNNING || !proc.stack)
        panic("no running process to exit");

    /* exit 从用户 Trap 进入，当前 sp 在内核栈上。 */
    proc.state = EXITED;
    proc.exit_code = code;
    console_puts("[proc] exited pid=");
    console_dec(proc.pid);
    console_puts(" code=");
    if (proc.exit_code < 0) {
        console_putc('-');
        console_dec(-(long)proc.exit_code);
    } else {
        console_dec(proc.exit_code);
    }
    console_putc('\n');

    unsigned long before = free_count();
    void *stack = proc.stack;
    kfree(stack);
    proc.stack = 0;
    if (free_count() != before + 1)
        panic("user stack count did not recover");
    console_puts("[proc] released stack=");
    console_hex((unsigned long)stack);
    console_puts(" free=");
    console_dec(free_count());
    console_putc('\n');

    timer_user_report();
    halt(proc.exit_code != 0);
}
