/* 轮询 QEMU virt 的 NS16550 串口。 */
#include "kernel.h"

static volatile unsigned char *const uart = (void *)0x10000000UL;

void console_putc(char ch)
{
    if (ch == '\n')
        console_putc('\r');
    while ((uart[5] & 0x20) == 0) {
        /* 线路状态寄存器 bit 5 表示发送保持寄存器可写。 */
    }
    uart[0] = ch;
}

void console_puts(const char *s)
{
    while (*s)
        console_putc(*s++);
}

void console_dec(unsigned long value)
{
    char digits[20];
    unsigned int n = 0;
    do {
        digits[n++] = '0' + value % 10;
        value /= 10;
    } while (value);
    while (n)
        console_putc(digits[--n]);
}

void console_hex(unsigned long value)
{
    const char *digits = "0123456789abcdef";
    console_puts("0x");
    int shift = 60;
    while (shift > 0 && (value >> shift) == 0)
        shift -= 4;
    for (; shift >= 0; shift -= 4)
        console_putc(digits[(value >> shift) & 15]);
}
