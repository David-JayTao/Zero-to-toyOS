/* 用户程序入口由 PCB 设置，sp 已经对齐到 16 字节。 */
.section .text.entry, "ax"
.globl user_start
user_start:
    call user_main
1:
    j 1b
