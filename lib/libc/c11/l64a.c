char *l64a(long n)
{
    static char t[8];
    unsigned v = (unsigned)n;
    int i = 0;
    while (v) t[i++] = chiffres64[v & 63], v >>= 6;
    t[i] = 0;
    return t;
}
