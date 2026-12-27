/* les appels a quatre, cinq ou six arguments */
static long appel6(long n, long a, long b, long c, long d, long e, long f)
{
    register long r10 __asm__("r10") = d, r8 __asm__("r8") = e, r9 __asm__("r9") = f;
    long r;
    __asm__ volatile("int $0x80" : "=a"(r) : "a"(n), "D"(a), "S"(b), "d"(c), "r"(r10), "r"(r8), "r"(r9) : "memory");
    if (r < 0 && r > -4096) { errno = (int)-r; return -1; }
    return r;
}
#define A(n, a, b, c, d, e, f) appel6(SYS_##n, (long)(a), (long)(b), (long)(c), (long)(d), (long)(e), (long)(f))
#define BLOQUANT(type, appel) __entre_point(); type r_ = (appel); __sort_point(); return r_

int socket(int d, int t, int p) { return A(socket, d, t, p, 0, 0, 0); }
