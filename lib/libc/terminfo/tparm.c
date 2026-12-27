char *tparm(const char *s, long a, long b, long c, long d, long e, long f, long g, long h, long i)
{
    long p[9] = { a, b, c, d, e, f, g, h, i };
    return instancie(s, p);
}
