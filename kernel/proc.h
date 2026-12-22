/* 单个进程的控制块，初始寄存器现场由 frame 保存。 */
#ifndef PROC_H
#define PROC_H
#include "trap.h"

enum proc_state { UNUSED, READY, RUNNING, EXITED };

struct proc {
    int pid;
    enum proc_state state;
    int exit_code;
    void *stack;                 /* 保存块基址，用于回收。 */
    struct trapframe frame;
};

void proc_create(void);
_Noreturn void proc_run(void);
_Noreturn void proc_exit(int code);

#endif
