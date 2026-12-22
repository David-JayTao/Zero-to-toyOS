/* 内核模块间的接口。 */
#ifndef KERNEL_H
#define KERNEL_H

void console_putc(char ch);
void console_puts(const char *s);
void console_dec(unsigned long value);
void console_hex(unsigned long value);
_Noreturn void halt(int failed);
_Noreturn void panic(const char *message);

#endif
