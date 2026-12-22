/* 物理内存布局与固定大小的块分配接口。 */
#ifndef MEMORY_H
#define MEMORY_H

#define BLOCK_SIZE 4096UL
#define USER_BASE  0x80400000UL
#define POOL_START 0x80410000UL
#define POOL_END   0x81000000UL

void memory_init(void);
void *kalloc(void);
void kfree(void *addr);
unsigned long free_count(void);
void memory_check(void);

#endif
