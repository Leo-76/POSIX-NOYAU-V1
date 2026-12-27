#define S1(n, a) syscall(SYS_##n, (long)(a), 0, 0)
#define S2(n, a, b) syscall(SYS_##n, (long)(a), (long)(b), 0)
#define S3(n, a, b, c) syscall(SYS_##n, (long)(a), (long)(b), (long)(c))
static long cinq(long n, long a, long b, long c, long d, long e)
{
    long r;
    register long r10 __asm__("r10") = d, r8 __asm__("r8") = e;
    __asm__ volatile("int $0x80" : "=a"(r) : "a"(n), "D"(a), "S"(b), "d"(c), "r"(r10), "r"(r8) : "memory", "rcx", "r11");
    if (r < 0 && r > -4096) { errno = (int)-r; return -1; }
    return r;
}

key_t ftok(const char *chemin, int id)
{
    struct stat s;
    if (stat(chemin, &s)) return -1;
    return (key_t)((unsigned)(id & 0xff) << 24 | (unsigned)(s.st_dev & 0xff) << 16 | (unsigned)(s.st_ino & 0xffff));
}
