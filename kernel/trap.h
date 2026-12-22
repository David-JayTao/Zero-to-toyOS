/* Trap 帧的通用寄存器顺序与架构编号一致。 */
#ifndef TRAP_H
#define TRAP_H

#define TF_SEPC    256
#define TF_SSTATUS 264
#define TF_SCAUSE  272
#define TF_STVAL   280
#define TF_SIZE    288

#ifndef __ASSEMBLER__
#include <stddef.h>

#define SSTATUS_SIE  (1UL << 1)
#define SSTATUS_SPIE (1UL << 5)
#define SSTATUS_SPP  (1UL << 8)
#define SCAUSE_TIMER ((1UL << 63) | 5UL)

enum { REG_SP = 2, REG_A0 = 10, REG_A7 = 17 };

struct trapframe {
    unsigned long x[32];        /* x[0] 恒为 0，x[2] 是发生 Trap 前的 sp。 */
    unsigned long sepc;
    unsigned long sstatus;
    unsigned long scause;
    unsigned long stval;
};

_Static_assert(offsetof(struct trapframe, x[2]) == 16, "sp slot");
_Static_assert(offsetof(struct trapframe, sepc) == TF_SEPC, "sepc slot");
_Static_assert(offsetof(struct trapframe, sstatus) == TF_SSTATUS, "sstatus slot");
_Static_assert(offsetof(struct trapframe, scause) == TF_SCAUSE, "scause slot");
_Static_assert(offsetof(struct trapframe, stval) == TF_STVAL, "stval slot");
_Static_assert(sizeof(struct trapframe) == TF_SIZE && TF_SIZE % 16 == 0,
               "aligned trap frame");

void trap_init(void);
void syscall(struct trapframe *frame);
_Noreturn void trap_enter(struct trapframe *frame);
void trap_check(void);
#endif
#endif
