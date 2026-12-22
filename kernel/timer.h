/* 周期定时器只计时，不切换进程。 */
#ifndef TIMER_H
#define TIMER_H

struct trapframe;
void timer_init(void);
void timer_interrupt(const struct trapframe *frame);
unsigned long timer_ticks(void);
void timer_check(void);
void timer_user_report(void);

#endif
