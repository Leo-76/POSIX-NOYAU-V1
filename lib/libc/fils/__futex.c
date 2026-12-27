/* ---------- attente sur un mot (futex) ---------- */
int __futex(u32 *mot, int op, u32 val, const struct timespec *delai)
{
    long r;
    register const struct timespec *r10 __asm__("r10") = delai;
    __asm__ volatile("int $0x80" : "=a"(r) : "a"(SYS_futex), "D"(mot), "S"((long)op), "d"((long)val), "r"(r10) : "memory");
    return (int)r;
}
