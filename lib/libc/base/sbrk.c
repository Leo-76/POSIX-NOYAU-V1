void *sbrk(long n)
{
    static long fin;
    if (!fin) fin = __brut(SYS_brk, 0, 0, 0);
    long ancien = fin;
    if (n && __brut(SYS_brk, fin + n, 0, 0) != fin + n) { errno = ENOMEM; return (void *)-1; }
    fin += n;
    return (void *)ancien;
}
