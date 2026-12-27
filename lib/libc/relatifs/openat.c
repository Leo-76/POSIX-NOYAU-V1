/* ---------- appels *at ---------- */
static long appel5(long n, long a, long b, long c, long d, long e)
{
    register long r10 __asm__("r10") = d, r8 __asm__("r8") = e;
    long r;
    __asm__ volatile("int $0x80" : "=a"(r) : "a"(n), "D"(a), "S"(b), "d"(c), "r"(r10), "r"(r8) : "memory", "rcx", "r11");
    if (r < 0 && r > -4096) { errno = (int)-r; return -1; }
    return r;
}
#define A(n, a, b, c, d, e) appel5(SYS_##n, (long)(a), (long)(b), (long)(c), (long)(d), (long)(e))
int openat(int d, const char *p, int drapeaux, ...)
{
    va_list a; va_start(a, drapeaux);
    int mode = drapeaux & O_CREAT ? va_arg(a, int) : 0;
    va_end(a);
    __point_annulation();
    return (int)A(openat, d, p, drapeaux, mode, 0);
}
