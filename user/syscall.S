/* 参数和返回值由 a0 携带，a7 选择系统调用。 */
#include "syscall.h"

.text
.globl user_putchar
user_putchar:
    li a7, SYS_PUTCHAR
    ecall
    ret

.globl user_get_ticks
user_get_ticks:
    li a7, SYS_GET_TICKS
    ecall
    ret

.globl user_exit
user_exit:
    li a7, SYS_EXIT
    ecall
1:
    j 1b
