/* 两次 ecall 验证用户态往返，第二次传回第一次的结果。 */
void user_main(void)
{
    register unsigned long a0 asm("a0") = 41;
    asm volatile("ecall" : "+r"(a0) :: "memory");
    asm volatile("ecall" : "+r"(a0) :: "memory");
}
