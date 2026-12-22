/* S-mode 通过 SBI ecall 调用 M-mode 固件。 */
#ifndef SBI_H
#define SBI_H

#define SBI_SRST 0x53525354UL
#define SBI_TIME 0x54494d45UL

static inline long sbi_call(unsigned long extension, unsigned long function,
                            unsigned long arg0, unsigned long arg1)
{
    register unsigned long a0 asm("a0") = arg0;
    register unsigned long a1 asm("a1") = arg1;
    register unsigned long a6 asm("a6") = function;
    register unsigned long a7 asm("a7") = extension;
    asm volatile("ecall" : "+r"(a0), "+r"(a1) : "r"(a6), "r"(a7) : "memory");
    return (long)a0;
}

#endif
