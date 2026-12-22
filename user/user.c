/* 用户演示：通过 ABI 输出、取时钟，并在中断前后持续计算。 */
extern int user_putchar(int ch);
extern unsigned long user_get_ticks(void);
extern _Noreturn void user_exit(int code);

static volatile unsigned long limit = 10;  /* 验证镜像中的初始化数据。 */
static volatile unsigned long rounds;      /* 验证加载时清零的 BSS。 */

static void putc(char ch)
{
    if (user_putchar((unsigned char)ch) != (unsigned char)ch)
        user_exit(1);
}

static void puts(const char *s)
{
    while (*s)
        putc(*s++);
}

static void putnum(unsigned long n)
{
    if (n >= 10)
        putnum(n / 10);
    putc('0' + n % 10);
}

void user_main(void)
{
    if (limit != 10 || rounds != 0)
        user_exit(2);
    puts("[user] Hello from user process!\n");

    unsigned long before = user_get_ticks();
    unsigned long after;
    unsigned long total = 0;
    do {
        /* 保留累计结果，并定期查询时钟。 */
        for (unsigned int batch = 0; batch < 2048; ++batch) {
            for (unsigned long i = 1; i <= limit; ++i)
                total += i;
            ++rounds;
        }
        after = user_get_ticks();
    } while (after - before < 2);

    if (total != 55 * rounds)
        user_exit(3);
    puts("[user] sum=");
    putnum(total / rounds);
    puts(" rounds=");
    putnum(rounds);
    puts(" total=");
    putnum(total);
    puts(" ticks_before=");
    putnum(before);
    puts(" ticks_after=");
    putnum(after);
    puts("\n[user] Goodbye!\n");
    user_exit(0);
}
