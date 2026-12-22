/* 每个空闲块用首字存储 next，分配后整块交给调用者。 */
#include "kernel.h"
#include "memory.h"

struct block {
    struct block *next;
};

static struct block *free_list;
static unsigned long count;

static int in_pool(unsigned long addr)
{
    return addr >= POOL_START && addr < POOL_END && addr % BLOCK_SIZE == 0;
}

static void push(struct block *block)
{
    block->next = free_list;
    free_list = block;
    ++count;
}

void memory_init(void)
{
    for (unsigned long addr = POOL_END; addr > POOL_START; ) {
        addr -= BLOCK_SIZE;
        push((struct block *)addr);
    }
    console_puts("[memory] initialized free=");
    console_dec(count);
    console_putc('\n');
}

void *kalloc(void)
{
    struct block *block = free_list;
    if (block) {
        free_list = block->next;
        --count;
    }
    return block;
}

void kfree(void *addr)
{
    if (!in_pool((unsigned long)addr))
        panic("kfree address outside aligned pool");
    push(addr);
}

unsigned long free_count(void)
{
    return count;
}

void memory_check(void)
{
    unsigned long before = free_count();
    void *first = kalloc();
    void *second = kalloc();
    if (!in_pool((unsigned long)first) || !in_pool((unsigned long)second) ||
        first == second || free_count() + 2 != before)
        panic("allocator returned invalid blocks");

    kfree(first);
    void *reused = kalloc();
    if (reused != first || free_count() + 2 != before)
        panic("allocator failed to reuse block");
    kfree(second);
    kfree(reused);
    if (free_count() != before)
        panic("allocator count did not recover");

    console_puts("[memory] blocks=");
    console_hex((unsigned long)first);
    console_putc(',');
    console_hex((unsigned long)second);
    console_puts(" reused=");
    console_hex((unsigned long)reused);
    console_puts(" free=");
    console_dec(free_count());
    console_putc('\n');
}
