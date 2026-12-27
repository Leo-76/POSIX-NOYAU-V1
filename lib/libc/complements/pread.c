static long a_la_position(long n, int f, const void *b, size_t t, off_t o)
{
    long r;
    register long r10 __asm__("r10") = o;
    __asm__ volatile("int $0x80" : "=a"(r) : "a"(n), "D"((long)f), "S"(b), "d"(t), "r"(r10) : "memory");
    if (r < 0 && r > -4096) { errno = (int)-r; return -1; }
    return r;
}
ssize_t pread(int f, void *b, size_t n, off_t o) { return a_la_position(SYS_pread, f, b, n, o); }
