void *bsearch(const void *c, const void *v, size_t n, size_t t, int (*cmp)(const void *, const void *))
{
    const char *b = v;
    while (n) {
        const char *m = b + (n / 2) * t;
        int r = cmp(c, m);
        if (!r) return (void *)m;
        if (r > 0) b = m + t, n -= n / 2 + 1; else n /= 2;
    }
    return NULL;
}
