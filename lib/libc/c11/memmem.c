void *memmem(const void *m, size_t n, const void *s, size_t l)
{
    const char *p = m;
    if (!l) return (void *)p;
    for (size_t i = 0; l <= n && i <= n - l; i++) if (!memcmp(p + i, s, l)) return (void *)(p + i);
    return NULL;
}
